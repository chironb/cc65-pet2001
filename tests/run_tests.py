#!/usr/bin/env python3
"""Build the pet2001 test programs with cc65 and run them on the real PET 2001
ROMs in pet2001emu.py. Every test checks what ends up on the screen.

    PET_ROM_DIR=/path/to/vice/data/PET  CC65=/path/to/cc65/bin  python3 run_tests.py
"""
import os, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from pet2001emu import Pet2001, petscii

CL65 = os.path.join(os.environ.get('CC65', ''), 'cl65')
WORK = tempfile.mkdtemp(prefix='pet2001-tests-')
failures = 0


def build(source, *flags, expect_fail=False):
    output = os.path.join(WORK, os.path.splitext(os.path.basename(source))[0] + '.prg')
    result = subprocess.run([CL65, '-t', 'pet2001', '-O', *flags, source, '-o', output],
                            capture_output=True, text=True)
    if expect_fail:
        return result.returncode != 0 and 'overflow' in result.stderr
    if result.returncode != 0:
        sys.exit('build failed for %s:\n%s' % (source, result.stderr))
    return output


def run(prg, ram=0x2000, command='RUN\n', steps=()):
    pet = Pet2001(ram)
    if not pet.boot():
        sys.exit('the ROMs did not boot; check PET_ROM_DIR')
    pet.load_prg(prg)
    pet.type(petscii(command))
    pet.run(3_000_000)
    screens = []
    for keys, cycles in steps:
        pet.type(keys)
        pet.run(cycles)
        screens.append(pet.screen_text())
    return '\n'.join(screens) if screens else pet.screen_text()


def check(name, screen, *expected):
    global failures
    missing = [text for text in expected if text not in screen]
    if missing:
        failures += 1
        print('FAIL %s: missing %r\n%s\n' % (name, missing, screen))
    else:
        print('ok   %s' % name)


source = lambda name: os.path.join(HERE, name)

screen = run(build(source('hello.c')), steps=[(b'', 2_000_000)])
check('printf, scrolling, ctype, screensize', screen,
      'scroll line 24', 'Last line, Done.', 'READY.')

screen = run(build(source('systest.c')), command='RUN:REM ONE "TWO 2"\n',
             steps=[(b'Q', 1_500_000), (b'HELLO\r', 3_000_000),
                    (petscii('PRINT ST\n'), 1_500_000)])
check('conio, argv, clock, keys, fgets, exit code', screen,
      'Reverse Title', 'argc=3 [] [ONE] [TWO 2]', 'kbrepeat=40', 'clock ok, 30 ticks',
      "got 'Q' kbhit=0", 'fgets got "HELLO" (5 chars)', ' 7')

screen = run(build(source('irqtest.c')))
check('C interrupt handler, waitvsync', screen,
      'C IRQ handler ran 60 times', 'waitvsync returned 20 times')

check('4K link refuses a program that does not fit',
      'refused' if build(source('hello.c'), '-Wl', '-D,__HIMEM__=0x1000', expect_fail=True) else '',
      'refused')
screen = run(build(source('small.c'), '-Wl', '-D,__HIMEM__=0x1000'), ram=0x1000)
check('4K machine', screen, '3071 BYTES FREE', 'Tiny program on a 4K PET 2001.')

screen = run(build(source('hello.c')), ram=0x8000, steps=[(b'', 2_000_000)])
check('32K machine', screen, 'Last line, Done.', 'READY.')

screen = run(build(os.path.join(HERE, '..', 'examples', 'petsynth-pet2001.c')),
             steps=[(b'1', 1_500_000), (b'=', 1_500_000), (bytes([3]), 2_000_000)])
check('PetSynth', screen, '--== PetSynth 2001-8N Edition ==--', 'Distortion: 1',
      'RUN STOP pressed. Exiting PetSynth.', 'READY.')

print('\n%s' % ('all tests passed' if not failures else '%d test(s) failed' % failures))
sys.exit(1 if failures else 0)
