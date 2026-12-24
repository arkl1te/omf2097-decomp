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

Other arguments go to the game. It has undocumented ones for fights: `REC` records each one in `LAST.REC`,
`PLAY NAME` plays a recording and then quits, and `REC SAVE_REC` also keeps every finished one, as
`OMF00000.REC` and so on. A recording only plays with the same arena files. `MO` switches the music off, `SO` the
sound effects, and `ADVANCED` adds the advanced options to the GAMEPLAY menu.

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
| `src/` | The game as hand-written, readable C (`src/main.c`: the start, the main menu and the end; `src/fight.c`: a fight; `src/tags.h`: what the tags in animation scripts mean) |
| `../tools/recomp/symbols.txt` | Names (and prototypes of replaced functions) for guest functions and globals |
| `runtime/cpu.h`, `cpu.c` | Guest CPU state, memory, flags, x87, indirect dispatch, selectors |
| `runtime/dos.c` | DOS (int 21h), BIOS (10h/16h/1Ah), DPMI (31h) services |
| `runtime/io.c` | PIT, PIC, keyboard controller, VGA (palette, CRTC scrolling/split) |
| `runtime/host.c` | LE loader, SDL3/OpenGL window, input, headless mode |
| `runtime/masi.c` | MASI sound driver replacement: music (libopenmpt) and effects mixer |
| `runtime/net.c` | Stand-in for the network drivers of the original (`NETIPX.EXE`, `NETARENA.EXE`), over UDP |
| `runtime/hooks.c` | What the host does for single functions of the game (e.g. logging its errors, finding memory overruns) |
| `../tools/recomp/` | `analyze.py` (control-flow recovery), `translate.py` (x86 → C), `difftest.py` |

## Network play

The original had network and modem play: a driver (`NETIPX.EXE`, `NETMODEM.EXE` or the Challenge Arena, `NETARENA.EXE`) connected
the machines and then started the game. That part of the game is rewritten as it was. The drivers are DOS programs that can't run
here, so `runtime/net.c` takes their place and sends the same packets over UDP:

    OMF_NET=1,192.168.1.20,ANNA ./omf       # player 1; the address is player 2's machine
    OMF_NET=2,192.168.1.10,BEN ./omf        # player 2

The game starts once both are there, on the screen for choosing pilots. Both need UDP port 2097 (player 1) and 2098 (player 2) open,
and the same game files. As in the original, Alt+C lets the players write to each other and Alt+G opens the GAMEPLAY menu. Both games
wait for each other in every frame; on a slower connection player 1 can set LAG, the frames by which both players' keys are delayed
(`OMF_NET=1,192.168.1.20,ANNA,2`). It isn't encrypted and only meant for people who know each other. So
far it was only tested between two copies on one computer.

## Making the source readable

The code is turned into readable C in two layers. The second one is complete: every function of the game is in `src/`.
The game now runs on the generated code only for the C library; the rest of it is what the tests below compare with.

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
   counts and lists the functions whose counted cost differs from the original's; use `--runs 14`,
   as every run plays another fight. The self-test below prints both costs for the same inputs.
   Don't count loops that wait for the screen's retrace: they take real time. `hook` before `replace` lets
   `runtime/hooks.c` wrap the generated original as well (`hook_NAME`), for what the host adds to it.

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
only hand-written code calls is NOT-REACHED too, as direct C calls skip the snapshot point. By now that is nearly every
function, so the self-test below is what checks them. Most of a run is spent waiting for the
game, so `--jobs` can be well above the number of cores. A function that waits on the timer
(`delay_ticks`, `backdrop_free`) gives NO-RETURN, because interrupts are held back inside a
snapshot; check that the scenarios still run past it. `coverage.py`, `regress.py` and `speedcheck.py`
run silent; with `--sound` the sound driver mixes too, into a silent output.

