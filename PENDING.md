# Pending work

Open tasks and decisions for the native build in [recomp/](recomp/), as of 2026-12-23. How the build
works, how to test it and which bugs are fixed is in [recomp/README.md](recomp/README.md).

This repository keeps the game as it was. Changes to how it plays, online play with rollback among them, are for a
separate one.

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

Mistakes of the original that stay as they are here; changing them is for a separate repo later:

- [ ] **Speed keys.** F9 makes the game slower, but only the first time in each fight: `fight_run` sets a
      counter so that a held key doesn't repeat, and never counts it down. F10 should make it faster, but it
      quits the game at once, everywhere (`menu_input_poll`). No help text mentions either key.
- [ ] **Steering in the air.** The scripts of some moves (one of Katana's, for example) let the player steer
      the robot sideways and up and down, but up and down does nothing: for robots `har_animate` reads the
      byte after the right one. It works for missiles.
- [ ] **Bouncing off a wall.** A robot that Flail throws against a wall is no longer mirrored while it bounces
      off, as the letter for its sprite takes the place of the "r" that mirrors it (`bounce_off_wall`).
- [ ] **Winning without a move.** After a tournament fight that the player won without making a single move,
      the game can stop with a division by zero: to pick a hidden opponent, `comes_now` (`recomp/src/labfight.c`)
      divides the player's hits by the number of moves. The arena alone would have to beat the
      opponent, so it hardly ever happens, and only three opponents ask for accuracy: Killian (WAR, 50%), Eva
      Earlong (World, 35%) and Bethany (World, 10%).
  - The fix is to multiply instead, `if (!moves || hits * 100 < needed * moves)` for "doesn't appear". It gives
    the same answers otherwise. Without `!moves`, a player who never moved would count as accurate enough.
  - The next condition, average damage, divides by the number of hits, which can be 0 as well. That
    can't crash here, as it's a floating point division: 0 damage / 0 hits counts as too little.
- [ ] **Conditions for hidden opponents that no shipped tournament uses.** Only tournaments made by players could
      run into these two, both in `comes_now` too: the condition for the arena is compared with the field for the
      robot, and the one for wins divides by the player's losses, which ends the game if there are none.
- [ ] **More than ten tournament files.** The list of `.TRN` files has room for ten names. An eleventh overwrites the
      variables behind it (`choose_tournament` and `tournaments_sort` in `recomp/src/lab.c`).
- [ ] **New pilot without a name.** The question "SELECT PHOTO FOR PILOT" leaves out the name that was typed, as it
      isn't in the pilot's record yet (`choose_face` in `recomp/src/lab.c`).
- [ ] **Arguments that start a game at once.** `ONE_PLAYER`, `TWO_PLAYER` and `TOURN` on the command line change the
      first player's controls where they should change the second one's (`main_menu_run` in `recomp/src/main.c`).
      After `ONE_PLAYER` the computer has them, so no key does anything on the pilots' screen. With `TOURN` the
      mech lab's menus still work.
- [ ] **News about the wrong arena.** The reports after a fight always say "Stadium", wherever it was (`news_text` in
      `recomp/src/newsroom.c`).
- [ ] **Arena keys at the mechanic's.** On the screen with the bill the arrow keys still change the arena, though it
      isn't shown and the next fight picks its own (`shop_run` in `recomp/src/shop.c`).
- [ ] **Network play can stop at the start on a bad connection.** The library keeps the last 16 packets, and at the start
      it notes for slot 0 that an empty one has come, but never uses that (`start_exchange` in `recomp/src/netlib.c`).
      16 frames later slot 0 is next: if the other player's packet is late or lost just then, the empty one is taken
      for it. Both games then wait for a packet that the other no longer has, and end with "Other player stopped
      responding!". With 10% of the packets lost this happened in 3 of 12 matches of the original code; without
      losses in none.
- [ ] **Too many messages in one frame.** More than 100 bytes of them end a network game with an error
      (`net_process_messages` in `recomp/src/com.c`). The photo colours alone are 144 bytes, but nothing sends them.
- [ ] **Electric walls of the Power Plant.** The arena's file gives both walls 20 damage, for robots that are
      knocked against them, but it is never dealt: `har_hurt` (`recomp/src/hits.c`) checks the script of the
      temporary move it has just made, which is always empty, not the one it was given. In test fights, robots
      hit these walls 29 times and never took damage from them. The fix is one line, `if (script)` instead of
      `if (U32(m + MOVE_VICTIM))`. It would make fights there harder than in the original, and the code after
      that line has never run in a real fight.

## 3. To check by playing

The automated tests can't judge these. Start the windowed build and:

- [x] Music and sound effects, a two-player match, and the news and mechanic screens (played on 2026-12-23, no problems).
- [ ] Finish the one-player game and read its ending. It used to get stuck on the text.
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
a fight. One case is known: when a hazard of the arena hits a robot (`hazard_hit`), the number of the move
that does it is never set, so whatever was in memory decides which of the opponent's moves the computer
likes less from then on. Two copies on one PC stay in step in network matches (`netplay.py`), but there both
run every frame only once; the rollback test finds most of what is left. Different processors are a
separate risk, which the checksums and a match between two PCs would show.

## Known limits

- The game has no menu entry for network play. A driver, a program of its own such as `NETARENA.EXE`, connected the
  machines and started the game. The original's drivers don't run here; `OMF_NET` (README) connects two copies instead.
  The arena with its list of players was part of `NETARENA.EXE` and isn't rebuilt.
- `sprite_draw` differs from the original on purpose, so a replay of `photo_draw` can report a mismatch
  in `g_dirty_cells`. A replay of `run_order_program` always reports one. The README explains why.
