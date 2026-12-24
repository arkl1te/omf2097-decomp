# Pending work

Open tasks and decisions for the native build in [recomp/](recomp/), as of 2026-12-23. How the build
works, how to test it and which bugs are fixed is in [recomp/README.md](recomp/README.md).

This repository keeps the game as it was, but fixes its mistakes, lets the player choose the robot's colours from swatches, buy more of them and several levels of training and upgrades at once, and can be used with the mouse. Other changes to how it plays, online play with rollback among
them, are for a separate one.

Only one session at a time should edit `recomp/src` and `tools/recomp/symbols.txt`.

## Status

- **The rewrite is done.** All 550 functions of the game are hand-written C, network play included.
- All of it is checked: self-tests, network matches between two copies (`netplay.py`), replays,
  `returncheck.py`, `speedcheck.py --runs 14` and a soak run show no unexplained difference. About 1% of
  the hand-written lines have not run in a saved check: mostly running out of memory, menu entries of
  network games, and the end of the program (`linecover.py report` lists them).
- The C library (`recomp/gen/clib.c`) is still recompiled code. The game calls it for files, memory, `sprintf`
  and floating point.
- For current numbers, run this from `recomp/`:
  `../.venv/bin/python ../tools/recomp/progress.py`

## Decisions

| Topic | Decision |
|---|---|
| Original modem/IPX network play | Rewritten as it was, and tested with a stand-in for the original's drivers (`recomp/runtime/net.c`). |
| Online play with rollback | Not here: it would change the game. The proposal in section 4 is for a separate repository. |

## 1. What the code still needs

- [ ] **Files that were rewritten first.** Many functions in the older files of `recomp/src` still use numbers for
      fields (`U16(pilot + 0x108)`) that have names by now (`PILOT_HEALTH` in `har.h`).
- [ ] **The C library.** Decide whether its calls should go to the host's own library one day (`w_sprintf`, `w_read`,
      floating point). It would make the code read like normal C, but floating point has to round as the original does.

The program also has an old copy of `screen_collect_drawings` at `0x24AC0` that nothing calls. `symbols.txt` lists its
pieces as dead, so they are neither translated nor counted.

## 2. Small tasks

- [ ] Search the older files in `recomp/src` for values kept across a call that can change them, where the
      original reads them again. Two mistakes of this kind turned up in `make_object` and
      `arena_hit_objects` (both fixed), and only tests aimed at those exact cases caught them.