`work/` (not in git) keeps local test data: `game_ref/` (a frozen copy of
`C/OMF`, which is not in git; keep its `SETUP.CFG` and `SCORES.DAT`, as the saved results were made with them), `cov/coverage_*.txt` and
`cov_sound/` (functions each scenario calls) and `regress_results.txt` (the last full regression run).

Functions the scenarios never reach are checked with the
self-test: the tracing build runs the generated original and the hand-written version on the same
random inputs and compares the results: registers, memory, and everything they do outside it (ports,
interrupts, DOS files, sound driver calls, allocations, fatal errors). What the screen shows is compared at each wait
for its retrace, so the frames of an animation count too, not only the last one. Files that a run writes or deletes
are compared as well and put back before the next one. A spec can also hand out files, change some in the test's own
copy of the game, and give moving joysticks, failing allocations, a running clock, keys typed at random or in a
given order for menus that wait for one, a recording to play, and changes of memory in the middle of a call, as a
script or a key makes them (syntax in `runtime/selftest.c`). To find where a long call goes wrong, run its spec with
`OMF_SELFTEST_TRACE=100`: it then compares all memory at every 100th look at the clock and shows the first bytes that
differ, and which robot, pilot or screen they belong to. A spec that starts with `fight/` is tested in a running fight, one with
`lab/` in the mech lab, and one with `melee/` on the screen for choosing a pilot:

```
GAME=/path/to/copy ../tools/recomp/selftest.sh ./omf-trace 3a0c4:p64 2eb3c:p64,i0..2,b0x84385=0..2
GAME=/path/to/copy ../tools/recomp/selftest.sh ./omf-trace fight/30908:n40,u
GAME=/path/to/copy ../tools/recomp/selftest.sh ./omf-trace $(grep -v "^#" ../tools/recomp/selftests.txt)   # all saved specs
```

The random values are the same each time; `OMF_SELFTEST_SEED=N` tries others, which can find rare differences.
With some seeds the specs of `input_menu` never end, in the original either: it waits for a held key while it
sets up a custom keyboard, and a test can't hold one.

Whole fights are compared like this too (`fight/30c08:...`, the fight loop): setting up the arena, all rounds,
the bonuses, Fire and Ice, menus, and playing a recording. So are whole games for one or two players
(`4dc30:...`), from choosing the pilots to the end, and whole visits to the mech lab (`lab/3f218:...`): new pilots,
upgrades, tournaments with their fights, and the simulator. The specs of `game_main` (`38df4:...`) run the whole program,
from its command line to its end.

`OMF_SELFTEST_MS=T` starts a test T ms into the run, so that `OMF_KEYS` can bring the game to some
screen first; `OMF_SELFTEST_IN=ADDR` starts it when the game next calls the function at ADDR.

One difference from the original remains on purpose: when a sprite sticks out above the area it is drawn
into, the original works out which cells to refresh in the sprite's first visible row and above from two
variables it never set. `sprite_draw` starts them at 0. Both can refresh a few cells too many, but not always
the same ones. The cells drawn into are always refreshed, so at most a few pixels at the top of the screen change a
frame earlier or later; the self-test doesn't compare the picture's first eight rows for that reason. A replay of a
function that draws such a sprite (`photo_draw` or `draw_list_draw`, for example) can report a MISMATCH in
`g_dirty_cells`. The specs for fights leave those cells out (`X0x8728c=10`), those for the mech lab
five rows (`=50`), as its photos stick out more.

Whole fights can also differ, rarely, after a hazard of the arena has hit a robot: the original never sets the number
of the move that does it (`hazard_hit`), so what was in memory decides which of the opponent's moves the computer
values less from then on. The specs of the mech lab switch hazards off for that reason.

Recordings differ in three bytes that nothing reads, behind each checksum of a robot or an arena: the original writes
what happens to be on its stack there. So no spec of `game_main` records.

