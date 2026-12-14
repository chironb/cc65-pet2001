# cc65 for the PET 2001 with the original ROMs (Chiron-Studios)

This repository adds a `pet2001` target to [cc65](https://github.com/cc65/cc65),
the C compiler and toolchain for 6502 machines. It's for the very first Commodore
PETs: the PET 2001 with the original BASIC 1.0 ROMs (part numbers 901439-xx).

cc65's `pet` target only works with BASIC 2.0 and 4.0. Its own manual lists it as
"all CBM PET systems except the 2001". BASIC 1.0 keeps most of its variables at
other addresses, so a program built for `pet` crashes on a 2001 right away
(`?ILLEGAL QUANTITY ERROR`). With `pet2001`, printf, conio, keyboard input,
command-line arguments, interrupts and the rest of the C library work on the
original machine.

This repository doesn't contain cc65 itself. It only holds the patch, the tests
and a build recipe. The patch is written in cc65's own style so it can be offered
upstream as a pull request.

## What the patch adds

- **A new target, `pet2001`,** next to `pet`. Like `apple2enh` builds on `apple2`,
  it shares the PET library sources, header files and drivers, and defines
  `__CBM__`, `__PET__` and `__PET2001__`.
- **BASIC 1.0 system addresses** in `asminc/pet.inc`. Every address was checked
  against the ROM code itself (see [How the addresses were verified](#how-the-addresses-were-verified)).
- **Kernal entry points for OPEN and CLOSE** that skip BASIC 1.0's parameter
  parsing, as the `pet` target already does for BASIC 2.0 and 4.0.
- **Startup in the upper/lower case character set.** The original editor ignores
  `CHR$(14)`, so the startup code sets the VIA's CA2 line directly
  (the same `POKE 59468,14` trick, read-modify-write).
- **The 2001's own letter order.** Its character ROM is the reverse of every
  later Commodore machine: upper case letters at PETSCII `$41`–`$5A`, lower case
  at `$C1`–`$DA`. The compiler translates strings and character constants that
  way, and `isupper()`, `tolower()` and the rest agree. `printf("Hello")` shows
  "Hello".
- **Disk commands still in standard PETSCII.** The library files that talk to a
  drive keep the standard letter order, so the drive gets the codes it expects.
- **A fixed 40-column screen** and no key repeat (the original editor has none).
- **A bug fix for command-line arguments** when BASIC's input buffer isn't
  page-aligned (it's at `$000A` on the 2001).
- **A linker config, `cfg/pet2001.cfg`,** for the 8K machine by default. Link
  with `-D __HIMEM__=0x1000` for a 4K PET, or `0x4000`/`0x8000` for 16K/32K. If a
  program plus its stack doesn't fit, the linker says so.
- **Samples and target tests** that fit in 8K are built for `pet2001`.
- **Documentation:** a new `doc/pet2001.sgml` page, and updates to the target
  lists in the cc65, ca65 and ld65 manuals, the PET page and the main README.

None of this changes the code generated for any other target. For 11 CBM targets
(`pet`, `c64`, `c128`, `c16`, `plus4`, `vic20`, `cbm510`, `cbm610`, `cx16`,
`c65`, `mega65`), all 120 objects built from the touched shared files are
byte-for-byte identical before and after the patch.

## Using it

```
cl65 -t pet2001 -O hello.c -o hello.prg
```

Load the `.prg` on the PET and type `RUN`. In VICE, use the original 2001:

```
xpet -model 2001 hello.prg
```

### The letter order, in practice

- Write strings normally: `printf("Octave: %d\n", octave);`
- An unshifted letter key shows, and returns, an upper case letter on the 2001.
  So test for the unshifted Z key with `key == 'Z'`. On later PETs it's `'z'`.
- Write file names and `_filetype` for the drive in upper case:
  `"DATA,S,W"`, `_filetype = 'U'`.
- Code from other CBM machines can include `cbm_petscii_charmap.h` to get the old
  letter order back. But that also changes the letters in printf conversions
  (`%d`, `%i`, `%s`), which then no longer match the library. Only use it in code
  that doesn't pass format strings to the library.

## Getting a Windows build

Download **cc65-pet2001-win64.zip** from the
[Releases](https://github.com/chironb/cc65-pet2001/releases) page. It holds the
64-bit Windows tools, all target libraries and the HTML docs, in the same layout
as cc65's own snapshot zip. Unzip it anywhere and use `bin\cl65.exe`.

Releases are built by GitHub Actions: pushing a tag that starts with `v` (for
example `v1.0`) builds cc65 with the patch and publishes the zip. In a fork, you
can also open the **Actions** tab, choose **Build cc65 for Windows (pet2001)** and
click **Run workflow** to get the zip as a downloadable artifact.

## Building on Linux or macOS

```
git clone https://github.com/cc65/cc65.git
cd cc65
git checkout 02647328e9d19ca765c3b209f619b0320335f2f0
git apply ../cc65-pet2001.patch
make -j4
```

To keep the separate commits (for a pull request), use
`git am ../patches/*.patch` instead of `git apply`.

## How the addresses were verified

Each BASIC 1.0 address was found by disassembling the real ROMs (BASIC 1.0,
editor `901439-03`, kernal `901439-04/07`) and matching the code against the
same routine in BASIC 2.0. For example, the OPEN routines of both kernals are
identical apart from their operands, and the BASIC pointers all sit `$52` higher
in BASIC 1.0. VICE's own 2001 ROM patch independently names the secondary
address (`$F0`), device number (`$F1`) and status (`$020C`).

| Symbol        | BASIC 2.0/4.0 | BASIC 1.0 | Found in                           |
|---------------|---------------|-----------|------------------------------------|
| VARTAB        | `$2A`         | `$7C`     | BASIC CLR routine                  |
| MEMSIZE       | `$34`         | `$86`     | BASIC CLR routine                  |
| TXTPTR        | `$77`         | `$C9`     | CHRGET at `$C2`                    |
| TIME          | `$8D`         | `$0200`   | kernal UDTIM                       |
| STATUS        | `$96`         | `$020C`   | kernal OPEN and GETIN              |
| KEY_COUNT     | `$9E`         | `$020D`   | kernal GETIN, editor key buffer    |
| RVS           | `$9F`         | `$020E`   | editor, `CHR$(18)`                 |
| CURS_FLAG     | `$A7`         | `$0224`   | editor IRQ cursor blink            |
| CURS_BLINK    | `$A8`         | `$0225`   | editor IRQ cursor blink            |
| CURS_CHAR     | `$A9`         | `$0226`   | editor IRQ cursor blink            |
| CURS_STATE    | `$AA`         | `$0227`   | editor IRQ cursor blink            |
| SCREEN_PTR    | `$C4`         | `$E0`     | editor screen output               |
| CURS_X        | `$C6`         | `$E2`     | editor screen output               |
| FNLEN         | `$D1`         | `$EE`     | kernal OPEN                        |
| LFN           | `$D2`         | `$EF`     | kernal OPEN                        |
| SECADR        | `$D3`         | `$F0`     | kernal OPEN                        |
| DEVNUM        | `$D4`         | `$F1`     | kernal OPEN                        |
| SCR_LINELEN   | `$D5`         | `$F2`     | editor DEL                         |
| CURS_Y        | `$D8`         | `$F5`     | kernal BASIN                       |
| FNADR         | `$DA`         | `$F9`     | kernal IEEE OPEN                   |
| BASIC_BUF     | `$0200`       | `$000A`   | BASIC input loop                   |
| KEY_BUF       | `$026F`       | `$020F`   | editor key buffer                  |
| IRQVec/BRKVec | `$90`/`$92`   | `$0219`/`$021B` | IRQ entry at `$E66B`         |
| OPEN entry    | `$F524`       | `$F52D`   | after the parameter parsing        |
| CLOSE entry   | `$F2AE`       | `$F2CD`   | after the parameter parsing        |

cc65's zero-page variables go at `$A6`–`$BF`, the area BASIC 1.0 uses only as
floating-point scratch space; the kernal, editor and interrupt code never touch
it. The startup code saves and restores it.

## How it was tested

`tests/` holds a small PET 2001 emulator (`pet2001emu.py`, built on the
[py65](https://github.com/mnaberez/py65) 6502 core). It runs the real ROM images
with 4K to 32K of RAM, a 60 Hz interrupt and the retrace bit the original editor
waits for. `run_tests.py` builds each test with cc65, runs it on ROM 1 and checks
what ends up on the screen:

| Test | What it covers | Result |
|------|----------------|--------|
| printf, scrolling, ctype | printf formats, scrolling through the ROM, `isupper`/`toupper`, `screensize` (40×25) | pass |
| conio, argv, clock, keys | `clrscr`, `revers`, `gotoxy`, `cprintf`, `RUN:REM ONE "TWO 2"`, `clock()`, `cgetc`, `kbhit`, `fgets` from the keyboard, return code into BASIC's `ST`, `kbrepeat` | pass |
| Interrupts | a C IRQ handler chained to the ROM's IRQ, `waitvsync` | pass |
| 4K | the linker refuses a program that doesn't fit; a small one runs on a 4K PET | pass |
| 32K | an 8K build runs on a 32K PET, with the stack at the real top of memory | pass |
| PetSynth | `examples/petsynth-pet2001.c`: title screen, keys play notes (VIA sound registers checked), menus, RUN/STOP back to BASIC | pass |

The same conio/argv/keyboard test was also run in [VICE](https://vice-emu.sourceforge.io/)
(`xpet -model 2001`, loaded with `LOAD "SYSTEST",8`), with the same results,
including the program name in `argv[0]`. Autostarting a file by drag-and-drop
skips the normal BASIC `LOAD`, so `argv[0]` is meaningless then.

Also run in the emulator: the `hello` sample and the `uname`, `div`, `strdup`,
`strnlen`, `strqtok`, `cprintf`, `cpeek` and `heap` target tests. cc65's own
regression suite passes, the tools build with `-Werror`, all of cc65's style and
table checks pass, and the docs build.

To run the tests yourself, you need the PET ROM images from VICE (its
`data/PET` folder) and py65 (`pip install py65`):

```
PET_ROM_DIR=/path/to/vice/data/PET CC65=/path/to/cc65/bin python3 tests/run_tests.py
```

### Not tested yet

- **Real PET 2001 hardware.** Everything above ran on the real ROM code, but in
  emulators (VICE and the one in `tests/`).
- **Disk and tape I/O.** The original kernal's IEEE-488 routines have bugs: OPEN
  changes the stored secondary address, and UNLISTEN erases the device number.
  So drives don't work reliably with an unpatched 2001, from BASIC or from C. VICE
  patches these bugs in its 2001 model by default, so disk I/O may work there.
- **Joysticks** on the user port.
- **`exec()`**, which builds a BASIC line to load the next program.

## PetSynth

`examples/petsynth-pet2001.c` is PetSynth 1.08 ported to the new target. Two
changes were needed:

- The strings are written normally, instead of with inverted case.
- The letter keys are tested in upper case (`case 'Z':`).

The source is Latin-1, so each block in the title art is one byte. It needs `-O`
to fit in 8K with today's cc65:

```
cl65 -t pet2001 -O examples/petsynth-pet2001.c -o petsynth.prg
```

## Credits

- cc65 is by Ullrich von Bassewitz and the cc65 team, under the zlib license.
- Original PET 2001 cc65 research, PetSynth and this patch: Chiron Bramberger,
  [Chiron-Studios](https://www.chiron-studios.com/). The patch was written with
  Claude (Anthropic).
- The ROM analysis used the PET ROM images and the 2001 ROM patch notes from
  [VICE](https://vice-emu.sourceforge.io/).

## License

The patch and tests are under the zlib license, the same as cc65 (see `LICENSE`).
`examples/petsynth-pet2001.c` is PetSynth, under the GNU GPL version 2.
