# One Must Fall 2097 — native recompilation

`MASTER.DAT` (the real game: Watcom C/C++32, DOS/4GW) statically recompiled from x86 to C,
running natively on Linux with SDL3 + OpenGL. The game's original data files are still needed.

## Build and run

```fish
make -j16
./omf                    # finds ../C/OMF next to the executable
./omf --dir /path/to/omf # or point it at any game folder
```

Without `--dir`/`OMF_DIR` it looks for `MASTER.DAT` in the current folder, the executable's
folder, and `../C/OMF` next to the executable. Fatal errors are also shown in a dialog box.

Needs gcc or clang, SDL3, libepoxy and libopenmpt. The executable checks that `MASTER.DAT` is the exact
version it was recompiled from.

The game writes `SETUP.CFG` and `SCORES.DAT` into its folder, as the original does. If the
folder has no `SETUP.INI` / `SOUNDCRD.INF` (normally written by `SETUP.EXE`), built-in
defaults are used (English, no sound card) without creating the files.

Sound: the MASI sound driver is replaced by `runtime/masi.c` — PSM music through libopenmpt,
effects from `SOUNDS.DAT` mixed in software, output through SDL3 audio.

## Layout

| Path | Contents |
| --- | --- |
| `gen/<module>.c` | Generated C, one file per original source module (`main.c`, `fight.c`, … and `clib.c` for the Watcom runtime). `make regen` rewrites it |
| `src/` | Hand-written, readable replacements for guest functions (`src/masicall.c`: the sound module) |
| `../tools/recomp/symbols.txt` | Names (and prototypes of replaced functions) for guest functions and globals |
| `runtime/cpu.h`, `cpu.c` | Guest CPU state, memory, flags, x87, indirect dispatch, selectors |
| `runtime/dos.c` | DOS (int 21h), BIOS (10h/16h/1Ah), DPMI (31h) services |
| `runtime/io.c` | PIT, PIC, keyboard controller, VGA (palette, CRTC scrolling/split) |
| `runtime/host.c` | LE loader, SDL3/OpenGL window, input, headless mode |
| `runtime/masi.c` | MASI sound driver replacement: music (libopenmpt) and effects mixer |
| `runtime/hooks.c` | Host-side wrappers for individual guest functions (e.g. idle sleeping) |
| `../tools/recomp/` | `analyze.py` (control-flow recovery), `translate.py` (x86 → C), `difftest.py` |

## Making the source readable

The code is turned into readable C in two layers:

1. **Generated code** (`gen/`). Each function is still a register-level translation, but compares
   and branches are folded into ordinary conditions, memory is written as `M32(EBX + 8)` (data) or
   `S32(ESP + 4)` (stack), string literals are shown next to the pointers that use them, and every
   line ends with the address it came from. Naming a function or global in `symbols.txt` names it
   everywhere after `make regen`.
2. **Hand-written code** (`src/`). Mark a function in `symbols.txt` as
   `func ADDR NAME replace RET(TYPE arg, ...)` (arguments in Watcom order: EAX, EDX, EBX, ECX) and
   implement `RET NAME(...)` in `src/<module>.c` as normal C over guest memory (`src/guest.h`). The
   translator keeps the original as `guest_NAME` and generates the register glue (`gen/adapters.c`),
   so generated callers keep working. Call generated functions with `call_guest()`. A function
   that runs often must also add its original instruction cost with `ICOUNT()` (see the block
   costs in `guest_NAME`): the speed limit counts guest instructions, so uncounted code makes
   fights run faster. `ICOUNT()` in `src/` also lets pending timer ticks and key presses in, so a
   long function without it delays them. `tools/recomp/speedcheck.py WORKDIR` compares the frame
   counts and lists the functions whose counted cost differs from the original's; the self-test
   below prints both costs for the same inputs.

Every replacement is checked against the original machine code:

