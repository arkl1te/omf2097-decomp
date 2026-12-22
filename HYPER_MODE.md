# Fight Mode: Normal vs Hyper

Hyper doesn't change any stats. Damage, speed, health and AI are the same in both modes.
All it does is swap the animation scripts of some special moves and projectiles for
alternate versions stored in the robot files (`FIGHTRn.AF`).

## How it works in the code

- **The setting.** Fight Mode is bit 5 (`0x20`) of `g_options` (`0x8e5e2`). Set means Hyper.
  The gameplay menu prints it with `lang_string(0xdc + bit)`, where `0xdc` is `NORMAL` and
  `0xdd` is `HYPER` (in-game string ids, 1-based) (`scores.c`, `0x06160e`).
- **Who reads it.** Apart from the menu and the network-play settings sync (`com.c`,
  `0x02b703` and `0x02e874`), only one function reads the bit: `f_01d6f8`
  ([afover.c](recomp/gen/afover.c#L14367)). It runs once per robot when a fight starts
  (`fight.c`, `0x0318ed` and `0x0318f7`).
- **The robot data.** Each move record is `0x230` bytes, starting at `HAR + 0x970`:
  - `+0x19c`: pointer to the animation script.
  - `+0x1a0`: 10 pointers to the extra scripts, filled in file order by the AF loader
    ([aobject.c](recomp/gen/aobject.c#L6530), `0x021316`).
  - `+0x1dc` bit `0x40`: the move was loaded (set at `0x0213cf`).
  - `+0x1e4`: the 21 move-header bytes from the AF file. `+0x1f1` is header byte 13
    (category) and `+0x1f7` is header byte 19 (extra-script selector).
- **What the extra-script slots mean:**

  | Slot | Used for |
  |---|---|
  | 0 | Normal mode |
  | 1 | Hyper mode |
  | 2+ | Tournament enhancement levels, applied in order up to the pilot's level |
  | 0–9 | For selector 1 (punches) or 2 (kicks): arm or leg speed 0–9 instead |

- **The swap rule.** In 1P/2P matches (`0x847e4 == 2`; tournament is `1`):
  - A move is eligible if it is loaded and either its selector is 3, 4 or 5 (specials) or
    its category is 8 (projectiles).
  - If the move's script in slot `hyper ? 1 : 0` is longer than one character, it
    replaces the move's animation script (`anim_set_script`, which frees the old one and copies
    in the new one).
  - The tournament path checks the same bit for the same moves.
- **Hyper-only moves.** These have the single-frame stub `A1` as their Normal script, so
  in Normal mode they effectively don't exist.

Script tags that show up in the changes:

- `cx±n` / `cy±n`: the player can steer the object.
- `jnNN`: the move can chain into move NN.

The FAQ confirms what both tags do. I haven't decoded the other tags.

## Changes per robot

Move numbers are AF move ids. Inputs are in the FAQ's notation.

| Robot (file) | Hyper adds |
|---|---|
| Jaguar (`FIGHTR0`) | **Air Jaguar Leap** (air qcf+P, move 15). The **Concussion Cannon** projectile (move 38) can be steered (`cx+4cy+4`). |
| Shadow (`FIGHTR1`) | Nothing. |
| Thorn (`FIGHTR2`) | **Air Speed Kick** (air qcf+K, move 15). Kick move 39 can chain into it (`jn15`). |
| Pyros (`FIGHTR3`) | **Air Fire Spin** (air d,P, move 22) and **Air Thrust Attack** (air f,f+P, move 23). |
| Electra (`FIGHTR4`) | **Air Rolling Thunder** (air f,f+P, move 37). **Ball Lightning** (move 33) can be steered (`cx+2cy+2`). |
| Katana (`FIGHTR5`) | **Air Rising Blade** (air qcf+P, move 24). Rising Blade sub-animation 27 gains `cp`/`aw` tags; I don't know what they do. |
| Shredder (`FIGHTR6`) | **Air Headbutt** (air qcf+P, move 25). The hcf+P special (move 17) can chain into move 22 (`jn22`). The d,u,d+K move (22) is reworked: in Normal it spawns an object (`mm22`); in Hyper it doesn't, and it gains `aa`/`jj` tags. |
| Flail (`FIGHTR7`) | **Swinging Chains** (d,P and d,K, moves 39 and 31) can be steered while spinning (`cx+40`). |
| Gargoyle (`FIGHTR8`) | **Air Wing Charge** (air f,f+P, move 24). Wing Charge (qcf+P, move 22) can chain into it (`jn24`). He can also steer in the air during a normal jump (move 1, `cx+4cy+4`). |
| Chronos (`FIGHTR9`) | Both projectiles (moves 38 and 39) get a short window where they can be steered (`cx+30cy+30`, `cx+14cy+14`). |
| Nova (`FIGHTR10`) | Nothing. |

In short, Hyper gives you three things:

1. **Air versions of specials** for 7 of the 11 robots.
2. **Steerable projectiles or attacks** for Jaguar, Electra, Flail and Chronos, plus
   Gargoyle's jump.
3. **A few extra chains** between specials for Thorn, Shredder and Gargoyle.

## Cross-check

robyrt's Definitive FAQ (<https://www.omf2097.com/robyrt/omf/omf.txt>) says Hyper mode
"allows some 'advanced' features like controllable projectiles and air special moves."
It marks the air specials above as "E0" (Hyper required). It also notes that the Jaguar
and Electra projectiles and Flail's Swinging Chains can be steered in Hyper. All of this
matches the data. Robot names are matched to `FIGHTRn` numbers by the order of the
robots in the game.

## Reproducing the diff

The diff came from a small AF parser written for this analysis. An AF file has:

- a 29-byte header;
- then, for each move: a move id byte, the animation, 21 header bytes, a 21-byte input
  string and a footer string;
- an animation's extra scripts are stored as a count byte followed by length-prefixed
  strings.

For every move whose selector is 3, 4 or 5 or whose category is 8, the script compares
slot 0 against slot 1, falling back to the base script when a slot is empty.
