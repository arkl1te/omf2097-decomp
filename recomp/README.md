# One Must Fall 2097 — native recompilation

`MASTER.DAT` (the real game: Watcom C/C++32, DOS/4GW) statically recompiled from x86 to C,
running natively on Linux and Windows with SDL3 + OpenGL. The game's original data files are still needed.

## Build and run

```fish
make -j16
./omf                    # finds ../C/OMF next to the executable
./omf --dir /path/to/omf # or point it at any game folder
```

Without `--dir`/`OMF_DIR` it looks for `MASTER.DAT` in the current folder, the executable's (or AppImage's)
folder, and `OMF`, `C/OMF` and `../C/OMF` next to the executable. Fatal errors are also shown in a dialog box.

Other arguments go to the game. It has undocumented ones for fights: `REC` records each one in `LAST.REC`,
`PLAY NAME` plays a recording and then quits, and `REC SAVE_REC` also keeps every finished one, as
`OMF00000.REC` and so on. A recording only plays with the same arena files. `MO` switches the music off, `SO` the
sound effects, and `ADVANCED` adds the advanced options to the GAMEPLAY menu.

Needs gcc or clang, SDL3, libepoxy and libopenmpt. The executable checks that `MASTER.DAT` is the exact
version it was recompiled from.

The game writes `SETUP.CFG` and `SCORES.DAT` into its folder, as the original does, and `ENDINGS.DAT` (see "Endings"). If the
folder has no `SETUP.INI` / `SOUNDCRD.INF` (normally written by `SETUP.EXE`), built-in
defaults are used (English, no sound card) without creating the files.

Sound: the MASI sound driver is replaced by `runtime/masi.c` — PSM music through libopenmpt,
effects from `SOUNDS.DAT` mixed in software, output through SDL3 audio.

### Windows

The same Makefile builds `omf.exe` with [MSYS2](https://www.msys2.org), in its UCRT64 shell:

```sh
pacman -S make mingw-w64-ucrt-x86_64-{gcc,pkgconf,sdl3,libepoxy,libopenmpt}
make -j16 CC=gcc
```

Outside that shell it needs the DLLs of these packages next to it. Don't copy it into the game's folder under this name, where it would
replace the original `OMF.EXE`. It has no console window: `omf.exe 2> log.txt` keeps what it logs. The self-tests only run on Linux.

What differs between the systems is in `runtime/posix.c` and `runtime/windows.c`, and in the sockets of `net.c` and `discord.c`.

### Builds by GitHub

`../.github/workflows/build.yml` builds both on each push to `main` that changes `recomp/`, for each pull request, and by hand
(Actions, Build, Run workflow). They are under Artifacts at the bottom of the run's page, for people who are signed in to GitHub:

- `omf2097-windows-x86_64`: a zip with `omf2097.exe` and its DLLs.
- `omf2097-x86_64.AppImage`: for Linux with glibc 2.39 or later. Make it executable first (`chmod +x`).

They contain nothing of the game: put them into the game's folder, or next to it if it is called `OMF`. The workflow can't play, as it doesn't have the
game's files. It only checks that both programs start and say that these are missing.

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
| `runtime/bloom.c` | Halos around what shines (what does is worked out in `src/glow.c`) |
| `runtime/masi.c` | MASI sound driver replacement: music (libopenmpt) and effects mixer |
| `runtime/net.c` | Stand-in for the network drivers of the original (`NETIPX.EXE`, `NETARENA.EXE`), over UDP |
| `runtime/discord.c` | Connection to the Discord app (what it shows is written in `src/presence.c`) |
| `runtime/os.h`, `posix.c`, `windows.c` | What the operating system does: memory, sleeping, paths |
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
(`OMF_NET=1,192.168.1.20,ANNA,2`). It isn't encrypted and only meant for people who know each other. It
was tested between two copies on one computer, and between Linux and Windows on two computers in the same Wi-Fi.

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

Whole fights can also differ after a hazard of the arena has hit a robot: the original never sets the number
of the move that does it (`hazard_hit`), so what was in memory decided which of the opponent's moves the computer
values less from then on. In the normal build it is always none. The specs of the mech lab switch hazards off for that reason.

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
original game, where our code differs from it on purpose. Where a saved self-test would notice, the fix asks `FIXED`
(`src/guest.h`), which is always true in the normal build. In the tracing build self-tests and snapshots leave those mistakes in, so
that they can compare with the original; `OMF_KEEP_MISTAKES` chooses it for other runs.

| Bug | Fixed in |
|---|---|
| Tournament files were never closed: the game died after about 13 tournaments in one session | `tournament_enter`, `src/rivals.c` |
| Every recording kept with `SAVE_REC` on the command line left two files open: no file could be opened after about seven in one session | `file_copy`, `src/com.c` |
| In every two-player match, once both had chosen, memory after the frame buffer was changed, which could crash the game later | `melee_highlight_portrait`, `src/melee.c` |
| Rectangles, lines and grids whose width wrapped below zero overwrote all of memory | `fill_row`, `src/screen.c` |
| After choosing a player's input device, the help bar showed a wrong text ("ALUMINUM (EASY)") for one frame | `input_menu`, `src/setup.c` |
| With both players set to the same input device, the input menu could wrongly say that the other player already uses the chosen one | `input_menu`, `src/setup.c` |
| Fights got slower with every spark, nut and bolt in the air, up to 4 to 5 times with `BIG` (see "Particles and slow motion" below) | `is_particle`, `src/objects.c`; `cost_free_begin`, `runtime/io.c` |
| F9 made a fight slower only once, and F10, which should make it faster, quit the game, everywhere. Both now work once per press, from 0 to 10 | `handle_keys`, `src/fight.c`; `menu_input_poll`, `src/input.c` |
| When a move shook the screen sideways, holes could stay in the names and bars at the top: the columns that came into view were copied before anything was drawn over the background | `columns_show`, `src/arena.c` |
| Moves that let the player steer the robot in the air ("cx" and "cy") ignored up and down | `steer`, `src/animate.c` |
| A robot thrown against a wall by a move such as Flail's was no longer mirrored while it bounced off | `bounce_off_wall`, `src/animate.c` |
| In Flail's spinning throw the opponent never came to the front when Flail was the second player's: which robot is drawn first depended on that | `spin_place`, `src/spin.c`; `har_draw`, `src/animate.c` |
| Back and kick (or punch) right after a throw that puts the opponent behind the robot, such as Jaguar's suplex, did the move without back, as the robot turned round only after it had read the direction. Now it turns as the throw ends. Shadow, Thorn, Shredder and Gargoyle have such throws, too | `turn_after_throw`, `src/tick.c` |
| The electric walls of the Power Plant never did their 20 damage. The move that does it now starts empty and is forgotten afterwards | `har_hurt`, `src/hits.c` |
| Whether the computer liked one of its opponent's moves less after a hazard's hit depended on what was in memory | `hazard_hit`, `src/arena.c` |
| Winning a tournament fight without a single attack could end the game with a division by zero | `comes_now`, `src/labfight.c` |
| Conditions for hidden opponents: the one for the arena looked at the robot's field, and the one for wins ended the game for a player without a defeat, who now meets it. As with the robot, 0 means any arena, so the Stadium can't be asked for | `comes_now`, `src/labfight.c` |
| More than ten tournament files overwrote other variables. Now there is room for 1000 | `tournament_name`, `src/lab.c` |
| "SELECT PHOTO FOR PILOT" left out the new pilot's name | `choose_face`, `src/lab.c` |
| `ONE_PLAYER`, `TWO_PLAYER` and `TOURN` changed the first player's controls, not the second one's | `main_menu_run`, `src/main.c` |
| The news always said "Stadium", whatever the arena | `news_text`, `src/newsroom.c` |
| The arrow keys changed the arena at the mechanic's, where it isn't shown | `shop_run`, `src/shop.c` |
| The Katushai ending had no lightning in about 60% of the cases, and never when E showed it right after the start: the game's random numbers repeat after 256, and nothing else there uses any. Now it strikes every 5 to 6 seconds on average | `lasting_below`, `src/random.c`; `screen_animate`, `src/arena.c` |
| A key pressed while the ending of the one-player game faded in left it that dark until its next part. The picture also stood still while the key was held | `ending_show`, `ending_fade_finish` and `ending_key`, `src/scenes.c` |

Bugs of our own code or runtime, where it did not do what the original did:

| Bug | Fixed in |
|---|---|
| Rectangles, lines and grids starting left of the screen could crash | `fill_row`, `src/screen.c` |
| A blank file name opened the game folder: crash after losing a tournament match without money for repairs | `int21` (open), `runtime/dos.c` |
| Memory the game freed was never given back | `heap_free`, `heap_resize`, `runtime/dos.c` |
| Waits ended more than a timer tick late | `POLL_INTERVAL`, `runtime/io.c` |
| The ending of the one-player game got stuck: a key press moved its text on by one letter, not one line | `str_first_line`, `src/strings.c` |
| Fights ran 3-4% too fast, as not all code counted its instructions | `ICOUNT` in all of `src/` |
| Fights ran 9% too fast, as only the game's own instructions were counted, not the CPU time of its sound driver, of interrupts and of ports | "CPU speed" in `runtime/io.c` |
| Fights in a window ran 3% too slow, and slower the more there was to draw, as the time for drawing was taken from the game. It now makes up for it | `drawing_ns`, `runtime/io.c` |
| A robot that left the screen in slow motion was cut off above its lower edge (or below the upper one), above all when it jumped into the hole in the Fire Pit to meet Fire or Ice: the window moved a picture that already ended at the edge | `glide_edge_begin`, `src/glide.c`; `robot_beyond_edges`, `src/sprite.c` |
| Network play sent the wrong robot health (read 2 bytes too early) | `net_send_health`, `src/com.c` |
| Registers the original keeps were changed (no visible effect known) | `get_ticks`, `src/timing.c`; `music_play`, `src/masicall.c` |
| Arena objects of kinds 128 to 255 were not removed (no visible effect: the game only removes kind 27) | `arena_objects_disable`, `src/sprite.c` |
| With all 200 places for arena objects taken, an object a robot touched could turn into the wrong one, when what it left behind took its own place | `arena_hit_objects`, `src/arena.c` |
| A new menu item was marked as ready before its text was set (no visible effect known) | `menu_item_init`, `src/buttons.c` |

### Particles and slow motion

A fight goes as fast as the emulated CPU allows (`OMF_CYCLES`), so in the original everything that flew around made it slower, and the
picture stuttered. Here a fight keeps its speed, whatever flies. What is left is the slow motion that the game makes on purpose, as it
waits before each frame after the last blow (`advance_round`).

**What it costs.** The work on particles is always counted, but between `cost_free_begin` and `cost_free_end` it takes no time in the
speed limit. That covers making and moving them, passing over them in the list of objects, and drawing dust and the screen cells that
only it has changed (`cell_mark`, `src/screen.c`). Code that does something for each object in a fight should use `object_cost` for
what it counts, or the slowdown comes back. To check that, play one recording with and without `BIG`: each frame should take as long.

**The flash of an explosion** lasts a number of frames, and in the original debris made these longer. So here each of them waits a
little (`flash_wait`, `src/glide.c`), which makes the flash last as long as it did: about 0.17 s for a destruction, 0.7 s for
Kreissack's.

**What is seen.** The window is drawn 70 times per second and shows what is between the game's frames:

- Sparks and scrap (`src/particles.c`) are drawn over the frame, on their way from where the game had them in the last one to where it
  has them in this one, in steps of a quarter of a pixel. So they fly as fast as in the game, also in slow motion. They also fly in
  depth, see "Depth" below. Menus cover them, and robots those behind them (`particles_front_begin`). Dust and debris of the arena are
  drawn as before.
- After the last blow (`src/glide.c`) the frame is taken apart into its background and what each drawing has changed, and robots, their
  shadows, objects and the shaking of the screen glide in the same way. Poses still change as often as the game has pictures for them
  (and Jaguar and Katana have some more, see "Smoother scrap and destruction moves of Jaguar" and those after it).
  The window is one frame behind meanwhile, the shaking too: it takes the game's scroll when the frame comes, and gets there at the same
  time as the robots (`shake_frame_shown`). The columns that the game blackens at the edge while it shakes, and what is left of the frame
  before while the new one is still being copied, are left out (`is_other`). The photo for the news, which is taken then, takes no time.

Nothing in a fight may ever read any of this: recordings and network games must not depend on it.

The gates that close at the end of the North American tournament (`src/gates.c`) are shown in a similar way: the game moves them by a
pixel seven times per second and darkens what is behind them three times, while the window works out from the script where both are at
this moment. They take as long as before. For the World Championship see "Smooth robots at the end of the World Championship".

**Compared with the original** in DOSBox-X at 14500 cycles with its Sound Blaster 16, playing the same recordings: a frame of a fight
without debris takes 20.9 ms in both. With `OMF_PARTICLE_COST=1`, four whole fights take 122.1 s here and 122.5 s there. Without it
they are about 5% shorter, as debris costs no time.

To measure that again: let the game's `SETUP.EXE` set up the Sound Blaster (it writes the port and the interrupt into `MDRV004R.MUS`,
not only into `SOUNDCRD.INF`), as the sound driver takes 5% of the CPU, and set `joysticktype=none`. With a controller connected
DOSBox-X has a joystick, and the game needs 8% of the CPU to read it.

