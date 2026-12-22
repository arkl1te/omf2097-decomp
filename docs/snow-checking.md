# Video Options: "Snow checking"

**Short version:** when ON, the game waits for the monitor's vertical retrace before it
writes new colours to the VGA palette (DAC). It only affects palette changes: how fast they
happen, and whether they could glitch on old hardware. It is OFF by default.

## Where it lives

- **Label:** ENGLISH.DAT entry 377, `SNOW CHECKING %s`. The game's string lookup
  (`lang_string`, 0x654e4) is 1-based, so the menu asks for ID `0x17a`.
- **Help text (entry 385):** *"Turning this off will speed up palette animations, but may
  cause snow or flicker with some video cards."*
- **Storage:** bit 11 (`0x0800`) of the 16-bit options word `g_options` at `0x8e5e2`. Code
  that reads it tests `M8(0x8e5e3) & 8`.
- **Menu:** `f_0608fc` in [recomp/gen/scores.c](../recomp/gen/scores.c) draws the Video
  Options screen; the toggle handler is at 0x060c61.

The same word holds the other video settings:

| Setting       | Bit(s) |
|---------------|--------|
| Shadows       | 2–3    |
| Screen shakes | 6      |
| Animation     | 7      |
| Palette anim  | 8      |
| Snow checking | 11     |
| Menus         | 15     |

**Default:** "Reset to default" (0x060d27) clears bits `0x9cc` and then sets `0x1cc`. That
leaves bit 11 at 0, so snow checking is OFF by default.

## What it does

Only two functions read the bit:

1. **`f_05e588`** (recomp/gen/random.c): the general palette upload. It takes a start index
   in DL, a count in BL and RGB data in ECX, and writes them to ports `0x3C8`/`0x3C9`.
   Called from com, melee, mechlab and random.
2. **`f_05f0c4`** (recomp/gen/scores.c): the palette fade/diff upload, which writes only the
   entries that changed. Called from the fight loop (0x03063b) and object code (0x05ceb1).

With the bit set, both run this loop before writing to the palette:

```c
start = g_timer_ticks;                    /* 0x87268, bumped by the timer IRQ */
while (!(inb(0x3DA) & 8)                  /* wait for vertical retrace...      */
       && g_timer_ticks - start <= 2) ;   /* ...or give up after ~3 timer ticks */
```

With the bit clear, they skip the wait and write to the palette straight away.

## Why it exists

On some 1990s VGA/SVGA cards, writing to the colour palette while the screen was being drawn
made the card send garbage pixels for a moment. That showed up as speckles ("snow") or
flicker. Writing during the vertical blank avoids it. The cost is up to a frame's wait (about
14 ms at 70 Hz) per palette upload, which slows lightning flashes, flame flicker and fades.

## In the native build (recomp/)

Snow can't happen in the native build, because the runtime draws each whole frame from the
stored palette. So the toggle now only affects timing. The 0x3DA emulation in
[recomp/runtime/io.c](../recomp/runtime/io.c) reports each frame's retrace to the game only
once:

- **ON:** each palette upload waits for the next emulated retrace, so palette animation runs
  at most once per 70 Hz frame, as on period hardware.
- **OFF (default):** uploads happen at once.

Leaving it OFF is fine and slightly faster.

## Open question

Where `g_options` sits inside SETUP.CFG hasn't been traced yet, so the current setting can't
be read straight from the config file.