Mistakes of the original in network play, which stay as they are for now. The others that were listed here are fixed (see "Bugs
fixed" in [recomp/README.md](recomp/README.md)).

- [ ] **Network play can stop at the start on a bad connection.** The library keeps the last 16 packets, and at the start
      it notes for slot 0 that an empty one has come, but never uses that (`start_exchange` in `recomp/src/netlib.c`).
      16 frames later slot 0 is next: if the other player's packet is late or lost just then, the empty one is taken
      for it. Both games then wait for a packet that the other no longer has, and end with "Other player stopped
      responding!". With 10% of the packets lost this happened in 3 of 12 matches of the original code; without
      losses in none.
- [ ] **Too many messages in one frame.** More than 100 bytes of them end a network game with an error
      (`net_process_messages` in `recomp/src/com.c`). The photo colours alone are 144 bytes, but nothing sends them.

## 3. To check by playing

The automated tests can't judge these. Start the windowed build and:

- [x] Music and sound effects, a two-player match, and the news and mechanic screens (played on 2026-12-23, no problems).
- [ ] Finish the one-player game and read its ending. It used to get stuck on the text.
- [ ] Fight with `BIG` 9 (hold B, I, G and 9): the fight should keep its speed, and the scrap fly smoothly.
- [ ] Destroy a robot in each arena: do sparks and scrap fly far enough in depth, and are they the right size? `DEEP` in `flight_begin`,
      `LOWEST` in `room_prepare` and the table `rooms` (`recomp/src/particles.c`) set that.
- [ ] Destroy robots of different sizes, such as Jaguar and Flail: do they get hot at the right pace, and are the pieces too many or too few?
      `HEATS`, `STAYS` and `COOLS` in `recomp/src/heat.c` and `USUAL` in `explosion_pieces` (`recomp/src/hits.c`) set that.
- [ ] Destroy a robot next to a rod in the Desert: do sparks and scrap bounce off the force field where you would expect it?
- [ ] Destroy a robot in the Danger Room: does scrap get dark at the right pace towards the back and higher up? `light_on_ground` and
      `light_at` (`recomp/src/particles.c`) set that.
- [ ] Beat and destroy opponents, Kreissack among them: the slow motion and the flash should last as long as in the original, but be smooth. Also against a
      wall, so that the screen shakes: everything should move together, without black strips or jumps.
- [ ] Win the North American tournament, or press E in the mech lab with a pilot who has: the gates and the shadow behind them should
      close smoothly, in 20 seconds.
- [ ] Win the Katushai tournament, or press E in the mech lab with a pilot who has: lightning and thunder should come every 5 to 6 seconds
      on average, at random.
- [ ] Finish the one-player game and watch its ending: does the light in the lift go down evenly, also over the face, and does the ship fly smoothly until it is
      at the moon? The ways in the lift are in `movers`, how long the light takes for a row of the face is `TAKES` in `lift_rest` (`recomp/src/finale.c`).
- [ ] Look at the torches in the Fire Pit: do the flames move well, and at the right pace? `RISE` and `ALONE` in `recomp/src/flames.c` set how
      far they rise and how much their pixels stay together.
- [ ] Do Jaguar's scrap and destruction moves: do the pictures between the poses look right in motion? The joints in `poses` and the time in
      `script_read` (`recomp/src/poses.c`) set that.
- [ ] Look at the spikes in the Danger Room, with hazards on: do they and their shadows come out and go back smoothly (`recomp/src/spikes.c`)?
- [ ] Throw a robot against a force field in the Desert: does the field go out smoothly, and at the right pace? The moments in `script_read`
      (`recomp/src/fields.c`) set that.
- [ ] Watch the spotlights behind the main menu for a while: do they move evenly, and do they wait often and long enough where they turn
      around (`WAITS_OFTEN` and `wait` in `recomp/src/spotlight.c`)?
- [ ] Fire Jaguar's Concussion Cannon (down, back, punch), and steer it in hyper mode: does the trail follow it well, and is it as long and as
      bright as you like? `TRAIL` and `trail_end` in `recomp/src/shot.c` set that.
- [ ] Fight in the Stadium: do the robots shine enough in the middle, and do the highlights look right in motion (the numbers at the top of
      `recomp/src/shine.c`)?
- [ ] Fight in the Ice Pit (left of the Stadium in a two-player game) and hit the spheres: does the ice feel right, do the spheres look right
      in motion (the numbers at the top of `recomp/src/pearl.c`), and are the reflections in the walls too strong or too weak (`STRENGTH` in `recomp/src/mirrors.c`)?
- [ ] Fight in the Power Plant with `OMF_RAIN=1`: does the rain look right in motion, and is it too hard or too light? `DROPS` in
      `recomp/src/rain.c` sets how much, `wind_change` how the wind changes, `ONE_IN` how often it rains without `OMF_RAIN`.
- [ ] Fight a few rounds in the Desert, with hazards on for the jets: are the marks in the sand clear enough, or too much after a while? `WEIGHT` in
      `sand_robot` and `BY_DEPTH` in `color_at` (`recomp/src/sand.c`) set that, `LEFT` in `sand_time_goes_by` what is left of them in the next round.
- [ ] Look at the dents and scratches on the robots while they lose health: are they the same as on the mechanic's screen, and do they stay in place well
      enough in motion? `CLEARER` in `recomp/src/dents.c` sets how strong they are.
- [ ] Press F9 and F10 in a fight, and throw a robot against a wall of the Power Plant with hazards on (20 damage, more in the air).
- [ ] Buy colours with the PAINT button of the BUY menu (see "Buying colours" in the README), and try them in a few tournaments:
      do the prices feel right? They are in `paint_price` in `recomp/src/paint.c`.
- [ ] Choose colours from the swatches (see "Choosing colours" in the README): does a held arrow key move at the right speed? `FIRST_WAIT`
      and `NEXT_WAIT` in `lab_swatches` (`recomp/src/lab.c`) set that.
- [ ] Use the mouse in the menus, for choosing pilots and robots, and in the mech lab (see "Mouse" in the README). Drag the robot there and let go:
      does it turn fast enough, and return to its usual speed at the right pace? `FRAMES_PER_PIXEL` and `SETTLES` in `robot_turn`
      (`recomp/src/labdraw.c`) set that.
- [ ] Destroy an opponent, and beat Kreissack: does the blur during the flash have the right strength? So far only the same explosion and
      a flash as strong as Kreissack's were seen, put into a fight for a test (`WIDEST` in `recomp/runtime/bloom.c`).
- [ ] Glow (see "Glow" in the README): is MEDIUM right on your monitor, in every arena? The strengths are in `arena_strengths` and
      `background_strengths` (`recomp/src/glow.c`), the width of the halos in `parts` (`recomp/runtime/bloom.c`).
- [ ] Discord (see "Discord" in the README): create the application, enter its ID and upload the pictures, then look at the profile while playing.
      So far only a stand-in for Discord has received the texts.
- [ ] Play the Windows build on a real Windows: picture, sound, keys, mouse and Discord. So far it only ran in Wine, where it stayed in
      step with the Linux build in a network match.
- [ ] Play a network match between two computers. So far only two copies on one computer have played each other.

## 4. Online play with rollback (proposal, for a separate repository)

Each PC runs the fight immediately and guesses the other player's input. When the real input arrives
and differs, the game goes back to that frame and replays up to the present. The original network
code waits for the other player in every frame instead.

### Why it looks possible

- **Small state.** Nearly everything the game knows is in one block of memory: about 1.3 MB of heap
  plus its fixed data.
- **Fast replay.** A fight frame takes roughly 0.2 ms of CPU (estimated from two runs) and is shown for
  about 27 ms. Replaying 8 frames should take around 2 ms.
- **Built to stay in step.** The fight loop reseeds the random numbers from the frame number every
  frame. Every 60 frames it reports a checksum of both robots' state, which can detect that two PCs no
  longer agree.

### Steps

- [x] **Fight loop:** split into steps (`fight_run` in `recomp/src/fight.c`).
- [ ] **Input:** feed all input in through one place. Now `read_input` in `recomp/src/fight.c` queues it, up
      to three times per frame at low speeds.
- [x] **Robots and objects:** what changes the fight (`script_advance`, `object_advance`) is apart from
      drawing (`har_draw`, `object_draw`), in `recomp/src/animate.c` and `recomp/src/objects.c`.
- [ ] **Frames without drawing:** give `fight_frame_draw` a way to skip the drawing. Three things in
      `har_draw` still have to happen: the script of a move shown instead ("bm") goes on, jumps run their
      script again, and two flags are cleared. Hits read robots from the last picture (`anim_hit_test`), so
      replayed frames need at least the robots drawn.
- [ ] **Clock:** make it follow the frame count during online fights. Clock ticks are used in
      `har_queue_input`, `har_play_sound`, `har_animate`, `har_poll_input` and the fight loop itself.
- [ ] **Save and restore:** include what lives outside the game's memory: CPU registers, the list of
      heap blocks and open files (`runtime/dos.c`), timer and keyboard state (`runtime/io.c`), and
      sounds (`runtime/masi.c`). What the fight loop itself remembers is in one place, `struct fight` in
      `recomp/src/fight.c`. Always save at the same point of the loop.
- [ ] **Rollback test, no networking:** every frame, save, go back a few frames, replay them and
      compare all memory. Run it for every robot and arena. **This decides whether to continue.**
- [ ] **Sound:** don't play sounds again in replayed frames.
- [ ] **Networking:** input prediction, keeping both PCs at the same pace, and exchanging pilots,
      robots and settings before a fight. Menus wait for both players instead of rolling back.
      The original code already does the exchange and the menus, and `recomp/runtime/net.c` sends its packets over UDP.
- [ ] **Test on one PC:** `netplay.py` already runs two copies with simulated delay and lost packets.
- [ ] **Connecting players:** direct IP is there (`OMF_NET`), but untested between two computers. Playing without opening a router port would need a
      small relay server.
- [ ] **Real match over the internet**, to judge how it feels.

### Main risk

Hidden differences that make the two games drift apart, such as real time or leftover memory affecting
a fight. The one known case, hazards of the arena (`hazard_hit`), is fixed. Two copies on one PC stay in step in
network matches (`netplay.py`), but there both run every frame only once; the rollback test finds most of what is left.
Different processors are a separate risk, which the checksums and a match between two PCs would show.

## Known limits

- The game has no menu entry for network play. A driver, a program of its own such as `NETARENA.EXE`, connected the
  machines and started the game. The original's drivers don't run here; `OMF_NET` (README) connects two copies instead.
  The arena with its list of players was part of `NETARENA.EXE` and isn't rebuilt.
- `sprite_draw` differs from the original on purpose, so a replay of `photo_draw` can report a mismatch
  in `g_dirty_cells`. A replay of `run_order_program` always reports one. The README explains why.
