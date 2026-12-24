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

The game writes `SETUP.CFG` and `SCORES.DAT` into its folder, as the original does. If the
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
  (and Jaguar has some more, see "Smoother scrap and destruction moves of Jaguar").
  The window is one frame behind meanwhile, the shaking too: it takes the game's scroll when the frame comes, and gets there at the same
  time as the robots (`shake_frame_shown`). The columns that the game blackens at the edge while it shakes, and what is left of the frame
  before while the new one is still being copied, are left out (`is_other`). The photo for the news, which is taken then, takes no time.

Nothing in a fight may ever read any of this: recordings and network games must not depend on it.

The gates that close at the end of the North American tournament (`src/gates.c`) are shown in a similar way: the game moves them by a
pixel seven times per second and darkens what is behind them three times, while the window works out from the script where both are at
this moment. They take as long as before. The endings of the other tournaments are drawn as they were.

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
| Power Plant | 322, the fence | 0.40 | 0.84 |
| Fire Pit | 172 to 261: a hexagon, with the pillars in its corners at the back | 0.44 at the farthest | 0.84 |
| Desert | open; at the sides are the force fields, up to 125 | | 0.86 |

Sprites have their own size, x1, at the nearest place to the screen, which is where something that lies on the ground can still just be
seen at the lower edge (`LOWEST`). They bounce back from there. The normal size is the one next to the robots, and follows from that. A new
arena needs an entry in `rooms`; without one it gets the Stadium's.

The speed in depth is random, but the same whenever a recording is played (`chance`). The game's own random numbers must not be used for it.
Its sounds of scrap hitting a wall still come when scrap would have hit the original's walls.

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
whole robot can have the same one. The next level is on offer as soon as one is bought. Of the player's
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
they are, as in the tournament files, added up over all of them. The portraits for new pilots, Iceman, Angel, Devan Shell and Bethany
have no fights there and count as 1.

What was bought, who was beaten and what is on offer is at the end of the pilot's `.CHR` file. The original game can load that file,
but leaves those out when it saves it. Wins from before this was added aren't known. The texts are only in English.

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

The scripts, and with them the light that the torches throw on the walls, are the original's. The draw list keeps the original's picture,
too: `draw_list_instead` (`src/sprite.c`) draws another one in its place at no cost and counts what the original would have taken, so the fight
keeps its pace. The Ice Pit, and the Fire Pit while Ice fights there, have only mist over the torches, which is as it was. With `OMF_PARTICLE_COST=1`
only the four pictures are shown.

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

### Smoother scrap and destruction moves of Jaguar

Between each two poses of these moves there is one more picture (`src/poses.c`), seven in the scrap move and four in the destruction. They are made
when Jaguar is loaded, which takes less than a tenth of a second: the table `poses` says where the joints are in each of the nine poses, and each
part of the robot (head, chest, upper arm and so on) is laid along the joints halfway between two of them. `changes` says from which of the
two poses each part is taken. The picture is shown at the end of the first pose's time, for a third of the shorter one of the two, but at least for a tick. So the moves
take as long as before, and each pose comes at the same moment.

Only the window shows these pictures, as the game finds out what touches a robot from its frame: `draw_list_pose` (`src/sprite.c`) makes
them a part of what the window puts together after the last blow, and takes them out of the frame again. So fights and recordings don't change. The poses of
the opponent are as they were. If the file of the robot has other pictures, or with `OMF_PARTICLE_COST=1`, only the original's poses are shown.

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

### Smooth ending of the one-player game

The pilot in the lift has 21 pictures, shown for 12 ticks each, and the ship that flies to the moon 72, for 10 to 20 ticks. The moon goes by
whole pixels. The game still draws them like that, but the window shows what is between them (`src/finale.c`), with all the colours that a screen
has today. The still picture before them is as it was, and so are all texts.

- **The lift.** What moves goes along its way, at fractions of a pixel: the lamps of the shaft and their light on the wall, and the reflections in the
  visor and on the helmet. The table `movers` has where each is in every picture. The shoulders and the helmet stay in front of them (`lamp_seen`). The lamp
  behind the helmet is never seen whole, so it looks like the left one. The light on the face goes down row by row, and everything else fades from one
  picture to the next.