The self-test's stand-in for the sound driver answers at random, and an error from it soon ends the game. Specs of long
functions switch sound off (`b0x91e1d=0..0,d0x86aa4=0..0`), or they only compare what comes before the error: look for
"runs ended in a fatal error" in a test's output.

A replay of `run_order_program` always reports a MISMATCH: it starts another program, and the C library
keeps its stack pointer (`0x82978`) meanwhile, which differs. The two fixes in `input_menu` (see "Bugs
fixed") also show in self-tests of `config_menu` that open that menu, so its saved specs avoid it, but
not with every seed. Replays can also differ in three pointers of the C library (`0x82598`), which it sets at
the game's first floating point operation: our code does some of the same sums with integers, so that
operation can come later.

Four more checks:

- `../.venv/bin/python ../tools/recomp/soak.py ./omf-trace work/game_ref OUT --minutes 40` plays hours
  of the game with random keys at 30 times the speed (fights, tournaments, mech lab, menus, all the
  endings) and reports crashes, hangs, fatal errors, writes past the end of a memory block, and sounds,
  songs or memory piling up. Kept logs are in OUT. `--plan endings --seed 0 --runs 44 --speed 15` shows
  every tournament ending with every robot.
- `../.venv/bin/python ../tools/recomp/netplay.py omf-trace GAME OUT` plays network matches between two copies with random keys, on
  a good and a bad connection, and with the original code on one side and the hand-written code on the other. Every 60 frames
  of a fight the games compare a checksum of the robots and stop with "OUT OF SYNC ERROR" if it differs, so a mixed pair also
  compares the fight code.
- `../.venv/bin/python ../tools/recomp/linecover.py build|selftests|report` lists the lines of `src/`
  that no matching self-test or replay has run (give the replay `--lines`). Build again after changing `src/`.
  `selftests --part 1/4` runs every fourth test, as all of them take a while.
- `../.venv/bin/python ../tools/recomp/returncheck.py ../C/OMF/MASTER.DAT` finds original code that uses a
  result a hand-written function does not declare in `symbols.txt` (declared `void`, for example). The
  self-test and replays can't see that mistake, so run it after replacing functions.

A tool that is stopped halfway stops its games and deletes its temporary copies of the game. What it
has written to its OUT folder so far stays.

The last part of `fatal_error`, which ends the program, is only checked by comparing whole runs with `OMF_ORIGINAL=1`: a
self-test ends there.

## Bugs fixed

Add every fix here, as they are easy to miss among the changed lines of a rewrite. Bugs of the
original game, where our code differs from it on purpose:

| Bug | Fixed in |
|---|---|
| Tournament files were never closed: the game died after about 13 tournaments in one session | `tournament_enter`, `src/rivals.c` |
| Every recording kept with `SAVE_REC` on the command line left two files open: no file could be opened after about seven in one session | `file_copy`, `src/com.c` |
| In every two-player match, once both had chosen, memory after the frame buffer was changed, which could crash the game later | `melee_highlight_portrait`, `src/melee.c` |
| Rectangles, lines and grids whose width wrapped below zero overwrote all of memory | `fill_row`, `src/screen.c` |
| After choosing a player's input device, the help bar showed a wrong text ("ALUMINUM (EASY)") for one frame | `input_menu`, `src/setup.c` |
| With both players set to the same input device, the input menu could wrongly say that the other player already uses the chosen one | `input_menu`, `src/setup.c` |

Bugs of our own code or runtime, where it did not do what the original did:

| Bug | Fixed in |
|---|---|
| Rectangles, lines and grids starting left of the screen could crash | `fill_row`, `src/screen.c` |
| A blank file name opened the game folder: crash after losing a tournament match without money for repairs | `int21` (open), `runtime/dos.c` |
| Memory the game freed was never given back | `heap_free`, `heap_resize`, `runtime/dos.c` |
| Waits ended more than a timer tick late | `POLL_INTERVAL`, `runtime/io.c` |
| The ending of the one-player game got stuck: a key press moved its text on by one letter, not one line | `str_first_line`, `src/strings.c` |
| Fights ran 3-4% too fast, as not all code counted its instructions | `ICOUNT` in all of `src/` |
| Network play sent the wrong robot health (read 2 bytes too early) | `net_send_health`, `src/com.c` |
| Registers the original keeps were changed (no visible effect known) | `get_ticks`, `src/timing.c`; `music_play`, `src/masicall.c` |
| Arena objects of kinds 128 to 255 were not removed (no visible effect: the game only removes kind 27) | `arena_objects_disable`, `src/sprite.c` |
| With all 200 places for arena objects taken, an object a robot touched could turn into the wrong one, when what it left behind took its own place | `arena_hit_objects`, `src/arena.c` |
| A new menu item was marked as ready before its text was set (no visible effect known) | `menu_item_init`, `src/buttons.c` |

## Environment variables

| Variable | Effect |
| --- | --- |
| `OMF_DIR` | Game folder (same as `--dir`) |
| `OMF_HEADLESS=1` | No window |
| `OMF_NET=PLAYER,HOST[:PORT][,NAME[,LAG]]` | Network game with the copy on HOST, see "Network play" |
| `OMF_NET_LOSS=N`, `OMF_NET_DELAY=MS`, `OMF_LOG_NET=1` | For tests: lose N% of the packets that arrive, keep them back, log them |
| `OMF_DUMP_DIR`, `OMF_DUMP_EVERY` | Write every Nth frame (70 Hz) as PPM |
| `OMF_KEYS="ms:KEY[:hold],..."` | Scripted key presses (`ENTER`, `ESC`, `UP`, …, or a hex set-1 scancode), held `hold` ms (default 80); they may overlap, as in Alt+R |
| `OMF_TYPEMATIC=delay,period` | Emulated keyboard auto-repeat in ms (default `500,16`; host key-repeat is ignored) |
| `OMF_RUN_MS` | Exit after N milliseconds |
| `OMF_LOG_DOS=1` | Log DOS/DPMI calls |
| `OMF_NO_SOUND=1` | No audio (headless runs are silent unless `SDL_AUDIO_DRIVER` is set, e.g. `disk`) |
| `OMF_LOG_MASI=1` | Log sound driver calls |
| `OMF_COVERAGE=file` | (tracing build) write the guest functions called and how often |
| `OMF_RANDOM_KEYS="seed:KEY KEY ..."` | Keep pressing random keys from the list once `OMF_KEYS` is done |
| `OMF_EASY_WINS=1` | Player 1 keeps full health and player 2 has almost none after player 1's first move, to reach the endings |
| `OMF_GUARD=1` | Log writes past the end of the game's memory blocks (checked every frame) |
| `OMF_ORIGINAL=1` | (tracing build) use the original code of every rewritten function, to compare whole runs |
| `OMF_STATS=1` | Print the sounds, songs and memory in use at exit |
| `OMF_NO_IDLE=1` | Don't sleep while waiting for the next frame |
| `OMF_CYCLES` | Guest CPU speed in instructions per ms, like DOSBox cycles (default 14500; 0 = unlimited). Fight speed depends on it |

## Debugging the translation

Build with `make EXTRA_CFLAGS=-DOMF_TRACE`, then:

- `OMF_TRACE_FN=0x39524,...` logs calls to those guest functions.
- `OMF_TRACE_RET=1` logs returns that don't go back to their call site.
- `OMF_SNAP=addr[:n] OMF_SNAP_DIR=dir [OMF_SNAP_EXIT=T]` snapshots the machine before/after the nth call of a
  function; `../.venv/bin/python ../tools/recomp/difftest.py dir/snap_XXXXXX_before.bin`
  replays it in the Unicorn reference CPU and diffs registers and memory.
  With `OMF_SNAP_EXIT` the game ends once that is done, or T seconds after the call began.