`OMF_PARTICLE_COST=1` brings the original's way back: particles always slow the fight down, and only its own frames are shown. `speedcheck.py` sets it.

The HIT PAUSE setting still stops the robots when a move hits, and the sprites that some moves leave behind with the best
shadows still cost time: neither has to do with particles.

### Depth

In the original, sparks and scrap only fly sideways and up. Here they also fly away from the screen and towards it, bounce off what the
arena's picture shows, and are smaller the farther away they are. The game still says how high scrap is, when it hits the ground and how
long it lasts. What is sideways and in depth is worked out for the window alone (`struct flight`, `src/particles.c`).

The table `rooms` has the room of each arena, measured in its picture: the horizon, and the walls as seen from above. How far the back
is behind the robots, in pixels of the game:

| Arena | Back | Size there | Normal size |
|---|---|---|---|
| Stadium | 80 | 0.59 | 0.75 |
| Danger Room | 480, in the dark | 0.32 | 0.86 |
| Power Plant | 322, the fence, and 668, the edge of the platform | 0.40, 0.25 | 0.84 |
| Fire Pit | 172 to 261: a hexagon, with the pillars in its corners at the back | 0.44 at the farthest | 0.84 |
| Desert | open; at the sides are the force fields, up to 125 | | 0.86 |

Sprites have their own size, x1, at the nearest place to the screen, which is where something that lies on the ground can still just be
seen at the lower edge (`LOWEST`). They bounce back from there. The normal size is the one next to the robots, and follows from that. A new
arena needs an entry in `rooms`; without one it gets the Stadium's.

The speed in depth is random, but the same whenever a recording is played (`chance`). The game's own random numbers must not be used for it.
Its sounds of scrap hitting a wall still come when scrap would have hit the original's walls.

**The fence of the Power Plant** (`src/fence.c`) has holes. Its posts, the seven chains between each two of them and the rail on top are
round obstacles, measured in the picture. Scrap and sparks bounce off what they hit, or are only turned aside if they graze it, and chains
take more of their speed than posts. Else they go through, also below the lowest chain and over the rail. Outside they are seen behind the
fence, and can hit it from there, too. What comes off a robot always begins inside.

**The dark of the Danger Room** (`light_at`, `src/particles.c`). Its picture is lit from above and in front, and the roof of the tunnel is
in the way of that light. Scrap gets as much of it as the bricks beside it: on the floor all of it up to 80 pixels behind the robots, half
at 223 and none at 660. The higher it flies, the sooner it is in the shadow, whose edge on the walls comes down from 112 pixels above the
floor at a depth of 70 to about 25 at 270. In the shadow it only has a little of the colour around it in the picture, such as the blue
below the roof. Its glow gets weaker, too, but sparks give off their own light and stay bright. Robots don't change.

### Loading

The original loads as fast as an old PC could, and the speed limit made ours just as slow: about 0.6 s to enter the mech lab and
1.8 s for an arena. What is done between `loading_begin` and `loading_end` (`runtime/io.c`) is counted, but takes no time in the
speed limit, so now both take a few hundredths of a second. The fades between the screens are as long as before. Three things
depended on slow loading:

- `voices_finish` waited up to a second for the last sound effects before each new screen. They now go on while it is loaded,
  still for a second at most (`masi_ring_out`, `runtime/masi.c`).
- The music gets quieter along with the progress bar. The mixer follows its volume at a limited pace, so that it still fades out.
- A key held for long chose something on the next screen at once. `wait_let_go` (`src/input.c`) waits until it is let go, but no
  longer than about the time loading used to take. Call it before loading, which forgets the keys that are down.

`OMF_LOADING_COST=1` makes loading as slow as it was. `speedcheck.py` sets it, and self-tests and runs with `OMF_KEEP_MISTAKES=1`
do the same.

## Additions

What the original doesn't have. It asks `FIXED` too, so self-tests don't see it.

### Glow

Lightning, shots, flames, explosions, sparks and the brightest parts of an arena have halos. GLOW in the VIDEO OPTIONS menu sets how
strong they are: OFF, LOW, MEDIUM (from the start) or HIGH. It takes the place of an entry that the original never shows (MENUS), and is
kept in a byte of `SETUP.CFG` that nothing in the original uses.

- **What shines** (`src/glow.c`). The colour alone doesn't tell: the roof of the Stadium has the colours of lightning, and "FIGHT" the
  red of flames. So while the game draws a sprite, it is noted which of its pixels shine, from all the colours it is made of. The palette
  has the same places for effects in every arena: lightning and shots 224 to 231, flames 240 to 243, and red, blue and yellow
  only in sprites with flames or of nothing but such colours. The intro and the Katushai ending have palettes, and lightning, of their own.
  The strengths are in `arena_strengths`, those of the arenas' lamps, embers and sun in `background_strengths`.
- **How it is shown** (`runtime/bloom.c`). The light goes into a floating point picture, so that it can be brighter than white, is
  spread out in six sizes and added to the game's picture in linear light. A curve brings the sum back to what a screen can show. It is
  still a normal picture for the monitor, not an HDR signal. Pixels that no light reaches stay exactly as they were, and without
  anything that shines the picture is drawn as before.

