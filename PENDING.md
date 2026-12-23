# Pending work

Open tasks and decisions for the native build in [recomp/](recomp/), as of 2026-12-23. How the build
works, how to test it and which bugs are fixed is in [recomp/README.md](recomp/README.md).

Order I recommend: convert the last function of the fight code, run the rollback test, then decide on online play.

Only one session at a time should edit `recomp/src` and `tools/recomp/symbols.txt`.

## Status

- 452 functions are hand-written C. `progress.py` shows 448 of 550 (49.4% of the instructions), as it
  leaves out four that sit in the C library's part of the program (`str_scramble`, `str_descramble`,
  `mem_free`, `mem_free_slot`).
- All of them are checked: self-tests, replays, `returncheck.py`, `speedcheck.py --runs 14` and a soak
  run show no unexplained difference. About 3% of the hand-written lines have not run in a saved check
  (`linecover.py report` lists them).
- For current numbers, run this from `recomp/`:
  `../.venv/bin/python ../tools/recomp/progress.py 1000`

## Decisions

| Topic | Decision |
|---|---|
| Original modem/IPX network play | Skipped: too old to be worth it. Keep the generated code so the game still builds, but don't rewrite or test it. |
| Online play with rollback | Not decided. Run the rollback test (below) first; it shows whether it can work. |

## 1. Convert the fight code

These matter most for understanding the game, for modding and for rollback:

| Function | Instructions | What it is |
|---|---|---|
| `f_013d44` | 2335 | Runs a robot's script and draws the robot, in one function |

The fight loop is done (`fight_run`, in `recomp/src/fight.c`) and split into steps: read input, advance
the robots and the round by one tick, draw, wait, show.

- [ ] Split `f_013d44` in the same way. Running the script changes the fight (positions, speeds, sounds,
      hidden opponents), so replaying a frame for rollback has to do that part without drawing.

Other large ones: `f_04dc30` (2348), `f_03f218` (2318), `screen_collect_drawings` (1917), `f_04bc84`
(1557), `f_066180` (1403), `f_03d850` (1372), `f_063bc8` (1317).

The eight `f_0257xx` functions (about 1,670 instructions each) start a few bytes apart, so they look
like one routine with several entry points, counted eight times. If so, less is left than the
percentage suggests.

## 2. Small tasks

- [ ] Find out what the main menu's NETWORK option does in our build. It must fail cleanly, not crash
      or hang. If it misbehaves, hide or disable it.
- [ ] Count network-only functions separately in `progress.py`, as otherwise it can never reach 100%.
      `com.c` has 22 unconverted functions. The test scenarios reach four of them (`f_02b064`,
      `f_02ba78`, `f_02d330`, `f_02db18`). Check what calls each of the other 18 before skipping it:
      some message code is shared with recordings.
- [ ] Decide whether to fix the electric walls of the Power Plant, a mistake of the original game. The
      arena's file gives both walls 20 damage, for robots that are knocked against them, but the damage
      is never dealt:
  - `har_hurt` (`0x101F8`, in `recomp/src/hits.c`) should check the script it was given. It checks the
    one of the temporary move it has just made, which is always empty, so it gives up.
  - The wall's lightning animation can't hurt either, as it has no collision points. In test fights,
    robots hit these walls 29 times and never took damage from them.
  - Our build does the same as the original. The fix is one line: `if (script)` instead of
    `if (U32(m + MOVE_VICTIM))`. It would make fights in this arena harder than in the original, and the
    code after that line has never run in a real fight, so test it well. If you fix it, list it in the
    README under "Bugs fixed" and expect the self-tests of `har_hurt` and `har_hit_wall` to differ.
- [ ] Make the speed keys useful in a fight. Not here: this repo keeps them as they are in the original, and
      the change is for a separate repo later. In the original, F9 makes the game slower, but only
      the first time in each fight: `fight_run` sets a counter so that a held key doesn't repeat, and never
      counts it down. F10 should make it faster, but it quits the game at once, everywhere (`menu_input_poll`).
      Our build does the same. No help text mentions either key.

## 3. To check by playing

The automated tests can't judge these. Start the windowed build and:

- [ ] Listen to music and sound effects. Tests only play to a silent output.
- [ ] Play a two-player match to the end, then a few more fights. An original bug that damaged memory
      in every two-player match was fixed.
- [ ] Finish the one-player game and read its ending. It used to get stuck on the text.

## 4. Online play with rollback (proposal)

Each PC runs the fight immediately and guesses the other player's input. When the real input arrives
and differs, the game goes back to that frame and replays up to the present. This would use modern
internet networking (UDP), not the original network code.

### Why it looks possible

- **Small state.** Nearly everything the game knows is in one block of memory: about 1.3 MB of heap
  plus its fixed data.
- **Fast replay.** A fight frame takes roughly 0.2 ms of CPU (estimated from two runs) and is shown for
  about 27 ms. Replaying 8 frames should take around 2 ms.
- **Built to stay in step.** The fight loop reseeds the random numbers from the frame number every
  frame. Every 60 frames it reports a checksum of both robots' state, which can detect that two PCs no
  longer agree.

### Steps

- [x] **Fight loop:** converted and split into steps.
- [ ] **Input:** feed all input in through one place. Now `read_input` in `recomp/src/fight.c` queues it, up
      to three times per frame at low speeds.
- [ ] **Drawing:** split `f_013d44` (section 1), so that a frame can be replayed without drawing it.
- [ ] **Clock:** make it follow the frame count during online fights. Clock ticks are used in
      `har_queue_input`, `har_play_sound`, `f_013d44`, `har_poll_input` and the fight loop itself.
- [ ] **Save and restore:** include what lives outside the game's memory: CPU registers, the list of
      heap blocks and open files (`runtime/dos.c`), timer and keyboard state (`runtime/io.c`), and
      sounds (`runtime/masi.c`). What the fight loop itself remembers is in one place, `struct fight` in
      `recomp/src/fight.c`. Always save at the same point of the loop.
- [ ] **Rollback test, no networking:** every frame, save, go back a few frames, replay them and
      compare all memory. Run it for every robot and arena. **This decides whether to continue.**
- [ ] **Sound:** don't play sounds again in replayed frames.
- [ ] **Networking:** UDP, input prediction, keeping both PCs at the same pace, and exchanging pilots,
      robots and settings before a fight. Menus wait for both players instead of rolling back.
- [ ] **Test on one PC:** run two copies with simulated delay and lost packets.
- [ ] **Connecting players:** direct IP first. Playing without opening a router port would need a
      small relay server.
- [ ] **Real match over the internet**, to judge how it feels.

### Main risk

Hidden differences that make the two games drift apart, such as real time or leftover memory affecting
a fight. One case is known: when a hazard of the arena hits a robot (`hazard_hit`), the number of the move
that does it is never set, so whatever was in memory decides which of the opponent's moves the computer
likes less from then on. The rollback test finds most of them on one PC. Different processors are a
separate risk, which the checksums and a match between two PCs would show.

## Known limits

- Network play is untested: the build has no modem or network support. Only single functions of the
  network code are checked.
- `sprite_draw` differs from the original on purpose, so a replay of `photo_draw` can report a mismatch
  in `g_dirty_cells`. A replay of `run_order_program` always reports one. The README explains why.