- **The ship.** Where it is, how long, how slanted and how high is worked out from the light of its pixels in each picture (`ship_measure`), also when
  it is only two pixels large. In between, both pictures are laid on top of each other where the ship is by then, and one fades into the other. The first three are cut
  off by the edge of the screen, so their numbers are in `cut_off`, fitted to the fourth one. The ship also flies in from the edge now, instead of appearing with its nose
  already 45 pixels inside.
- **The moon** goes along a smooth curve through the places in its script.

Everything takes as long as before. In the original the ship is gone for a moment and then stands still for a tenth of a second whenever one of its four
animations follows another; here it flies on, and that time is spread over all of its pictures. If the files have other pictures, or with `OMF_PARTICLE_COST=1`, the
original's are shown.

### The photo for the news

The second picture in the news after a fight is a photo that the game takes when a round is decided (`fight_photo_take`, `src/arena.c`). It shrinks
the part of the frame with both robots to 140 x 100 pixels by leaving out rows and columns, up to every second one, or repeats some when the robots
are close together. The window has four times as many points in each direction, enough for every pixel of the frame, so it draws the photo from the
frame itself (`src/newsphoto.c`): the same part of it, in the same place, with 64 greys instead of 32. A point that lies on the border between
two pixels gets something of both, so all of them look equally large.

The game still makes its own photo and shows it, and the window draws only where the screen has it: the question after a lost fight stays in front, and
fading in and out needs nothing more. With `OMF_PARTICLE_COST=1` only the game's photo is shown.

### The Ice Pit

A sixth arena, a clone of the Fire Pit (`src/icepit.c`): when a sphere is hit, Shadow's ice instead of a fireball comes out of the floor under the
opponent and freezes it. Fire and Ice can be called there, too. Two players find it between the Desert and the Stadium; one-player games and
tournament fights without an arena of their own choose it like any other.

It has no file. `ARENA3.BK` already has a blue palette and torches with only mist over them, which the original shows while Ice fights in the Fire
Pit. The ice is read from Shadow's file (`FIGHTR1.AF`) when the arena is loaded: the crystals of move 60, and the damage and the victim's script of
move 54. So a frozen robot is in `STATE_HURT`, as after any other hit, and can be hit as usual, which ends the freeze; without a hit it lasts
72 ticks. The ice waits, for 120 ticks at most, while the opponent is in the air or can't be hit (`ice_pit_waits`). There is no explosion, no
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

### Rain in the Power Plant

It rains in one of three fights in the Power Plant, for the whole fight (`src/rain.c`). The drops are drawn over
the frame, like sparks and scrap (see "What is seen" above), at the pace of the fight: slower in slow motion, and not at all in a pause.

Each drop has its own place on the floor. Those behind the robots pass behind them, those in front pass in front, and those as far away as
the robots hit them and splash, so the floor below a robot stays dry. Where the robots are is seen from the frame: only they use the
first 96 colours of the palette. On the floor a drop leaves a ring and sometimes a droplet; those outside the fence are behind it (`fence_find`). Bars, names, texts and menus stay in front of the rain.

Rain is drawn in whole pixels of the game, a drop one pixel wide, so that it looks as far away as the rest of the picture. Each drop has a path
of its own, nearly straight (`drop_start`): light ones fall slower and are blown further, and no two beside each other fall quite alike. The wind
turns from side to side all the time (`wind_now`), but a drop keeps the course it started with, so they never bend together.

It is only seen: the fight, recordings and network games don't depend on it, and it isn't in the photo for the news. The two players of a
network game can have different weather. `ONE_IN` and `DROPS` in `src/rain.c` set how often and how hard it rains, and `OMF_RAIN` switches it.

### Marks in the sand of the Desert

What touches the sand of the Desert leaves a mark in it (`src/sand.c`): feet leave prints and trails, robots that fall or are thrown a dent, scrap
small pits, the shots of the jets two rows of holes, and a robot that explodes a crater. They stay for the whole fight. Between two rounds,
when it gets later, the wind fills them up by half.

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