**Flashes.** While one colours the whole screen (a destruction, Kreissack's defeat, the lightning of the intro), the window also blurs the
picture: the stronger the flash the more, and it gets sharp again as the flash fades. Scripts say how strong it is (`glow_flash_note`),
and `glow_flash` in `src/glow.c` makes it smooth. The widest blur is `WIDEST` in `runtime/bloom.c`. With GLOW off there is none.

Nothing in a fight may read any of this either.

### Explosions

**Heat** (`src/heat.c`). When Kreissack is beaten, red fills the screen until he explodes, stays for some frames and fades. The body of a
robot that is destroyed does the same here, in the colours of the explosion: it turns red, orange, yellow and white within the two frames
before the impact, glows, stays so until just after the pieces have come, and is back to normal 10 frames later. The impact is the first
fireball right before its script scatters as many pieces as only an explosion does (`explosion_find`). Flail's victim explodes as soon as it
hits the wall, so it is hot at once. Scraps don't do this, only moves that destroy (`har_is_destroyed`) and Kreissack's defeat. Only the
palette of the picture changes, and only with the setting that lets robots change colours at all.

**Pieces** (`explosion_pieces`, `src/hits.c`). The original scatters 20 to 50 pieces, by the move that destroys the robot, and mostly 40.
Here it is 80 for a medium robot, and more or fewer by the robot's own mass, whoever destroys it:

| | Jaguar | Electra | Chronos | Shredder | Shadow | Thorn | Katana | Nova | Pyros | Gargoyle | Flail |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Volume | 152 | 154 | 163 | 204 | 211 | 217 | 220 | 296 | 327 | 369 | 427 |
| Pieces | 48 | 49 | 52 | 65 | 67 | 69 | 70 | 95 | 105 | 118 | 137 |

The game has no masses, so they are volumes, measured in `MECHLAB.BK`. It has 20 pictures of each robot, 18 degrees apart, all at the scale
of the fights. The volume is made of the points that lie inside the outline in at least 19 of them, seen by a camera 340 pixels away that
looks down by 16.5 degrees. These were fitted so that the volumes have the same outlines as the pictures: they cover 90 to 98% of them.
Hollows that no outline shows are counted, so Gargoyle, with its folded wings, is the least certain: 270 to 460.

Fewer pieces, as from hits and scraps, are as many as in the original. With `BIG` there are up to 199, which is all the game has room for.

**More of them in the window** (`struct extra`, `src/particles.c`). While a robot is being destroyed, the window shows twice the scrap that the
game has, and four times the sparks: `SCRAP_SHOWN` and `SPARKS_SHOWN` in `src/hits.c`. So there are twice as many pieces as in the table. Most
destructions only throw scrap; Pyros's also throws sparks. The game has no room for that many, so it knows nothing of the others, and fights and
recordings don't change. `har_scatter` says where they start and how fast, and `extra_advance` moves them by the game's rules, each on its own way:
they fall, bounce, come to rest and fade out. They make no sounds, but they do leave marks in the sand of the Desert. With `OMF_PARTICLE_COST=1`
there are none.

### Dents and scratches

The robots in a fight have the marks that the mechanic shows afterwards (`src/dents.c`): the same ones, on the same parts, and as many of them. With full health
there are none. They are gone in the next round, when the health is back.

**One set for both.** For each robot and round 64 marks are laid out on the mechanic's picture of the robot, as `damage_draw` (`src/shop.c`) does, at random
places of which many miss the robot (`layout_make`). How many of them are there follows from the lost health by its formula, too: 170 for all of it. From the 65th on
they go over the first ones again and make them deeper, as the game's random numbers repeat there. The fight shows those that hit the robot, and `damage_draw` then
gets the same set from `dents_mark`. It still draws its random numbers, so that nothing after it changes.

**On the same part** (`src/follow.c`). The game has only pictures of the robots and doesn't know what in them is an arm. So 60 to 140 spots are spread over the mechanic's
picture and looked for in the 100 to 180 pictures of the fights: what is around a spot looks much the same in a similar picture, and spots next to each other move together.
From the mechanic's picture it goes to the most similar one of those in which the robot stands or has won, and then in small steps to all others. A mark lies as far from
the nearest spot as in the first picture. A robot seen from behind has its marks there in about the same places. Finding the spots takes 0.1 to 0.4 seconds for each
robot, once, on a thread of its own, so the fight doesn't wait for it.

**As strong.** The robots of fights are 0.62 times as large (`SCALE`). A pixel gets the average of what the marks do to what it covers on the mechanic's screen, times
`CLEARER`, as thin scratches would be fainter otherwise.

Only the window shows the marks (`dents_show`), and both pictures of the news: the photo of the hit (`fight_photo_take`), and the end of the fight, whose
last frame gets them once the fight is over (`show_last_hit`). During the fight the game's frame has none, as it looks there for the robots' colours to find out
what hits them, and light and shadows change these by their shades. While a robot is drawn it is noted which of its pixels have a mark, and what is
drawn over it later covers them. So fights and recordings don't change. With `OMF_PARTICLE_COST=1` there are none.

### What a hit has cost

In the original the health bar only shrinks by and by, one percent per frame, so it is hard to see how much a hit did. Here both bars, health and stamina, shrink
at once, and the part that was lost stays yellow for half a second before it goes away, one percent per frame (`struct loss`, `src/fight.c`). A hit that comes
meanwhile adds to it, so the damage of a combo is seen as a whole. Stamina that comes back covers the yellow part. When a robot is beaten, its stamina bar is
empty at once, as in the original.

The game's own numbers for the bars (`g_health_shown1` and so on) go on as before, and drawing the yellow part takes no time in the speed limit, so fights and
recordings don't change. `STAYS` in `loss_advance` sets how long it stays, `losses_draw` has the colours, which are the same in every arena. With
`OMF_PARTICLE_COST=1` the bars are the original's.

### Faces and rounds won

The original shows the pilots' faces between the bars only in tournaments. Here one- and two-player games have them, too, at the same place and of the same size.
The game's own pilots have no photo, so their pictures come from the screen before the fight, in `VS.BK` (`src/portraits.c`). Fire and Ice have none.

The lamps for the rounds won were where the faces are now. They are below each player's bars instead, and begin at the end next to the face and
fill up outwards, so the two sides mirror each other (`round_lamps_show`, `src/arena.c`). Tournaments are as they were.

Fights and recordings don't change. With `OMF_PARTICLE_COST=1` all of it is the original's.

### Choosing colours

In the original, each press of one of the robot's three colour buttons (BUY and SELL menus of the mech lab) went on to the next colour. Here
it shows all of them as swatches (`lab_swatches`, `src/lab.c`; the rest is in `src/paint.c`): the sixteen standard colours and the pilot's own in
the first row, the bought ones below. The robot shows the selected one. Enter (or punch) or a click takes it; Escape, kick or the
right mouse button goes back to the one before. Two rows are seen at a time, and with more a bar on the right shows which ones.

The swatches use entries of the palette that nothing else in the lab uses while they are shown (`swatch_entry`), whatever the
robot and the photo. That is room for two shades of each colour, or four while there is only one row.

### Buying colours

The BUY menu of the mech lab has a PAINT button on the right (`src/paint.c`). It offers the robot colours of up to five other pilots,
shows their photos, and paints the robot in the selected ones. The photos share their entries of the palette with the rest of the screen,
so it is the window that fades them together with the panel (`vga_fade`, `runtime/io.c`). Once bought, the first, second and third colour of that pilot are among the swatches
for the first, second and third colour of the robot.

Each pilot's colours have three levels, bought one after the other. In the first, each colour is for the same part of the robot as with
that pilot; the second and the third move all of them on to the next part. With all three, any of the colours can be on any part, so the
whole robot can have the same one. The next level is on offer as soon as one is bought. After each answer the
shop is there again, until the player leaves it or nothing is left. Of the player's
own portrait, the first level is there from the start and the other two can be bought. Ariel's robot has the first standard colour
everywhere, not those of the photo, so there is only one level.

Whose colours can be on offer:

- The portraits for new pilots, the player's own among them.
- Rivals that the player has beaten in their own place in a ranking, and who aren't in the present tournament, not even as hidden
  opponents. Everybody is in the World Championship, so there it is enough to have beaten them before in the ranking of another
  tournament.
- Champions (Raven, Jaqouline, Nicoli and Ian Tavares) and those who only come as hidden opponents (Iceman, Jazzy, Angel, Devan
  Shell, Eva Earlong and Bethany): only once beaten in every tournament they are in. For the present one
  the same holds as for the others, so of these only the first three can be on offer during the World Championship.

Who that is comes from the four tournament files and their photos, by name. Other tournaments don't count. The offers change after
each fight of a tournament, not after one in the simulator.

Each level costs $1,000K x wins / defeats x 1 (aluminum) to 4 (heavy metal). The wins and defeats are those of the pilot whose colours
they are, as the simulator shows them: rivals fight each other hundreds of times before and during a tournament. The game forgets them
when the player enters another one, so the pilot's file keeps the last ones. For somebody the player hasn't met since this was added
they are those of the tournament files, added up over all of them. The portraits for new pilots, Iceman, Angel, Devan Shell and
Bethany have no fights and count as 1.

What was bought, who was beaten and what is on offer is at the end of the pilot's `.CHR` file. The original game can load that file,
but leaves those out when it saves it. Wins from before this was added aren't known. The texts are only in English.

### Renaming pilots

DELETE in the main menu of the mech lab is now MANAGE, which opens a menu with RENAME and DELETE (`manage_pilots`, `src/lab.c`). RENAME
offers all saved pilots, the present one first; DELETE leaves that one out, as before. The old name is highlighted, as in the
scoreboard. A pilot's file is called after the first eight letters of the name, so it gets a new name, too; everything else in it stays as
it was (`file_rename`). The old file is only removed once the new one is complete. A name whose file belongs to another pilot is refused.
Both buttons are copies of those in the main menu (`manage_entries`, `src/mechlab.c`). The new texts are only in English.

### Enhancements of the robot

Behind the name of the robot in the mech lab is a + for each level of its enhancement, up to three (`robot_name`, `src/labdraw.c`). They
come from destroying the robots of hidden opponents. A pilot has them for each model separately, so they change with the robot shown
in the TRADE menu, and are there again when the pilot goes back to a model. The simulator shows them for the player's own pilots.

### Several levels at once

In the mech lab, choosing power, agility or endurance, or an upgrade of the robot in the BUY menu, no longer buys one level: left and
right first choose how many (`buy_levels`, `src/lab.c`), and holding the key goes on. As many can be chosen as the money pays for and
as there are left. The gauge is framed in yellow and shows the levels that are added; beside the menu is the total cost. Enter (or punch)
asks whether to pay it. NO goes back to choosing, Escape or kick to the menu. If only one level can be bought, the original's question
comes at once, and NO goes back to the menu. A level costs what it did, and the new texts are only in English. SELL still sells one at a time.

### Smooth flames in the Fire Pit

Each torch has four pictures, shown for 4 to 8 ticks each. When the Fire Pit is loaded, seven more are made between each of them and the
next (`src/flames.c`), so 32 instead of 4, and a flame changes in nearly every frame. They are worked out from the four: each pixel
of a flame goes to one of the next picture, together with its neighbours and rising a little (`RISE`), while others go out at the tips and new
ones come from the bottom. That takes less than a tenth of a second, once; the pictures are kept until the game ends.

The original four are replaced as well, by ones with only the flame and the same corners as the others. They also have some of the wall in them, so the fire that
the window draws from them (see "Fire") had another shape for a single frame.

The scripts, and with them the light that the torches throw on the walls, are the original's. The draw list keeps the original's picture,
too: `draw_list_instead` (`src/sprite.c`) draws another one in its place at no cost and counts what the original would have taken, so the fight
keeps its pace. The Ice Pit, and the Fire Pit while Ice fights there, have only mist over the torches, which is as it was. With `OMF_PARTICLE_COST=1`
only the four pictures are shown.

### The spheres in the Fire Pit reflect

The original paints them as if they reflected the room: dark red, with the fire below the floor as a yellow spot at the bottom, the same wherever they are. In the window they are
balls of dark red metal, glowing from the fire below, that really do it (`src/globe.c`). From each pixel, 16 lines of sight bounce off into the room that `rooms` in `src/particles.c` describes. What they meet is taken
from the arena's picture: walls, pillars, ceiling, floor, and the torches with the flames of that frame. The half of the room behind the eye isn't in the picture and is taken for the same as the
back. The robots and what they throw are there, too, as thick as `THICK` says, but not sparks, scrap and shadows. The steeper a line of sight looks down on the floor, the more fire it sees through the holes.

They have only the colours of the painted ones, 152 (dark red) over red and orange to 159 (yellow): the brighter what is reflected, the hotter the colour, with a little of its own colour (`OWN_COLOR`).
The light from below keeps the bottom yellow (`BELOW_HEAT`); a robot in its way only makes it more orange (`THROUGH`). The other numbers beside these set how much the walls, robots and flames show.
They keep the pixels of the game, and each is the average of what its lines of sight meet. A sphere takes about half a millisecond.
In the game's frame they are still the painted ones, as a robot touches a sphere where the frame has colours 152 to 159, so fights and recordings don't change. With `OMF_PARTICLE_COST=1`
the painted ones are shown. `src/pearl.c` draws them, as it does those of the Ice Pit.

### Smoke in the Fire Pit

Below the ceiling of the Fire Pit hangs thin smoke from the torches, barely visible (`src/smoke.c`). It is a flat layer seen from below, so its billows are smaller and slower
farther back. It drifts to the left or to the right, as chance has it for each fight, curls on the way, and hangs down farther in some places than in others.

It is drawn like the sky of the Power Plant: over the frame, in the game's pixels, at the pace of the fight, not at all in a pause, and only where the frame shows the arena's own picture,
so robots, spheres, bars and texts are in front of it. Its colour is one of the walls', so it gets brighter and darker with them. Fights and recordings don't change. `THICK` sets how
visible it is, and the numbers below that how it looks. There is none in the Ice Pit, while Ice fights in the Fire Pit, as the torches are out, or with `OMF_PARTICLE_COST=1`.

### Smooth spikes in the Danger Room

Each of the five spikes has five pictures, shown for 10 frames each, and 14 when it is all the way out. When the Danger Room is loaded, nine more are
made between each of them and the next (`src/spikes.c`), so a spike moves in every frame. That is linear: each point goes straight from its place in
one picture to its place in the next, always at the same speed. For that the pictures are taken apart into the spike and its shadow, which bends where the
back wall meets the floor (`FLOOR`), and each is described by its edges. The shadow in between darkens the floor that is really below it.

The scripts are the original's. A spike only hits while it is all the way out, and that is when it stands still. As with the flames, another picture
is drawn at no cost (`draw_list_instead`), so fights and recordings don't change. With `OMF_PARTICLE_COST=1` only the five pictures are shown.

### Smooth force fields in the Desert

When a robot hits one of the two force fields, it lights up in 3 frames, stays like that for 22, and goes out in 10. For that it has five pictures,
and as it goes out the four darker ones are shown for 2 to 4 frames each. When the Desert is loaded, one more is made for every frame between two
pictures (`src/fields.c`), so a field goes out evenly, and to nothing instead of from the darkest picture. It lights up as before, as there each
frame already has a picture of its own.

The pixels of these pictures say how much brighter what is behind them gets, from 2 to 15, and all five show the same rays. So in between each pixel
goes straight from its light in one to that in the other. Each picture is seen as it is in the middle of its time, so there is as much light as before.
1 must never be drawn: in the game's table for mixing colours it is the dark blue of text boxes.

The script is the original's. As with the flames, another picture is drawn at no cost (`draw_list_instead`), so fights and recordings don't change. The
original's pixels cost time here, as they are mixed with the background: `draw_or_count_run` (`src/sprite.c`) does that work, too, and puts back
what was there. With `OMF_PARTICLE_COST=1` only the five pictures are shown.

### The shot of the Concussion Cannon

The original has one picture of Jaguar's shot, a flat streak, which it moves by 9 pixels with each frame, also when the player steers the shot
up or down (hyper mode). Here the window draws it (`src/shot.c`), on its way between two frames as with sparks. The trail is the way
the shot has come in the last four frames (`TRAIL`): it bends with the flight, and is shorter the slower the shot is.

- **Its size** is that of what hits: eleven points in a flat lozenge of 33 x 7 pixels. In straight flight the bright part covers just these, and the
  rest of the trail, which doesn't hit, fades. The points stay flat when the shot is steered, as that decides fights: something just behind a
  shot that flies up or down can still be hit where no trail is seen.
- **The burst** where it hits is the same object flying on. It has the original's pictures, turned the way the shot flew.
- The walls of the Ice Pit reflect both, and they cast a shadow of their own length.

The game's frame keeps the flat streak: `anim_hit_test` looks for the robots' colours on the screen, and the streak hides some of them.
`shots_frame_end` takes it out of the window's copy only. With `OMF_PARTICLE_COST=1` the original's picture is shown.

### The crystal of Chronos

The original has three pictures of what Chronos throws, a yellow, a red and a blue one, for three frames each. They show the same outline, and an edge in front
that goes from the right to the left by a third of the width from each picture to the next. Here the window draws the crystal's edges as lines
(`crystal_shape`, `src/shot.c`), so that it turns in every picture of the window, as fast as before, and flies on between two frames.

- **Its colour** goes from one to the next meanwhile (`heat_colors`), around the circle of hues: yellow, orange, red, purple, blue, green and back to yellow.
  Mixed directly, blue and yellow would be grey on the way. The shades are those of the game's palette, so a flash colours the crystal, too.
- Both of its shots are drawn like that, also when the player steers them in hyper mode. The pieces that fly apart where it hits have the original's pictures.
- In the walls of the Ice Pit it turns as well, but has only the game's colours.

As with the Concussion Cannon, the game's frame keeps the original's picture, so fights and recordings don't change. With `OMF_PARTICLE_COST=1` only the three
pictures are shown.

### Electricity

In the original, Electra's electricity and that of the Power Plant are painted into the pictures: straight lines that stay the same for as long as
a pose does. Here the window draws them (`src/electric.c`), also on the screen for choosing a robot.

- **Where it is.** The lines of each picture are followed once, when it is drawn for the first time (`lines_make`): where they branch and end, how
  thick and how bright they are. Round places, such as Electra's ball lightning and what grows on a raised hand, become balls of light (`balls_find`).
- **How it looks.** Along each line a discharge strikes about every 50 ms (`STRIKE`), each time on another jagged way and with other branches
  (`bolt_draw`), and still glows while the next one is there. Loose ends feel their way into the air. Thick lines are several discharges together.
  It has the pixels and the colours of the game (224 to 231, and white where it is hottest), so that it looks like a part of the robot's picture, and
  flashes and fades change it, too. The halo around it is the glow's.
- **Sparks** fly off it, fall and bounce off the ground (`sparks_step`): `SPARKS` for each pixel of a line, and sometimes a burst.
- **The Power Plant's fence** is in front of the lightning, which strikes the towers outside, and of its sparks. As all of it is blue on a blue sky, `posts` and
  `chains` say where the fence is, measured in the arena's picture (`fence_prepare`, `src/painted.c`). What hits a robot, or a wall that it touches, stays in front.

All times are in frames of the fight, so it slows down in slow motion and stands still in a pause. The game's frame keeps the painted lines, as
`anim_hit_test` looks there for the robots' colours, and the lines hide some. `painted_frame_end` (`src/painted.c`) takes them out of the window's copy only, and fills
what they hid of the robot with the colours beside them (`below_find`). So fights and recordings don't change. The shadows on the ground, the
reflections in the Ice Pit still show the painted lines. Shadow's ice and Nova's fists have the same colours, but are left as they
are. With `OMF_PARTICLE_COST=1` the original's pictures are shown.

### Fire

Pyros's flamethrower and jets, the engines of missiles, explosions, and the torches and fireballs of the Fire Pit are flat shapes in the original, which stay
the same for as long as a pose does. The window draws them (`src/fire.c`), in the pixels and colours of the game. `src/painted.c` takes the painted fire out
of the window's copy of the frame, as with electricity; `src/painter.h` says what the two have in common.

- **Where it is.** Each picture is looked at once (`flames_make`): how hot each place is, and which way the fire goes there: out of a nozzle and away from the
  robot, up from a torch, or to all sides from an explosion. It can reach a little beyond what is painted, most of all the way it goes, and up.
- **How it moves** (`flames_draw`). Noise streams along that way and makes the fire hotter and colder, so that tongues form, tear off and go out.
- **Turbulence.** A jet leaves its nozzle evenly and gets wilder the farther it goes: its noise grows from `CALM` to `WILD`, and it waves from side to side
  (`WAVES`).
- **Fire on top of it** (`struct flame`). Flames and embers come off (`FLAMES`, `EMBERS`), are carried along by eddies, rise and go out. They stay behind when
  the robot moves.
- **The ring of the Fire Spin** (`struct ring`), also in Pyros's scrap and destruction, which spin with the same pictures (`turn_of`). The two jets lie opposite each
  other and turn by 72 degrees from picture to picture. Each leaves a slash where it has been: pointed and hot at the jet, sharp on the outside, frayed on the inside, and
  thinner to its end. The turn is even, although the pictures jump. The half at the back is behind the robots, the other one in front. `SLASH`, `SLASH_LASTS`, `SLASH_IN` and
  `SLASH_UP` set how long and wide it is. It only shows: what hits is as before.
- **The guns of the planes in the Desert** have the same colours, but get muzzle flashes instead (`gun_find`, `flash_draw`): a star with a hot middle, different with
  every shot, at the gun where the original's picture has the large flash.

Fire is told by its orange (240 to 243), which nothing else has; texts and numbers with the same colours are left out. Of the arenas only the Fire Pit has some. The torches start from the pictures
described under "Smooth flames in the Fire Pit". The hidden opponent Fire has flames of its own (`src/fireman.c`, `src/vapor.c`). Only the window shows any of
this, so fights and recordings don't change. With `OMF_PARTICLE_COST=1` the original's pictures are shown.

### Smoother scrap and destruction moves of Jaguar

Between each two poses of these moves there is one more picture (`src/poses.c`), seven in the scrap move and four in the destruction. They are made
when Jaguar is loaded, which takes less than a tenth of a second: the table `finisher_poses` says where the joints are in each of the nine poses, and each
part of the robot (head, chest, upper arm and so on) is laid along the joints halfway between two of them. `finisher_changes` says from which of the
two poses each part is taken. The picture is shown at the end of the first pose's time, for a third of the shorter one of the two, but at least for a tick. So the moves
take as long as before, and each pose comes at the same moment.

Only the window shows these pictures, as the game finds out what touches a robot from its frame: `draw_list_pose` (`src/sprite.c`) makes
them a part of what the window puts together after the last blow, and takes them out of the frame again. So fights and recordings don't change. The poses of
the opponent are as they were. If the file of the robot has other pictures, or with `OMF_PARTICLE_COST=1`, only the original's poses are shown.

### Smoother scrap and destruction moves of Katana

Katana's swords swing far between two poses, so here there are two more pictures between each two of them (`src/katana.c`): 16 in the scrap move and
five in the destruction, where the first pose is too short for two. They are shown in the last two ticks of the first pose, one tick each, so each
swing has the same speed all the way, and each pose comes at the same moment as before.

- **Made of parts.** `src/katana_joints.h` says where the joints are in each of the twelve poses, which both moves share. Arms and swords swing around the
  joint they hang from. `src/between.c` lays the parts along the joints, also for the victory pose (below). A part has only the colours it is made of, which
  tells a sword from the chest behind it. `taken` in the table `changes` says where a part comes from another pose than the nearer one, such as a sword
  that is half hidden there.
- **Trails.** Some poses have the trail of a sword painted in. It stays in place as Katana goes on, and gets shorter from its end (`TRAIL_SHRINKS`).

The pictures are made when a player's Katana is loaded for the first time, in about 70 ms. As with Jaguar's only the window shows them, so fights and
recordings don't change. The poses of the opponent are as they were. If the file of the robot has other pictures, or with `OMF_PARTICLE_COST=1`, only the
original's poses are shown.

### Smoother overhead throw of Jaguar

This throw (punch with the stick down in a jump) goes through its poses in two ticks each, and Jaguar turns by 35 to 60 degrees from one to the
next. It has pictures in between, too, made in the same way as those above, so there is another picture with every tick, also when Jaguar
touches nobody. Jaguar is seen from the side here and turns as a whole, so all of its joints swing around the waist (`throw_poses` and
`throw_changes` in `src/poses.c`).

The throw itself begins in another pose than the one in which Jaguar has touched the opponent, up to 110 degrees farther. That pose is shown for
two ticks, and the first of them now shows Jaguar on the way there (`shown_first`).

The game has only three pictures of an opponent that is held, so in the same ticks it is turned with Jaguar's hands. `holds` says around which
point and how far. That works for every robot, as they all lie at about the same angles in these pictures. If the script of the throw is
another one, the opponent is shown as before.

As above, only the window shows all this. Here that happens in the middle of a fight, so the frame is also taken apart during the throw, but shown
at once: nothing glides, and the window isn't a frame behind (`at_once` in `src/glide.c`).

### Smoother suplex and jump of Jaguar

The suplex (forward and punch, close to the opponent) goes through five poses, which stay for one to four ticks. Now there is another picture with each tick on the way
from one to the next (`src/jaguar.c`): 14, some of them used twice, as the move goes back through its poses. `src/jaguar_joints.h` says where the joints are in each
pose, and `src/between.c` lays the parts along them. Arms and body swing around the joint they hang from, and the legs go straight, so the feet stay where they are. The pose
that is there for a single tick on the way back has another picture in the second half of its frame, too.

- **The opponent in the suplex.** The game shows it in only three positions, 40 to 100 degrees apart. In between, the nearer picture is turned around its middle, and
  that goes on a curve over Jaguar (`helds`, `on_curve`). Only the middle of each picture is needed for that, so it works for every robot. It still stays on its head
  for two ticks (`STAYS`), and then falls over, ever faster, but not into the ground (`turned_bottom`).
- `src/turned.c` turns the opponent here and in the overhead throw.
- **A jump forwards or back** is a somersault. The game chooses the pose by how fast Jaguar rises or falls, and skips some if that changes quickly, which depends on the pilot.
  The window has 63 pictures of the way around (`flip_make`), and shows four with each tick, on the way to where Jaguar will be in the next one. The script turns some poses
  upside down, but leaves out the one that would come first, so it turned by 95 degrees at once there; now all come, at places that make the turn even (`flip_way`).
  Jaguar's middle goes evenly, too, for which some poses are moved by a few pixels (`flip_center`). A jump straight up has pictures between its poses as well.

### Smoother strong crouching punch, roundhouse kick and sweep of Jaguar

These turn Jaguar's body around, and swing arms and legs towards the viewer and away: the punch (down-back and punch) goes through five poses, **the roundhouse kick** (back and
kick) through eight and **the sweep** (down-back and kick) through eleven. Now the window shows two or four pictures with each tick on the way from one pose to the next, one after
the other while it waits for the next frame (`poses_steps`, `glide_step`). The last pose of both kicks leads on to how Jaguar stands then, or crouches after the sweep if the player
holds down (`then` in `kinds`).