```fish
make EXTRA_CFLAGS=-DOMF_TRACE                      # tracing build
OMF_COVERAGE=cov.txt OMF_HEADLESS=1 OMF_RUN_MS=26000 OMF_KEYS=... ./omf --dir GAME   # which functions run
../.venv/bin/python ../tools/recomp/regress.py ./omf GAME cov.txt out/ --only 0x69d90,...
```

`regress.py` snapshots one call of each function, replays it in the Unicorn reference CPU (with the
recorded DOS/BIOS results and port reads) and compares registers and memory; replaced functions are
compared by what a caller can observe (preserved registers, the declared return width, memory).
Every run uses a private copy of GAME, so the game folder is never written to. Point GAME at a
frozen copy (e.g. `GAME=work/game_ref tools/recomp/check.sh ...`) so saved settings and pilots
from playing don't change what the scripted scenarios reach. A call number a run never reaches
counts as NOT-REACHED rather than a failure once an earlier call has matched. A function that
only hand-written code calls is NOT-REACHED too: direct C calls skip the snapshot point, so it
is checked through its callers (or with the self-test). Most of a run is spent waiting for the
game, so `--jobs` can be well above the number of cores. A function that waits on the timer
(`delay_ticks`, `backdrop_free`) gives NO-RETURN, because interrupts are held back inside a
snapshot; check that the scenarios still run past it.

`work/` (not in git) keeps local test data: `game_ref/` (the frozen game copy, rebuilt with
`git archive HEAD C/OMF | tar -x --strip-components=2 -C work/game_ref`), `cov/coverage_*.txt`
(functions each scenario calls) and `regress_results.txt` (the last full regression run).

Functions the scenarios never reach (network code, parts of the mech lab) are checked with the
self-test: the tracing build runs the generated original and the hand-written version on the same
random inputs and compares the results (spec syntax in `runtime/selftest.c`):

```
GAME=/path/to/copy ../tools/recomp/selftest.sh ./omf-trace 3a0c4:p64 2eb3c:p64,i0..2,b0x84385=0..2
GAME=/path/to/copy ../tools/recomp/selftest.sh ./omf-trace $(grep -v "^#" ../tools/recomp/selftests.txt)   # all saved specs
```

## Environment variables

| Variable | Effect |
| --- | --- |
| `OMF_DIR` | Game folder (same as `--dir`) |
| `OMF_HEADLESS=1` | No window |
| `OMF_DUMP_DIR`, `OMF_DUMP_EVERY` | Write every Nth frame (70 Hz) as PPM |
| `OMF_KEYS="ms:KEY[:hold],..."` | Scripted key presses (`ENTER`, `ESC`, `UP`, …, or a hex set-1 scancode), held `hold` ms (default 80) |
| `OMF_TYPEMATIC=delay,period` | Emulated keyboard auto-repeat in ms (default `500,16`; host key-repeat is ignored) |
| `OMF_RUN_MS` | Exit after N milliseconds |
| `OMF_LOG_DOS=1` | Log DOS/DPMI calls |
| `OMF_NO_SOUND=1` | No audio (headless runs are silent unless `SDL_AUDIO_DRIVER` is set, e.g. `disk`) |
| `OMF_LOG_MASI=1` | Log sound driver calls |
| `OMF_COVERAGE=file` | (tracing build) write the guest functions called and how often |
| `OMF_NO_IDLE=1` | Disable sleeping in the frame-wait hook |
| `OMF_CYCLES` | Guest CPU speed in instructions per ms, like DOSBox cycles (default 14500; 0 = unlimited). Fight speed depends on it |

## Debugging the translation

Build with `make EXTRA_CFLAGS=-DOMF_TRACE`, then:

- `OMF_TRACE_FN=0x39524,...` logs calls to those guest functions.
- `OMF_TRACE_RET=1` logs returns that don't go back to their call site.
- `OMF_SNAP=addr[:n] OMF_SNAP_DIR=dir` snapshots the machine before/after the nth call of a
  function; `../.venv/bin/python ../tools/recomp/difftest.py dir/snap_XXXXXX_before.bin`
  replays it in the Unicorn reference CPU and diffs registers and memory.
