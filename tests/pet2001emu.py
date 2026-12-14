#!/usr/bin/env python3
"""Minimal PET 2001 (BASIC 1.0 ROM) emulator for testing cc65 programs.

It runs the real ROMs on the py65 6502 core with just enough hardware:
8K RAM (configurable), 1K screen RAM at $8000, a 60 Hz IRQ, the VIA retrace
bit the ROM 1 editor polls, an empty keyboard matrix, and the VIA PCR bit
that selects the character set. Keys are typed by putting them into the
editor's keyboard buffer, which is what the IRQ keyboard scan would do.
"""
import argparse, os, sys
from py65.devices.mpu6502 import MPU

# Folder holding the VICE PET ROM images (VICE's data/PET folder works as is)
ROMDIR = os.path.join(os.environ.get('PET_ROM_DIR',
                      os.path.join(os.path.dirname(os.path.abspath(__file__)), 'roms')), '')
ROMS1 = [('basic-1.901439-09-05-02-06.bin', 0xC000),
         ('edit-1-n.901439-03.bin', 0xE000),
         ('kernal-1.901439-04-07.bin', 0xF000)]
CHARGEN1 = 'characters-1.901447-08.bin'

KEY_COUNT, KEY_BUF = 0x020D, 0x020F      # ROM 1 keyboard buffer
VARTAB = 0x7C                             # ROM 1 start of variables


class PetMemory:
    def __init__(self, ramtop):
        self.m = bytearray(0x10000)
        self.ramtop = ramtop
        self.retrace = 0
        self.pcr = 0x0C
        self.reads_e840 = 0
        for name, addr in ROMS1:
            data = open(ROMDIR + name, 'rb').read()
            self.m[addr:addr + len(data)] = data

    def __len__(self):
        return 0x10000

    def __getitem__(self, a):
        if isinstance(a, slice):
            return [self[i] for i in range(*a.indices(0x10000))]
        if a < self.ramtop or a >= 0xC000 and not (0xE800 <= a < 0xE900):
            return self.m[a]
        if 0x8000 <= a < 0x8400:
            return self.m[a]
        if 0xE800 <= a < 0xE900:
            return self.io_read(a)
        return 0x00 if a < 0x8000 else 0xFF   # unmapped

    def __setitem__(self, a, v):
        if isinstance(a, slice):
            for i, x in zip(range(*a.indices(0x10000)), v):
                self[i] = x
            return
        if a < self.ramtop or 0x8000 <= a < 0x8400:
            self.m[a] = v & 0xFF
        elif 0xE800 <= a < 0xE900:
            self.io_write(a, v & 0xFF)

    def io_read(self, a):
        r = a & 0xFF
        if r == 0x12:          # PIA1 port B: keyboard columns, no key down
            return 0xFF
        if r == 0x10:          # PIA1 port A: row select / diag
            return 0xFF
        if r == 0x40:          # VIA port B: bit 5 is the vertical retrace input
            self.retrace ^= 0x20
            return 0xDF | self.retrace
        if r == 0x4C:
            return self.pcr
        return self.m[a]

    def io_write(self, a, v):
        if (a & 0xFF) == 0x4C:
            self.pcr = v
        self.m[a] = v


class Pet2001:
    def __init__(self, ramtop=0x2000):
        self.mem = PetMemory(ramtop)
        self.cpu = MPU(memory=self.mem)
        self.cpu.pc = self.mem.m[0xFFFC] | self.mem.m[0xFFFD] << 8
        self.next_irq = 16667
        self.chargen = open(ROMDIR + CHARGEN1, 'rb').read()

    def irq(self):
        c = self.cpu
        if c.p & c.INTERRUPT:
            return
        c.stPushWord(c.pc)
        c.stPush((c.p & ~c.BREAK) | c.UNUSED)
        c.p |= c.INTERRUPT
        c.pc = self.mem.m[0xFFFE] | self.mem.m[0xFFFF] << 8

    def run(self, cycles, stop_pc=None):
        c = self.cpu
        end = c.processorCycles + cycles
        while c.processorCycles < end:
            if stop_pc is not None and c.pc == stop_pc:
                return True
            c.step()
            if c.processorCycles >= self.next_irq:
                self.next_irq += 16667
                self.irq()
        return False

    def type(self, text):
        """Put PETSCII bytes into the keyboard buffer (max 10 at a time)."""
        for ch in text:
            while self.mem.m[KEY_COUNT] >= 10:
                self.run(20000)
            n = self.mem.m[KEY_COUNT]
            self.mem.m[KEY_BUF + n] = ch
            self.mem.m[KEY_COUNT] = n + 1

    def load_prg(self, path):
        data = open(path, 'rb').read()
        addr = data[0] | data[1] << 8
        body = data[2:]
        for i, b in enumerate(body):
            self.mem[addr + i] = b
        end = addr + len(body)
        self.mem.m[VARTAB] = end & 0xFF
        self.mem.m[VARTAB + 1] = end >> 8
        return addr, end

    def screen_text(self):
        lower = bool(self.mem.pcr & 0x02)
        lines = []
        for row in range(25):
            s = ''
            for col in range(40):
                sc = self.mem.m[0x8000 + row * 40 + col] & 0x7F
                if sc == 0:
                    ch = '@'
                elif 1 <= sc <= 26:
                    ch = chr(0x40 + sc)        # upper case in both sets (2001)
                elif sc < 0x40:
                    ch = chr(sc) if 0x20 <= sc else '?'
                    if sc in (0x1B, 0x1C, 0x1D, 0x1E, 0x1F):
                        ch = '[\\]^_'[sc - 0x1B]
                elif lower and 0x41 <= sc <= 0x5A:
                    ch = chr(sc + 0x20)        # lower case letters (2001 set 2)
                else:
                    ch = '#'                   # graphics character
                s += ch
            lines.append(s.rstrip())
        while lines and not lines[-1]:
            lines.pop()
        return '\n'.join(lines)

    def boot(self):
        for _ in range(200):
            self.run(100000)
            if 'READY.' in self.screen_text():
                return True
        return False


def petscii(s):
    return bytes(0x0D if ch == '\n' else ord(ch.upper()) for ch in s)


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('prg', nargs='?')
    ap.add_argument('--ram', type=lambda x: int(x, 0), default=0x2000)
    ap.add_argument('--cycles', type=int, default=3_000_000)
    ap.add_argument('--keys', default='', help='text typed after RUN (\\n = RETURN)')
    ap.add_argument('--keys-after', type=int, default=1_000_000)
    a = ap.parse_args()
    pet = Pet2001(a.ram)
    if not pet.boot():
        print(pet.screen_text()); sys.exit('boot failed')
    if a.prg:
        pet.load_prg(a.prg)
        pet.type(petscii('RUN\n'))
        pet.run(a.keys_after)
        if a.keys:
            pet.type(petscii(a.keys.encode().decode('unicode_escape')))
        pet.run(a.cycles)
    print(pet.screen_text())
    print('-- PC=%04X charset=%s' % (pet.cpu.pc, 'lower' if pet.mem.pcr & 2 else 'upper'))