Two other ways failed. Made of flat parts, as in the suplex, Jaguar came apart where it turns, as another side of each part comes into view. Made of nothing but the two sprites,
where each pixel goes to the place in the other one that suits it best, an arm that swings far was there twice: it shrank in one place and grew in another, as nothing in the
sprites says that the arm stretched out and the raised one are the same. So `src/limbs.c` has to know the robot:

- **The limbs.** `src/jaguar_body.h` has Jaguar as 36 boxes that hang on each other, and how these are turned in each of the 26 poses, and at three moments on the way from each to
  the next. Feet go around the hips evenly there, and no deeper than in the two poses; those that stand go from one place to the other and turn on the way. All of it was measured on
  the game's own pictures, the 20 views of Jaguar in the mech lab and the poses themselves. This only worked out when the pixels were taken for what they are: not squares, as the
  screen has 320 x 200 of them on 4:3 (`PIXEL_SHAPE`).
- **The boxes are never drawn.** They only say where things go: each pixel of a sprite sits on the box that is seen there (`sit`), goes along with it, turns with it, and is hidden
  behind what is nearer to the viewer (`side_look`). So the pictures are made of the game's own pixels, and every limb is there once.
- **Both sprites** go along like this and then show the same limbs in the same places. The outline goes over from that of one to that of the other evenly, the colours and shades 1.7
  times as fast in the middle of the way, as details of both together look dirty (`moving_picture`, `SOONER`). What only one of them can know of comes from that one, such as the side
  of a leg that the other one doesn't show. Small things full of details, like the head, hands and spikes, are never mixed of two, but taken from one, nearly always the nearer pose
  (`whole`).
- **The rim.** In Jaguar's sprites nearly every pixel on the outline is at least as bright as shade 9 of 15, in a few moves 7, as the robot covers it only in part. The new pictures
  get this rim, too.

Counting only what is more than two pixels off, and beyond what the poses have themselves, a picture made of the two sprites alone had up to 292 pixels where no limb is, and up to
337 were missing. Now that is up to 4 and 6 (measured against the boxes). No picture has a loose piece. Another robot would need a table of its own.

All these pictures are made when a robot is loaded, in about 60 ms for Jaguar, on all cores. Each pose comes at the same moment as before, and only the window shows the new
pictures, so fights and recordings don't change. If the file of the robot has another script for the jump, or pictures of other sizes or at other places, or with
`OMF_PARTICLE_COST=1`, the original's are shown.

In a tournament the game chooses one of ten scripts for each of these moves when the fight begins, by how fast the pilot's arms (for the punch) or legs (for the kicks) are, and the
poses last from no tick at all to six. The pictures are made for all ten, and the window goes by the script that the move has at that moment (`timetable`). Before, it went by the one in
the robot's file, and at most speeds showed pictures of a way that Jaguar wasn't on.

The dents and scratches on a damaged Jaguar are carried over from the poses that each pixel of these pictures is from (`jaguar_origin`, `made_put` in `src/dents.c`). Looked for
in each picture anew, as in those of the game, they jumped to and fro.

When the next frame is late, or in a pause, the window went back to the game's own pose after a tenth of a second. Now it keeps the picture that it shows (`poses_there`),
also in the other moves with such pictures. As above, only the window shows all this.

### Smoother walk, strong crouching punch, sweep and standing kick of Shadow

Between each two poses of these there are eleven more pictures (`src/shadow_robot.c`): 44 for the walk, 33 for the strong crouching punch (down-back and punch), 66 for
the sweep (down-back and kick) and 33 for the standing kick. `src/shadow_joints.h` says where the joints are in each pose, and `src/between.c` lays the parts along them. How long a pose stays depends on the
pilot's agility, and for the punch and the sweep in a tournament on how fast the pilot's arms and legs are, as with Jaguar above. So in each frame the picture is shown that is nearest
to how far Shadow is on its way. Each pose comes at the same moment as before.

- **The walk**, forwards and back, has another picture in each frame, but only one: the robot itself moves on with the frames, and its feet would slip to and fro otherwise.
- **The attacks** have three or four pictures for each tick, shown one after the other while the window waits for the next frame, as in Jaguar's kicks.
- **Where Shadow turns**, two poses show other sides of its trunk (`how` in `ways`). In the punch and the kick the trunk stays as it is in the nearer pose there and only leans and goes along,
  while the arms swing from its shoulders and the legs go on (`trunk_keep`). What an arm hides of the trunk gets the colours beside it (`trunk_bare`).
- **The sweep** turns Shadow around once. Its trunk is bent as one between its shoulders and its hip, so it has the same outline from both poses when it changes from one to the other (`corners_go`).
  At the beginning and at the end Shadow turns so far that its two poses have nothing in common. In between it is seen as in another pose of the sweep that is mirrored (`mirrored`, `whole_make`).
- `claims` names the few places where the nearest joints would take a pixel for the wrong part, such as the forearm in front of the chest.

While Shadow stands or walks, the window puts every frame together from its parts, so that the look of the edges doesn't change whenever it takes a step (`shadow_robot_goes_on`). The pictures are
made when a player's Shadow is loaded for the first time, in about 35 ms. Only the window shows them, so fights and recordings don't change. If the file of the robot has other scripts or
pictures, or with `OMF_PARTICLE_COST=1`, the original's are shown.

### Flail's spinning throw

In this throw (forward twice, then kick) Flail holds the opponent with its chain and turns around, ever faster, before it lets go. The game has eight poses
of Flail for that, but only one picture of the opponent, which it moved to the left and to the right. A second player's Flail always hid it, too (see
"Bugs fixed"). Now the opponent really goes round (`src/spin.c`): behind Flail in one half of the turn and in front of it in the other, larger and
lower when it is near, with its face to Flail. The faster it gets, the more its head swings out (`lean_at`).

- **The opponent.** `MECHLAB.BK` shows each robot from 20 sides, in the size of the fights. For every tick, the nearest of these pictures is turned a little
  farther (`place_in_view`), laid over and put where the opponent is by then (`opponent_make`). There its arms are stretched out, as in the mech lab.
- **Flail** has a picture for each tick between two poses, up to seven, in the first two turns. The later ones show a pose per tick, as in the
  original. As with Jaguar's moves they are made of its parts: `joints` says where these are in each pose. The joints go around in circles, seen from the
  side, and each part is taken from the pose where it fits best.

The pictures are made when the robots are loaded: about 25 ms for any robot and 50 ms more for Flail. Each pose comes at the same moment as
before, and only the window shows the new pictures. Dents and scratches follow them. If the scripts or pictures in the file of the robot are others, or with
`OMF_PARTICLE_COST=1`, the original's pictures are shown. With that setting the opponent still comes to the front.

### Flail's chains and its other moves

- **More pictures** (`src/flail.c`). Between two poses there is another one for each tick, up to five: when it stands, walks and jumps, in all attacks and
  in its victory. In the two attacks in which it whirls around with its chains (down, then punch or kick), a pose is there for only one or two ticks, so the window shows
  another picture in the second half of each frame, too.
- **How they are made.** `src/flail_joints.h` says where the joints and the painted chains are in each of 141 pictures. The chains are cut out, and what they hid of the
  robot gets the colours beside it. The 348 pictures in between are made of Flail's parts (`src/between.c`), and the painted chains are laid down on them again,
  link by link, on the way from one shape to the other (`chain_lay`). A link that something hides in one pose is taken from the other. This happens on all cores of the processor when a
  Flail is loaded for the first time, and takes about a tenth of a second.
- **When it is held or falls** (`src/chains.c`), Flail is in one pose for a long time, and in the original its chains stand still in the air with it. Only then the window hangs others on it that move like
  real ones: they swing after the hooks, whirl on when it is thrown, come down after it, and stay on the ground as they fall. They bounce off the walls and have a shadow, and a reflection in
  the Ice Pit. They begin as they are painted, and while Flail gets up they are drawn back to that. `hangs_loose` in `src/flail.c` decides when: a light hit isn't enough.
- **How those move.** Each has 14 links and an arrowhead that weighs four times as much as one, in space, so one that points to the viewer looks shorter, and a link is in front of
  Flail or behind it. `GRAVITY`, `AIR`, `SLIDES` and so on are at the top of the file.

Each pose comes at the same moment as before. Only the window shows all this, as the game looks for what the chains hit in its own frame, so fights and recordings don't
change. While a Flail is there, the window puts every frame together from its parts, as in the throws above. The shadows that Flail leaves behind when it is thrown are without the moving chains. If
the file of the robot has other pictures, or with `OMF_PARTICLE_COST=1`, the original's are shown.

### Gargoyle's wind

What Gargoyle does in the air makes wind in the window (`src/gusts.c`): jumps, the wing charge, the flying talon, kicks and punches in a jump, the
dive, throws, and the flights of its scrap and destruction moves. The more sudden a move, the more of it. When Gargoyle is hit or thrown there is none.

- **The air** is a stream on a grid of two pixels (`flow_on`, `flow_even`). Gargoyle's body drags it along, a wing pushes it away from one pose to the
  next (`stir`), and when Gargoyle suddenly gets faster, slower or turns, air is thrown the other way (`thrust`). Where it meets the floor it spreads.
- **What is seen** is carried along by that stream and fades: wisps of mist that come off its body (`mist_leave`), ribbons from the ends of its wings,
  claws and feet, and streaks. They have the pixels of the game, and most of them are behind the robots. The bars at the top stay clear.

The numbers at the top of the file set how strong all of it is and how long it lasts. Only the window shows it, so fights and recordings don't change. It is
slower in slow motion and stands still in a pause. It takes about 1 ms for each frame, and that while the window is drawn, which fights don't get slower
from. The reflections in the Ice Pit don't show it. With `OMF_PARTICLE_COST=1` there is none.

### Shadows that robots leave behind

In some moves a robot leaves shadows of itself behind: Jaguar's leap, a robot that is thrown over Jaguar's head, and moves of Thorn, Electra,
Katana and Flail. The game leaves one in every third frame, with hard edges, and makes it brighter in four steps. The window shows others instead
(`src/trail.c`): the robot leaves its shape in every frame, and many thin ones on the way to the next, which move and turn with it. What all of
them cover is added up before it becomes a shade, so they melt into each other. They fade evenly in 14 frames (the game's take 12), at the
window's own rate, also in the slow motion after the last blow.

How long they last, how dark they get and how close they are is at the top of the file (`LASTS`, `DARKEST`, `DENSITY`, `SPACING`). Like the
game's they are only there with the best shadows in the VIDEO OPTIONS menu. The game's own ones stay in its frame, but aren't shown, so fights and
recordings don't change. While there are any, the frame is put together from its parts, as in the throw above, which takes the window about
1 ms more. With `OMF_PARTICLE_COST=1` the original's are shown.

### From a destruction to the victory pose

When a robot has destroyed the other one, the game shows it standing for a single frame, and then its victory pose begins. In that frame the
window shows a picture halfway between the last pose of the destruction and the first one of the victory instead (`src/victory.c`), so everything
takes as long as before. It is made when the robot is loaded, much like those of Katana's moves (`src/between.c`): `src/victory_joints.h` says
where the joints of each robot are in both poses, which parts it has between them, and from which of the two poses each part is taken. Where
another part covers it there, it is taken from the other one. Only the window shows the picture (`draw_list_pose`).

The last pose isn't always the last one of the destruction's script: Pyros hovers and lands long before its end, and Flail goes on with
another move once its victim has hit the wall. Its picture comes from `src/flail.c`. Shadow has no such picture, as it holds its last pose until the round is over. If the file of the
robot has other pictures, or with `OMF_PARTICLE_COST=1`, the robot stands for that frame, as in the original.

### Smooth spotlights in the main menu

The light on the robot and the building, and the one on the robot's leg, have nine pictures each, shown for a fifth to a third of a second. The
game still draws them like that, but the window shows where each light is at this moment (`src/spotlight.c`), also behind the scoreboard. For each pixel
it is worked out when the edge of the light gets there, so that the edge moves instead of the whole strip fading in. Everything
is linear: the light moves at one constant speed, and each pixel changes in equal steps for as long as the light takes from one picture to the
next. Where it turns around it waits half of the time, at random, for as long as the original shows a picture on average (0.24 s). `WAITS_OFTEN` sets how
often. So it doesn't follow the script's time, but on average the whole way takes as long as in the original. With
`OMF_PARTICLE_COST=1` only the nine pictures are shown.

### Shining robots in the Stadium

In the original the Stadium's lamps light the robots: their colours are brightest on the ground in the middle and darker towards the walls and in
the air (`tint_by_place`, `src/arena.c`). In the window their metal shines in that light, too (`src/shine.c`), and the better the game lights a
robot (`robot_light`), the more. The robots are pictures of models with flat faces and hard edges, so the light must not make them look round.
Neighbouring pixels of about the same shade are taken for one face (`faces_find`), which catches the light as a whole. Which way it is turned is
guessed from where it lies on its part of the robot, and from how bright the game has it. The light only moves a pixel along the shades that the
robot has in this colour, by fractions of one: up in faces turned to one of the two rows of lamps, more towards the end near it, and a little down in
the others. What is bright already changes little, so it blends with what is drawn. The lamps' own colour is only a touch on the brightest places. Parts that are round in the game's
pictures stay so, as they consist of many narrow faces. `SHEEN`, `WIDE`, `SHADE`, `GLINT` and `HIGHLIGHT` set how it looks, and `FULLY_LIT` how
soon a robot gets all of it.

It is drawn over the game's frame, also in slow motion, so fights and recordings don't change. As the original's light, it is only there with
the animations and the palette animations on in the VIDEO OPTIONS menu, and with `OMF_PARTICLE_COST=1` there is none.

### Lamps, clouds and steel walls in the Stadium

Around the robots the Stadium moves, too (`src/stadium.c`). When a robot is slammed against a wall, the two racks of lamps bend (`src/lamps.c`): the end at
the wall holds, and the other one swings and trembles for about a second, by two pixels at most after the hardest slam. The rack on the side of the slam moves more
than the other one. Each slam also loosens the lamps a little more, by how hard it was. So they hardly ever flicker at the first one, but more and more
often the more slams there have been in the fight. Each rack has three groups of lamps that flicker each on their own, for about a second at most, and meanwhile
it gets darker on their side, also on the robots. What counts as a slam is in `wall_bounce` (`src/tick.c`) and `bounce_off_wall` (`src/animate.c`):
a robot that is thrown or knocked against the wall, not one that jumps there.

Far more rarely a slam shakes a bulb out of the rack above it, or two (`src/bulbs.c`). That is unlikely at the first slam, about 1 in 30, and gets likelier with each one,
up to 1 in 4 (`FALL_CHANCE` in `src/lamps.c`). Each lamp in the picture is one bulb: it falls down behind the robots, goes out slowly, breaks on the floor, and its place
in the rack stays dark until the fight is over. It makes no sound and hurts nobody.

The streaks of clouds above the roof drift, and fainter ones pass between them; the net of the roof stays where it is.

The walls are of brushed stainless steel (`src/steel.c`), rough and battered. They reflect the robots, what they throw, the blue floor and the lamps, whose streaks go
out when those flicker. The scratches of the brush run across the plates, so everything in them is spread up and down, and scattered from pixel to pixel. All
that is on the plates in the arena's picture stays, and there are the fine lines of the brush between it. `grooves_cut` finds the seams in the picture and makes
them a little darker, but not more, as the walls must not draw the eye from the robots. Each plate is turned a little differently and has its own
brightness, so that reflections break off there. The burnt places in the picture are dents (`dents`): the light comes from above, so their lower wall is
bright and the upper one dark, and they bend what is seen in them. Shadows fall on the steel as well.

The wall at the back is a true mirror: a robot in it is smaller, and mostly hidden behind the robot itself in the middle of the arena, but not near the
sides. The walls at the sides are treated as if they were turned to the window, or no robot would be seen in them. How the frame is taken apart for that, and
where reflections are drawn, is the same as in the Ice Pit (`src/mirrors.c`).

Each robot has four shadows there instead of the original's one (`src/shadows.c`). The Stadium is taken to have a rack of lamps in each of its corners: the two in the
picture, and two more behind us. The shadows of those at the back fall towards us, the others to the back, and up the walls when a robot jumps or stands near a
side. They begin at the feet: these are drawn in perspective, the nearer one lower, so it is found out for each frame where a robot touches the ground, and each foot
has its own row (`ground_find`), while the body stays at one depth (`ground_below`), or the shadows would jump with every step. Every pixel of the robot is then a
point in the room, and the light of each rack is followed through it to a plan of the arena: the floor from above, with the walls folded down around it (`light_ends`).
There the shadows are blurred evenly to all sides, hardly at the feet and more the higher up what casts them is (`SOFT`, `SOFTER`), as a rack is a row of many lamps.
The window shows the plan in perspective (`views_find`). Drawn right onto the screen, where the floor is only 20 rows high, they would be streaks. They get
fainter the higher up what casts them is, and while their lamps flicker. For them the racks are higher
and farther away than they look (`LAMP_X`, `LAMP_Z` and `LAMP_HIGH`), or the shadows would be long and thin. The game's frame keeps its own shadow; the
window takes it out. The shots that `src/shot.c` draws and scrap keep the original's, and with the shadows switched off in the menu there are none of these either.

The window is drawn 70 times per second by the same thread as the game, so all of this has to be done in a few milliseconds, or fights get slower. So what doesn't change is
kept: the finished walls, of which only the parts with a robot in them are worked out anew (`steel_reflect`), the shadows while no robot moves (`has_changed`), and the
sky and the lamps for some frames (`layer_make`).

All of it is drawn over the game's frame, at its pace, and only where that shows the arena's own picture. So fights and recordings don't change, and the photo for the
news doesn't show it. The numbers at the top of `src/lamps.c`, `src/bulbs.c`, `src/stadium.c`, `src/steel.c` and `src/shadows.c` set how it looks. With `OMF_PARTICLE_COST=1` the
Stadium is the original's.

### Clouds in the Danger Room

The clouds in the night sky between the two pipes drift (`src/night.c`). They are taken out of the arena's picture and put back where they have drifted to. The
long bright one goes along its own line, so that it stays as slanted as it is; the flat ones are slower the closer they are to the horizon. They swell and thin
out on the way, faint new ones pass between them, and beyond the pipes they are mirrored, so that they never end. The pipes have the colours of the sky, so the table
`edges` says where it is. If the arena's picture is another one, nothing moves.

As in the Stadium it is drawn over the game's frame, at its pace, and only where that shows the arena's own picture, so fights and recordings don't change. The
numbers at the top of the file set how it looks. With `OMF_PARTICLE_COST=1` the sky is the original's.

### Endings

The main menu has ENDINGS in the place of ORDERING INFO (`src/endings.c`), for the endings that the player has reached. Its menus are in the same box as CONFIGURATION
and GAMEPLAY (`menu_list`, `src/buttons.c`):

- **ONE PLAYER GAME** opens the screen for choosing a pilot, with the names on the portraits (`src/faces.c`, `pilots_endings_draw` in `src/pilots.c`). Pilots whose
  ending hasn't been reached have an empty frame.
- **TOURNAMENT** has the tournaments that have been won, and then the robots they have been won with, as each has a text of its own. Page Up, Page Down, Home, End and
  the wheel go through a list that is too long for the box.

Enter or a click shows an ending, and then the player is back where it was chosen. Escape or the right button end it early (`ending_quits`); after a win they
still go on to the next text only. In the menus Escape, the right button or DONE lead back.

They are noted in `ENDINGS.DAT` when they are won, before they are shown. For a tournament that includes the robot's colours, those of the last win with that robot. If
there is no such file, the saved pilots tell what has been won before: the present tournament if they are its champion, and those whose best rival they have beaten
(`paint_tournaments_won`). With which robot isn't known, so it is the one they have now. One-player games won before this was added aren't known: nothing in the
original's files tells them from lost ones.

Without `FIGHTR10.AF`, as in the shareware version, the menu still has ORDERING INFO, as other texts tell the player to look there.

### Smooth ending of the one-player game

The pilot in the lift has 21 pictures, shown for 12 ticks each, and the ship that flies to the moon 72, for 10 to 20 ticks. The moon goes by
whole pixels. The game still draws them like that, but the window shows what is between them (`src/finale.c`), with all the colours that a screen
has today. The still picture before them is as it was, and so are all texts.

- **The lift.** What moves goes along its way, at fractions of a pixel: the lamps of the shaft and their light on the wall, and the reflections in the
  visor and on the helmet. The table `movers` has where each is in every picture. The shoulders and the helmet stay in front of them (`lamp_seen`). The lamp
  behind the helmet is never seen whole, so it looks like the left one. Everything else fades from one picture to the next.
- **The light on the face** is a round spot with soft edges that goes down at one constant speed (`face_light`), and each point gets brighter and darker in
  equal steps. The three pictures that have it fit such a spot, with its lower edge at the lips in the first and its upper edge there in the last. `face_prepare`
  finds what each pilot looks like in full light.
- **The ship.** Where it is, how long, how slanted and how high is worked out from the light of its pixels in each picture (`ship_measure`), also when
  it is only two pixels large. In between, both pictures are laid on top of each other where the ship is by then, and one fades into the other. The first three are cut
  off by the edge of the screen, so their numbers are in `cut_off`, fitted to the fourth one. The ship also flies in from the edge now, instead of appearing with its nose
  already 45 pixels inside.
- **The moon** goes along a smooth curve through the places in its script.

Everything takes as long as before. In the original the ship is gone for a moment and then stands still for a tenth of a second whenever one of its four
animations follows another; here it flies on, and that time is spread over all of its pictures. If the files have other pictures, or with `OMF_PARTICLE_COST=1`, the
original's are shown.

### The storm at the end of the Katushai tournament

In the original the clouds stand still, and lightning is gone at once. The game still draws it like that, but in the window (`src/storm.c`):

- **The clouds drift.** They are in one picture with the handrail, its ropes and the tower, so `areas` and `lines` say where those are. The sky behind
  them is filled in from what is around. `FAST`, `SLOW` and `RISES` set how the clouds move. With another picture, nothing of this is done.
- **Lightning fades out** after it has blinked, and so does the light it throws on the sky and the robot (`BOLT_FADES`, `LIGHT_FADES`).

Thunder gets quieter and lower from soon after its start. In the original it stays loud for most of its 2.2 seconds (`die_away`, `runtime/masi.c`).
`OMF_PARTICLE_COST=1` brings all of the original's way back.

### The flag at the end of the WAR Invitational

In the original the flag and its pole have 20 pictures, shown for 7 ticks each, and every round of 1.4 seconds is just like the one before. For the first 7 seconds they
also slide in from the right, by whole pixels, and stop at once. The sky behind them never changes. The game still draws it like that, but in the window (`src/banner.c`):

- **The flag waves without steps.** `src/banner_points.h` says how its shape changes over the 20 pictures: a Bezier surface whose points go round and round. It was fitted to the
  flags of all robots at once. In the original the pole goes to and fro at one speed and turns at once; here it swings.
- **No wave is like the last one.** How far and how fast it waves changes slowly, and small ripples run to the loose end (`FARTHER`, `FASTER`, `RIPPLE`).
- **It keeps the game's pixels**, in their size and colours. With the shape it is known which place on the cloth each pixel shows. So the cloth is put together once, flat, from
  the pixels of all 20 pictures (`flat_make`), and the shape of the moment is drawn with that at the game's resolution (`scene`). The same goes for the pole. The ropes are drawn as lines.
- **It slides in smoothly**, all pixels together by fractions of one, and slows down before it stops, at the same moment as before (`slide_at`).
- **The clouds drift** with the wind, in three layers, the upper ones faster (`layers`). They keep their pixels, too, and swell and thin out a little (`SWELL`). When the picture ends, the same clouds follow,
  turned by 180 degrees, so it takes more than a minute until the first ones are back.

If the files have other pictures, or with `OMF_PARTICLE_COST=1`, the original's are shown.

### Smooth robots at the end of the World Championship

Each robot has 5 to 11 pictures there, most of them shown for 20 to 30 ticks. The game still draws them like that, but the window shows
the robot on its way from one pose to the next (`src/champion.c`). `src/champion_joints.h` says where the joints of each robot are in each of its pictures, and which parts lie between them.
From that follows which part each pixel belongs to: one that is close, and that has something like it in the picture before or after.
The joints go along smooth curves through their places, and each part is laid along them from both pictures, while one fades into the other.
What one of them doesn't show, as something is in front of it, is taken from the other.

Every pose comes at the same moment as before. The robot leaves a pose that it stays in, such as the first one, only as long before the next one as that is shown (`leaves`).
Where a hand turns or comes out from behind the body, as in Shadow's first moves, its two pictures have little in common, and it looks a bit ragged for a moment.
The robot is only drawn like that in the window, over the background, and texts and menus cover it. If the file has other pictures, or with `OMF_PARTICLE_COST=1`, the original's are shown.

### The pictures in the news

The news after a fight show two pictures: a part of the last frame, which moves behind the speaker (`show_last_hit`, `src/newsroom.c`), and then a photo
that the game takes when a round is decided (`fight_photo_take`, `src/arena.c`), shrunk to 140 x 100 pixels by leaving out rows and columns. The game
makes both from its own frame, which has nothing of what only the window draws. So the window puts pictures of its own over them (`src/newsphoto.c`), of
the same parts and in the same places, but with its own number of points and everything it has shown: sparks, shots, fire, electricity, rain, wind,
reflections, marks and halos.

- **Taking one** (`picture_take`): `glide_picture` puts the frame that is on the screen together once more, when everything in it has got to its place. For the
  photo that is just before the next frame. It takes 10 to 20 ms, and none of the fight's time. The photo has no texts such as the number of hits, as in the
  original. New effects that are drawn in `scene_put` (`src/glide.c`) are in the pictures without doing anything for it.
- **Colours**: as in the original only the robots keep theirs, and all else is grey, effects too. To find out how much of a point is a robot, the frame is
  drawn two more times, with all colours of robots in white and in black: they differ by just that. The bodies of Fire and Ice, and what comes off them,
  aren't drawn in these colours, so they ask `news_photo_finds_robots`.
- **Showing it** (`news_photo_draw`): the game still shows its own pictures, and the window draws only where the screen has them. So the question after a lost
  fight stays in front.

If the frame can't be put together from its parts, the photo is made from the game's frame, with all its pixels. With `OMF_PARTICLE_COST=1` only the game's
pictures are shown.

### The Ice Pit

A sixth arena, a clone of the Fire Pit (`src/icepit.c`): when a sphere is hit, Shadow's ice instead of a fireball comes out of the floor under the
opponent and freezes it. Fire and Ice can be called there, too. Two players find it between the Desert and the Stadium; one-player games and
tournament fights without an arena of their own choose it like any other.

It has no file. `ARENA3.BK` already has a blue palette and torches with only mist over them, which the original shows while Ice fights in the Fire
Pit. The ice is read from Shadow's file (`FIGHTR1.AF`) when the arena is loaded: the crystals of move 60, and the damage and the victim's script of
move 54. So a frozen robot is in `STATE_HURT`, as after any other hit, and can be hit as usual, which ends the freeze; without a hit it lasts
72 ticks. Like the fireball it comes at once, under the place where the opponent is, and
misses one that is too high or can't be hit just then. There is no explosion, no
flash, and the ice doesn't glow.

The spheres are pearls of ice in the window (`src/pearl.c`): what is behind them shows through, and they reflect the frame around them. In the
game's frame they are still the dark ones of the Fire Pit, as a robot touches a sphere where the frame has colours 152 to 159; so don't change
those. `MILK`, `STREAKS`, `SHINE` and `MIRROR_EDGE` set how they look.

Its walls reflect the robots, what they throw, the spheres, the ice and the floor (`src/mirrors.c`). Like the rain, reflections are only drawn
into the window, over places where the frame shows a bare wall, as the game looks for the robots' colours in the frame to find out what hits
them. Each column of a wall shows what a line of sight that bounces off it meets, in the room that `rooms` in `src/particles.c` describes. The
walls are turned more towards the window than in the picture (`turned`), or only a robot near the opposite wall would be seen. Sparks and scrap
have no reflection. `STRENGTH` and `FLOOR_STRENGTH` set how clear it all is.
They have the pixels of the frame, each a mix of all that it covers, so they are no sharper than the robots. The texture of the walls is taken for a
relief that bends them (`relief_find`): `BENDS` and `SHIFTS` set how much.

`g_arena` is 5 there. Whatever depends on the arena should ask `arena_base()` (`src/icepit.h`), which says Fire Pit, unless it is about the looks
or the name. Both sides of a network game need a build that has it. With `OMF_KEEP_MISTAKES=1` it doesn't exist, as in the original.

### Fire and Ice

In the original the hidden opponents are a Katana in orange and a Shadow in half-transparent grey. In the window they are made of fire and ice
(`src/elements.c`), and so are the shadows that Ice sends out.

- **Ice** (`src/iceman.c`) has the material of the spheres in the Ice Pit, which `ice_mixture` in `src/pearl.c` gives to both: what changes there changes
  Ice, too. Its shades are taken for a relief that bends what is seen through it, as the walls of the Ice Pit do. Where the robot is dark the ice is clear,
  where it is bright it is milky.
- **Fire** (`src/fireman.c`) is embers under a crust, with cracks that glow. The heat wanders upwards through it.
- **What comes off them** (`src/vapor.c`): flames that lag behind Fire as it moves, with thin smoke, air that shimmers, embers, and light on the floor; cold mist
  that sinks from Ice and creeps along the floor, and frost that sparkles. When one of them is hit, embers or splinters burst out of it.

Flames and mist are a density on a grid of half pixels, which a stream carries along (`stream`, `flow`). Noise eats into its thin parts, which gives the
flames their tongues. The numbers at the top of each file set how it all looks.

It is only seen, like the rain: it is drawn over the game's frame, as the game looks for the robots' colours there. It goes on with the time of the fight,
so it is slower in slow motion and stands still in a pause, and it has random numbers of its own. The reflections in the Ice Pit show the game's own picture. With
`OMF_PARTICLE_COST=1` both opponents look as in the original.

A picture of the window has 14 ms, and Ice can have several shadows, so its colours are sums of what is behind, what is reflected and the light. How much
of each a point gets depends only on the robot's picture: that is worked out once for each pose, on several cores (`shape_find`), and kept (`SHAPES`). Don't let
anything in `step_find` depend on colours or on the place in the arena. A figure whose pose is known takes 0.4 ms, a new pose about 1 ms.

### Rain in the Power Plant

It rains in one of three fights in the Power Plant, for the whole fight (`src/rain.c`). The drops are drawn over
the frame, like sparks and scrap (see "What is seen" above), at the pace of the fight: slower in slow motion, and not at all in a pause.

Each drop has its own place on the floor. Those behind the robots pass behind them, those in front pass in front, and those as far away as
the robots hit them and splash, so the floor below a robot stays dry. Where the robots are is seen from the frame: only they use the
first 96 colours of the palette. On the floor a drop leaves a glint and sometimes spray; those outside the fence are behind it (`fence_find`). Bars, names, texts, menus and signs such as ROUND 1 stay in
front of the rain; the game draws the signs before the robots, so they are noted apart (`rain_sign_begin`).

The robots are giants, and the rain is to their scale: the mechanic in the hangar is an eighth as tall as one, so in a fight his hand would be
one pixel wide, and a drop is a quarter of one (a step of `PARTICLE_SCALE`). It falls slowly for its size, as large things seem to. What is seen
is mostly the mass of them, in layers of depth: `DROPS` from far behind the fence to in front of the robots, smaller and fainter with the
distance, gusts (`hardness`), and curtains of rain and haze behind the robots (`veil_draw`, `BACK_VEIL`), which put the towers far away. Spray
hangs around the robots where drops hit them, and water runs off their elbows and fingers (`robots_drip`).

Each drop has a path of its own, nearly straight (`drop_start`): light ones fall slower and are blown further, and no two beside each other fall
quite alike. The wind turns from side to side all the time (`wind_now`), but a drop keeps the course it started with, so they never bend together.

It is only seen: the fight, recordings and network games don't depend on it. The two players of a
network game can have different weather. `ONE_IN` and `DROPS` in `src/rain.c` set how often and how hard it rains, and `OMF_RAIN` switches it.

### Clouds in the Power Plant

The clouds behind the fence drift with parallax (`src/plant.c`), to the left or to the right, as chance has it for each fight. The farther up a cloud is in the picture, the
nearer it is and the faster it passes; at the horizon they stand still. The highest ones are those of the arena's own picture, which is mirrored beyond its edges, so they never end.
They move in three bands (`bands`), each at one speed, so that they keep their shape, and swell and thin out on the way. Below them are two layers of clouds that the picture
doesn't have (`layers`): the lower a layer, the larger and faster its clouds, and they pass in front of those farther away and hide them. The moon lights their upper edges, as it does
in the picture.

What stands in front of the sky is painted on the same picture, and stays. The towers and the rail are told by their greys, but the fence has the blues of the sky. It is
a box with posts at equal distances and seven chains between each two of them, so two cameras (`posts_camera`, `chains_camera`), fitted to the picture, say
where each post and chain is seen. The hills are below a line (`ridge`). Behind all of that the sky is filled in from what is around it (`sky_fill`), once, in about 12 ms.
The chains on the right are black, as is most of the sky behind them in the picture: they are there along their whole length, or clouds would pass in front of them.

It is drawn like the sky of the Stadium: over the frame, at the pace of the fight, not at all in a pause, and only where the frame shows the arena's own picture. The colours
come from the palette, so lightning lights up the clouds, too. Rain falls in front of them. Fights and recordings don't change. `SPEED`, `SWELL` and
the table `layers` at the top of the file set how it looks. If the file of the arena has another picture (`KNOWN`), or with `OMF_PARTICLE_COST=1`, nothing moves.

### The shadow of the fence in the Power Plant

In the original the robots there have a shadow, but the fence has none. Now it gets one (`plant_shadow_draw`, `src/plant.c`), from the same light. The game draws a robot's
shadow as its picture lying on the ground, a quarter as high (`sprite_draw_shadow`), so the light comes from above and behind us, and shadows fall straight back. On this floor that is
along the tiles, towards the point where their lines meet. So don't draw it straight up in the picture, as the game may do with robots: at the sides it would cut across the tiles.
It is worked out on the floor instead (`light_left`), in the box that `posts_camera` sees. `FALLS_BACK` is how far back the shadow of the rail falls, which follows from the quarter. The sides
of the fence run straight back, too, so their shadow lies along their feet; the one of the back lies behind it. The higher what casts it, the softer it is. Half of the light is
left in it, as in those of the robots.

It never moves, so it is painted on the arena's picture once, when a fight is prepared, with darker ones of the floor's own greys. So the robots and their shadows, slow motion, menus
and the photo for the news need nothing more. The game only looks for the robots' colours in its frame, so fights and recordings don't change. The rain finds the fence by its
colours, and gets those without the shadow (`plant_unshadowed`). The arena also has an animation with copies of both
front corners of its picture, shown in turns, for the front posts to be in front of the robots. These get the shadow, too (`corners_paint`), or it would flicker there. `SHADOW_LEFT` sets how dark it is. With the shadows switched off in the VIDEO OPTIONS menu when the fight begins, with another
picture (`KNOWN_FLOOR`), or with `OMF_PARTICLE_COST=1`, there is none.

### Marks in the sand of the Desert

What touches the sand of the Desert leaves a mark in it (`src/sand.c`): feet leave prints and trails, robots that fall or are thrown a dent, scrap
small pits, the shots of the jets two rows of holes, and a robot that explodes a crater. The wind undoes them
(`blow`): it carries sand from the piles into the holes, so marks get softer and level out. A breeze takes most of a minute for that, a strong gust or a sandstorm a few seconds. What a robot
stands on stays as it is. Between two rounds, when it gets later, they get half as deep at once.

The ground in front of the dunes has a height at each place, in the room that `rooms` in `src/particles.c` describes. What presses on the sand pushes
it away, and it piles up around the mark; where it is too steep (`STEEPEST`) it slides back. A robot presses with what its sprite has in the lowest
rows, so a robot on its back leaves another mark than one that walks, and one that glides leaves a groove.

The sun is low at the back, so the far side of a hole is dark and the near side bright (`color_at`). The sand has colours 97 to 127 of the palette, from dark
to bright at every time of day, and a mark only chooses other ones of these, in the background of the game's own frame. So shadows, slow motion, menus
and the photo for the news need nothing more. The game looks for the robots' colours in that frame to find out what hits them, and no table for
shadows or mixing makes one of those from a colour of the sand. Marks don't use the four darkest colours, as the game's shadows turn them black.

Fights and recordings don't change, and marks take no time in them. `WEIGHT` and `HARDER` in `sand_robot` set how deep robots get, the numbers in
`sand_hit`, `sand_object` and `sand_explosion` the size of the holes, and `BY_DEPTH`, `BY_SIDE` and `IN_HOLES` how clearly they are seen. With
`OMF_PARTICLE_COST=1` there are none.

### Wind and sandstorms in the Desert

The background of the Desert moves (`src/wind.c`). There is always a breeze, and gusts come at random (`gust_plan`): each one runs through the picture from
the side the wind comes from, and between two of them the wind can turn around. Sand creeps over the ground in sheets, blows off the crests of the dunes and hops
along as single grains, a few of them in front of the robots.

In almost half of the fights there (`STORM_IN`) a sandstorm comes up behind the dunes, 8 to 35 seconds after the start: a wall of dust that moves in from the side of the wind,
covers the sun, stays for a while and sinks down again. The dust before it hides the dunes far away, but nothing where the robots are. In a long fight there can be another one.

The clouds drift as well (`src/clouds.c`), always the same way during a fight. The bank of clouds above moves as a whole, the thin streaks before the evening light more slowly, and
the light stays with the sun. They are the clouds of the arena's own picture, taken out of it by their shades, and beyond its edges they are mirrored, so they never end. Faint wisps, which the
picture doesn't have, pass faster. The speeds are at the top of the file. A force field lights up the sky and the sand as they are at that moment (`field_lit`).

It is drawn like the rain: over the frame, at the pace of the fight, and not at all in a pause. The sheets, the dust and the storm are worked out for each pixel of the arena's
picture (`field_make`), and only seen where the frame shows that picture or a shadow on it, so robots, jets, shots, bars and texts are in front of them. In slow motion they are drawn
right after the background (`wind_scene_draw`), and shadows and force fields, which are see-through, get them later (`wind_over_part`). The colours are those of the sand, from the palette, so it all gets dark in the evening.

It is only seen: the fight, recordings and network games don't depend on it. The numbers at the top of `src/wind.c` set how it looks
and how often it comes. `OMF_SANDSTORM=1` brings a storm in every fight there, after two seconds; 0 = never. With `OMF_PARTICLE_COST=1` there is no wind.

### Wind and scrap in the Desert

The wind of the Desert takes along what flies off the robots (`wind_carries`, `src/particles.c`): the stronger it is, the sooner sparks and scrap get to its speed and direction. Sparks are
lighter, and higher up there is more wind. A breeze is hardly felt; a strong gust turns pieces around that fly against it.

There scrap doesn't fade out after it has come to rest (`struct lying`). Each piece needs a wind of its own strength to be moved. Then it slides, or tumbles in small hops that leave
pits in the sand, until the wind gets weaker or a force field holds it. While it lies still, sand rises around it, and it disappears below that: after about a minute in a breeze, and 20 seconds
in a strong wind that can't move it (`COVERED_IN`). The more of it is covered, the more wind it needs. Between two rounds half of it gets covered at once. When more than 160 pieces lie there (`MOST`), the oldest fade out
as scrap always did. Sparks go out as before, and so does scrap in the other arenas, which have neither wind nor sand.

All of this is in the window only: how high the game's own scrap flies and when it lands is as it was, and so are fights and recordings.

### Mouse

The original has no mouse support (`src/mouse.c`, and the window's part in `runtime/host.c`).

- **Menus:** moving the mouse to an entry selects it, a click chooses it and the right button is Escape, except in the main menu, where it does
  nothing. The wheel changes a setting, up is more. While a text, the news, help or scores are shown, a click goes on, and the wheel turns pages.
- **Choosing pilots and robots:** the mouse moves the first player's cursor until that one has chosen, and then the second player's. The right
  button takes back what the first player has chosen. On the next screen the wheel or a click in the left or right half of the
  arena's box changes the arena, and a click elsewhere starts the fight.
- **Mech lab:** the hand goes to the entry that the mouse is on. The wheel scrolls through photos, tournaments, pilots and rows of colours, and a click on
  one of the simulator's pilots selects it. The wheel or a click on the gauge changes how many levels to buy. A click also puts the
  cursor into the name of a new pilot, and one outside accepts the name.
- **Turning the robot:** drag it. When it is let go it keeps its speed, which returns to the usual speed and direction in some seconds
  (`robot_turn`, `src/labdraw.c`).

Fights don't use the mouse, nor do network games, as only keys are sent to the other machine. The cursor is hidden where it has no
use, after a key press, and after five seconds without moving.

A new menu that knows where its entries are should call `mouse_take` before `menu_input_read`, which otherwise returns a click as a key.

### Backspace

Backspace goes back to the previous menu or screen, as Escape does (`backspace_goes_back`, `src/input.c`), also in the mech lab. It doesn't:

- in the main menu, where Escape selects QUIT: there it does nothing, even when it is still held from the menu before;
- in fights, where Escape opens the menu; Backspace only closes that one;
- while a name or a message is typed, where it deletes a letter;
- if the player who controls the menu has chosen it as a key of the custom keyboard.

A network game sends it to the other machine as Escape.

### Names in the scoreboard

The name typed last is already there for the next entry (`name_type`, `src/scores.c`), also after a restart: it is kept in 16 bytes of
`SETUP.CFG` (`LAST_NAME`) that nothing in the original uses. The line works like a text field on a web page (`text_input_as`,
`src/typing.c`). The name is highlighted at first: Enter takes it as it is, a letter replaces it, Backspace and Delete remove it, and the left
and right arrows or a click keep it to be changed. Letters are inserted, unless Insert is pressed. As before, Escape leaves the
entry out of the list, and so does a blank name; neither changes the name that is remembered.

### Discord

While the game runs, the player's Discord profile shows what they are doing (Rich Presence), in English:

    #5 in North American Open as Jaguar
    vs. [Unranked] Killian+Electra in the Fire Pit

The first line is the player's rank, tournament and robot, or the kind of game (and which opponent of a one-player game it is); the second one
whom they fight and where, or "Preparing for next match" in the mech lab. `[Unranked]` is for hidden opponents of a tournament. The picture is of the arena or the
main menu, elsewhere the logo; pointing at it shows the pilot, the rank, and the wins and losses.
The time is that of the fight, elsewhere since the start of the game.

It needs an application of Discord's, which gives the name after "Playing" and holds the pictures:

1. Create one at <https://discord.com/developers/applications>. Its name is what Discord shows, so call it "One Must Fall: 2097".
2. Copy its Application ID into `APPLICATION_ID` in `runtime/discord.c` and build again, or set `OMF_DISCORD_ID`. Without one nothing is sent.
3. For the pictures, which are optional, upload those in `work/discord/` under Rich Presence, Art Assets, with the names of their files: `logo`,
   `screen_main_menu`, `arena_stadium`, `arena_danger_room`, `arena_power_plant`, `arena_fire_pit`, `arena_desert` and `arena_ice_pit`. They are made from
   the game's own graphics, so they aren't in git.

`src/presence.c` writes the texts. Each part of the game says that it has started with `presence_scene`; a new screen should do so too. Nothing
there may change the game's memory, call its functions or count instructions. `runtime/discord.c` sends them from a thread of its own, at most
every 4 seconds, so the game never waits for Discord, which can be started before or after it.

The names of the player's own pilots are shown, but in network games neither player's name, only the pilots they have chosen. `OMF_DISCORD=0`
switches all of it off. Runs without a window, and so all tests, send nothing.

## Environment variables

| Variable | Effect |
| --- | --- |
| `OMF_DIR` | Game folder (same as `--dir`) |
| `OMF_HEADLESS=1` | No window |
| `OMF_NET=PLAYER,HOST[:PORT][,NAME[,LAG]]` | Network game with the copy on HOST, see "Network play" |
| `OMF_NET_LOSS=N`, `OMF_NET_DELAY=MS`, `OMF_LOG_NET=1` | For tests: lose N% of the packets that arrive, keep them back, log them |
| `OMF_DISCORD=0` | Show nothing on Discord; 1 does so even without a window, for tests |
| `OMF_DISCORD_ID=ID`, `OMF_LOG_DISCORD=1` | Use another Discord application; log what is sent |
| `OMF_DUMP_DIR`, `OMF_DUMP_EVERY` | Write every Nth frame (70 Hz) as PPM |
| `OMF_DUMP_WINDOW=1` | Write what the window shows instead of the game's picture, with the glow (not with `OMF_HEADLESS`, but with `SDL_VIDEO_DRIVER=offscreen`) |
| `OMF_KEYS="ms:KEY[:hold],..."` | Scripted key presses (`ENTER`, `ESC`, `UP`, …, or a hex set-1 scancode), held `hold` ms (default 80); they may overlap, as in Alt+R |
| `OMF_MOUSE="ms:x:y[:button[:hold]],..."` | Scripted mouse: move it to x, y (of 320 x 200) and press `L`, held `hold` ms (default 80), `R`, or `U` and `D` for the wheel. Moves while `L` is held drag |
| `OMF_TYPEMATIC=delay,period` | Emulated keyboard auto-repeat in ms (default `500,16`; host key-repeat is ignored) |
| `OMF_RUN_MS` | Exit after N milliseconds |
| `OMF_LOG_DOS=1` | Log DOS/DPMI calls |
| `OMF_NO_SOUND=1` | No audio (headless runs are silent unless `SDL_AUDIO_DRIVER` is set, e.g. `disk`) |
| `OMF_LOG_MASI=1` | Log sound driver calls |
| `OMF_COVERAGE=file` | (tracing build) write the guest functions called and how often |
| `OMF_RANDOM_KEYS="seed:KEY KEY ..."` | Keep pressing random keys from the list once `OMF_KEYS` is done |
| `OMF_EASY_WINS=1` | Player 1 keeps full health and player 2 has almost none after player 1's first move, to reach the endings |
| `OMF_GUARD=1` | Log writes past the end of the game's memory blocks (checked every frame) |
| `OMF_KEEP_MISTAKES=1` | (tracing build) leave the original's mistakes in, to compare whole runs with `OMF_ORIGINAL=1`; 0 tests the fixes in a self-test |
| `OMF_ORIGINAL=1` | (tracing build) use the original code of every rewritten function, to compare whole runs |
| `OMF_STATS=1` | Print the sounds, songs and memory in use at exit |
| `OMF_NO_IDLE=1` | Don't sleep while waiting for the next frame |
| `OMF_RAIN=1` | It always rains in the Power Plant; 0 = never |
| `OMF_SANDSTORM=1` | A sandstorm comes in every fight in the Desert, after two seconds; 0 = never |
| `OMF_PARTICLE_COST=1` | Particles slow fights down and are drawn by the game, as in the original; nothing else is made smooth either |
| `OMF_LOADING_COST=1` | Loading takes as long as in the original |
| `OMF_CYCLES` | Guest CPU speed in DOSBox cycles per ms (default 14500; 0 = unlimited). Fight speed depends on it |

## Debugging the translation

Build with `make EXTRA_CFLAGS=-DOMF_TRACE`, then:

- `OMF_TRACE_FN=0x39524,...` logs calls to those guest functions.
- `OMF_TRACE_RET=1` logs returns that don't go back to their call site.
- `OMF_SNAP=addr[:n] OMF_SNAP_DIR=dir [OMF_SNAP_EXIT=T]` snapshots the machine before/after the nth call of a
  function; `../.venv/bin/python ../tools/recomp/difftest.py dir/snap_XXXXXX_before.bin`
  replays it in the Unicorn reference CPU and diffs registers and memory.
  With `OMF_SNAP_EXIT` the game ends once that is done, or T seconds after the call began.
