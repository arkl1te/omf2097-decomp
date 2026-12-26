/* Sprite records and RLE sprite data, rewritten from the recompiled code.
 *
 * Sprite data is a sequence of 16-bit tokens: the low two bits are the operation and the rest
 * a count. Operation 1 is followed by `count` raw pixel bytes. */
#include <stdlib.h>

#include "chains.h"
#include "champion.h"
#include "dents.h"
#include "elements.h"
#include "flail.h"
#include "gates.h"
#include "glow.h"
#include "poses.h"
#include "rain.h"
#include "guest.h"
#include "mirrors.h"
#include "painted.h"
#include "particles.h"
#include "pearl.h"
#include "shadows.h"
#include "shine.h"
#include "shot.h"
#include "trail.h"

gptr sprite_init(gptr s) {
    ICOUNT(7);
    U32(s + SPRITE_DATA) = 0;
    U16(s + SPRITE_X) = 0;
    U16(s + SPRITE_Y) = 0;
    U16(s + SPRITE_SIZE) = 0;
    U8(s + SPRITE_SHARED) = 0;
    U8(s + SPRITE_FLAG_E) = 0;
    return s;
}

gptr sprite_free(gptr s) {
    ICOUNT(12);
    if (U32(s + SPRITE_DATA) && !U8(s + SPRITE_SHARED)) call_guest(w_free, U32(s + SPRITE_DATA), 0, 0, 0);
    U32(s + SPRITE_DATA) = 0;
    return s;
}

/* Add g_color_shift to every pixel below colour 96 (the recolourable range). */
void sprite_shift_colors(gptr s) {
    gptr data = U32(s + SPRITE_DATA);
    ICOUNT(20);
    if (!data) return;
    for (uint16_t off = 0; off < U16(s + SPRITE_SIZE);) {
        uint16_t token = U16(data + off);
        off += 2;
        ICOUNT(25);
        if ((token & 3) != 1) continue;
        uint16_t n = token >> 2;
        ICOUNT(13 + 16 * n);
        for (int32_t i = 0; i < n; i++)
            if (U8(data + off + i) < 96) U8(data + off + i) += U8(g_color_shift), ICOUNT(5);
        off += n;
    }
}

/* Clear a 0x4830-byte animation block and its flag byte. */
gptr anim_block_clear(gptr obj) {
    ICOUNT(4680);
    memset(mem + obj + 0x0C, 0, 0x4830);
    U8(obj + 8) = 0;
    return obj;
}

void empty_function(void) {}
void empty_function2(void) { ICOUNT(1); }
void empty_function3(void) { ICOUNT(1); }
void empty_function_2stack(uint32_t a, uint32_t b) {}   /* takes two stack arguments */

/* Start a new frame in an animation table: entries of 0x54 bytes from +0x54 up to +0x4830;
   each entry's +8 moves to +4. Entries with nothing at +0x5C get bit 0 of +0xC cleared. */
void anim_table_new_frame(gptr table) {
    gptr end = table + 0x4830, e = table;
    ICOUNT(2188);
    if (!U32(e + 0x5C)) U8(e + 0x0C) &= 0xFE;
    for (;;) {
        e += 0x54;
        U32(e + 4) = U32(e + 8);
        U32(e + 8) = 0;
        if (e == end) return;
        if (!U32(e + 0x5C)) U8(e + 0x0C) &= 0xFE;
    }
}

/* ---- the per-frame draw list (an animation table) ---------------------------------------
   220 entries of 0x54 bytes; entry i's fields are at table + 0x54 * i + DRAW_*. */
enum {
    DRAW_FLAGS = 0x0C,      /* uint16: bit 0 in use, bit 1 unchanged since last frame, bit 2 reset,
                               bits 3-6 layer */
    DRAW_X = 0x18, DRAW_Y = 0x1C, DRAW_EXTRA = 0x14,
    DRAW_MODE = 0x50,       /* uint16: drawing flags as given */
    DRAW_C52 = 0x52, DRAW_C53 = 0x53, DRAW_C54 = 0x54, DRAW_C55 = 0x55, DRAW_C56 = 0x56,
    DRAW_LAST_SPRITE = 0x58, DRAW_SPRITE = 0x5C,
    DRAW_ENTRIES = 220, DRAW_SIZE = 0x54,
};
#define DE(i) (table + DRAW_SIZE * (uint32_t)(i))
#define DRAW_LAYER(i) ((U16(DE(i) + DRAW_FLAGS) >> 3) & 0xF)

/* Queue `sprite` at (x, y) in the first free entry from `start` (1 if 0); when the list is full,
   take an entry of a higher layer. Returns the entry, or 0 if nothing was free. An entry whose
   parameters match last frame's is marked unchanged. Mode bits 0x04/0x10 apply a shadow-like
   vertical projection towards y = 190, offset by the sprite's y origin. */
int32_t draw_list_add(gptr table, int32_t start, int32_t x, int32_t y, gptr sprite, uint32_t mode, uint32_t c52,
                      uint32_t c53, uint32_t c54, uint32_t c56, uint32_t c55, uint32_t layer, uint32_t extra) {
    ICOUNT(141);
    if (!sprite) return 0;
    if (!start) start = 1;
    int32_t i = start;
    while (i < DRAW_ENTRIES && U32(DE(i) + DRAW_SPRITE)) i++;
    if (i >= DRAW_ENTRIES)
        for (i = DRAW_ENTRIES - 1; U32(DE(i) + DRAW_SPRITE) && --i > 0;) {}
    if (i == 0) {                                     /* full: displace a higher layer */
        uint8_t my_layer = (uint8_t)layer;
        i = start;
        while (i < DRAW_ENTRIES && U32(DE(i) + DRAW_SPRITE) && my_layer < DRAW_LAYER(i)) i++;
        if (i >= DRAW_ENTRIES)
            for (i = DRAW_ENTRIES - 1; U32(DE(i) + DRAW_SPRITE) && my_layer < DRAW_LAYER(i) && --i > 0;) {}
        if (i == 0) return 0;
    }
    gptr e = DE(i);
    if (U8(e + DRAW_C52) == (uint8_t)c52 && U8(e + DRAW_C53) == (uint8_t)c53 && U8(e + DRAW_C54) == (uint8_t)c54 &&
        U8(e + DRAW_C56) == (uint8_t)c56 && U8(e + DRAW_C55) == (uint8_t)c55 && U32(e + DRAW_X) == (uint32_t)x &&
        U32(e + DRAW_Y) == (uint32_t)y && U16(e + DRAW_MODE) == (uint16_t)mode && U32(e + DRAW_LAST_SPRITE) == sprite)
        U8(e + DRAW_FLAGS) |= 2;
    U8(e + DRAW_FLAGS) &= 0x87;
    U16(e + DRAW_FLAGS) |= (uint16_t)((layer & 0xF) << 3);
    U32(e + 0x10) = 0;
    U8(e + DRAW_C52) = (uint8_t)c52;
    U8(e + DRAW_C53) = (uint8_t)c53;
    U8(e + DRAW_C54) = (uint8_t)c54;
    U8(e + DRAW_C56) = (uint8_t)c56;
    U8(e + DRAW_C55) = (uint8_t)c55;
    U32(e + DRAW_EXTRA) = extra;
    uint8_t m = (uint8_t)mode;
    int32_t h = I16(sprite + 8);
    if ((m & 4) && (m & 0x10)) y = 190 - ((190 - (y - h)) >> 2);
    else if (!(m & 4) && (m & 0x10)) y = 190 - ((190 - (y + h)) >> 2);
    U32(e + DRAW_X) = (uint32_t)x;
    U32(e + DRAW_SPRITE) = sprite;
    U16(e + DRAW_MODE) = (uint16_t)mode;
    U32(e + DRAW_Y) = (uint32_t)y;
    U8(e + DRAW_FLAGS) |= 1;
    if (m & 8) {
        U32(e + 0x30) = U32(e + 0x34) = U32(e + 0x3C) = 0;
        U8(e + DRAW_FLAGS) |= 4;
        U32(e + 0x38) = 0;
    } else {
        U8(e + DRAW_FLAGS) &= 0xFB;
    }
    return i;
}

/* Free and delete the sprite object at *slot. */
void sprite_delete(gptr slot) {
    ICOUNT(15);
    if (U32(slot)) call_guest(w_operator_delete, sprite_free(U32(slot)), 0, 0, 0);
    U32(slot) = 0;
}

/* Is (x, y) inside the sprite (relative to its origin)? */
uint32_t sprite_hit_test(gptr s, int32_t x, int32_t y) {
    ICOUNT(12);
    x -= I16(s + SPRITE_X);
    y -= I16(s + SPRITE_Y);
    return x >= 0 && x <= I16(s + SPRITE_WIDTH) && y >= 0 && y < I16(s + SPRITE_HEIGHT);
}

/* Clear bit 0 of every arena object (200 of 0x44 bytes at +0x63FC) whose kind matches `kind`
   (non-zero) or whose owner is `owner` (non-zero). */
void arena_objects_disable(gptr arena, uint32_t kind_arg, uint32_t owner) {
    ICOUNT(3015);
    int32_t kind = (uint8_t)kind_arg;
    for (int16_t i = 0; i < 200; i++) {
        gptr o = arena + (uint32_t)i * 0x44;
        uint32_t k = (uint32_t)((uint16_t)(U16(o + 0x642A) << 2) >> 8);
        if ((kind == (int32_t)k && kind != 0) || (owner && owner == U32(o + 0x6430))) U8(o + 0x6426) &= 0xFE;
    }
}

/* Same as sprite_delete, returning the slot. */
gptr sprite_slot_clear(gptr slot) {
    ICOUNT(9);
    if (U32(slot)) call_guest(w_operator_delete, sprite_free(U32(slot)), 0, 0, 0);
    U32(slot) = 0;
    return slot;
}

/* Recolour a sprite's pixel runs through the colour map. The data is a list of 16-bit codes:
   type in the low two bits, n above; type 0 sets the current line (g_sprite_line), type 1 is
   followed by n pixels. */
void sprite_recolor(gptr s) {
    ICOUNT(16);
    gptr data = U32(s);
    if (!data) return;
    for (uint16_t i = 0; i < U16(s + 4);) {
        uint16_t code = U16(data + i);
        uint16_t n = code >> 2;
        i += 2;
        ICOUNT(17);
        if ((code & 3) == 0) U16(g_sprite_line) = n;
        else if ((code & 3) == 1) {
            ICOUNT(8);
            colors_map(data + i, n);
            i += n;
        }
    }
}

/* Recolour every sprite of an animation (count at +0x0A, 16-byte sprites from +0x0C). */
void anim_recolor(gptr anim) {
    ICOUNT(17);
    for (int16_t i = 0; i < U8(anim + 0x0A); i++) ICOUNT(14), sprite_recolor(anim + 0x0C + (uint32_t)i * 16);
}

/* Copy `count` pixels from src to dst, with the first robot's colours (0..47) changed to the second's (48..95). */
void second_colors_copy(uint32_t unused, uint32_t count, gptr src, gptr dst) {
    (void)unused;
    ICOUNT(7 + 12 * count);
    while (count--) {
        uint8_t c = U8(src++);
        U8(dst++) = c < 48 ? c + 48 : c;
    }
}

/* The same, reading src backwards from its last byte. */
void second_colors_copy_reversed(uint32_t unused, uint32_t count, gptr src, gptr dst) {
    (void)unused;
    ICOUNT(9 + 12 * count);
    src += count - 1;
    while (count--) {
        uint8_t c = U8(src--);
        U8(dst++) = c < 48 ? c + 48 : c;
    }
}

/* ---- drawing sprites ---------------------------------------------------------------------- */

#define DRAW_SURFACE 0x8E48Cu           /* gptr: pixels drawn into */
#define DRAW_PITCH 0x8E498u             /* int16: bytes per row */
#define DRAW_CLIP 0x8E49Cu              /* int16 x0, y0, x1, y1 */
#define REMAP_TABLES 0x8BF7Bu           /* 256 bytes each, numbered from 1 */
#define REMAP_SHADOW 0x8C37Bu           /* the table g_remap_table normally points to */
#define GROUND_Y 190                    /* shadows are flattened towards this row */

/* g_draw_flags */
enum { MIRROR = 0x001, FLIP = 0x004, SHADOW = 0x010, REMAP_MASK = 0x0E0,
       BLEND = 0x100, ADD = 0x200, SHADE = 0x400, SECOND = 0x800 };

struct drawing {
    gptr sprite, pixels;
    uint32_t flags;
    int32_t x, y;                       /* the sprite's origin corner on the screen */
    int32_t pitch, clip_x0, clip_y0, clip_x1, clip_y1;
    uint32_t level;
    bool plain;                         /* not scaled, solid: copy the pixels */
    bool row_shown;                     /* shadows show one source row in four */
    uint32_t forward, reversed;         /* guest functions that draw a run (sprite_draw_with) */
};

static void text_box_x(int32_t left, int32_t right) { U32(g_text_box) = (uint32_t)left, U32(g_text_box + 4) = (uint32_t)right; }
static void text_box_y(int32_t top, int32_t bottom) { U32(g_text_box + 8) = (uint32_t)top, U32(g_text_box + 12) = (uint32_t)bottom; }

static struct drawing drawing_begin(gptr sprite, int32_t x, int32_t y) {
    struct drawing d = {.sprite = sprite, .pixels = U32(DRAW_SURFACE), .flags = U16(g_draw_flags), .x = x, .y = y,
                        .pitch = I16(DRAW_PITCH), .clip_x0 = I16(DRAW_CLIP), .clip_y0 = I16(DRAW_CLIP + 2),
                        .clip_x1 = I16(DRAW_CLIP + 4), .clip_y1 = I16(DRAW_CLIP + 6), .level = U8(g_draw_level)};
    return d;
}

static int32_t scaled(int32_t v) { return v * U8(g_draw_scale) / 100; }

/* Place the sprite's origin at (d->x, d->y) horizontally. */
static void place_x(struct drawing *d) {
    int32_t width = I16(d->sprite + SPRITE_WIDTH);
    if (d->flags & MIRROR) {
        d->x = d->x + 1 - I16(d->sprite + SPRITE_X);
        text_box_x(d->x - width, d->x);
    } else {
        d->x += I16(d->sprite + SPRITE_X);
        text_box_x(d->x, d->x + width);
    }
}

/* The same vertically, with the vertical scale. */
static void place_y(struct drawing *d) {
    int32_t offset = scaled(I16(d->sprite + SPRITE_Y)), height = scaled(I16(d->sprite + SPRITE_HEIGHT));
    if (d->flags & FLIP) {
        d->y -= offset;
        text_box_y(d->y - height, d->y + 1);
    } else {
        d->y += offset;
        text_box_y(d->y, d->y + height + 3);
    }
}

/* Mark the 32-pixel cells of a row from *x0 to *x1 as changed and start over with an empty range. */
static void mark_row(int32_t row, int32_t *x0, int32_t *x1) {
    if (row < 0 || row > 199) return;
    for (int32_t cell = row * 10 + (*x0 >> 5); cell <= row * 10 + (*x1 >> 5); cell++) {
        ICOUNT(4);
        cell_mark((uint32_t)cell);
    }
    *x0 = 320;
    *x1 = 0;
}

static void draw_plain_run(struct drawing *d, gptr dst, gptr src, uint32_t count) {
    if (!(d->flags & MIRROR)) {
        gmemcpy(dst, src, count);
        return;
    }
    ICOUNT(8 * count);
    for (uint32_t i = 0; i < count; i++) U8(dst + count - 1 - i) = U8(src + i);
}

/* Draw one run of pixels the way the drawing flags ask for. */
static void draw_run(struct drawing *d, gptr dst, gptr src, uint32_t count) {
    bool mirrored = d->flags & MIRROR;
    if (d->plain) draw_plain_run(d, dst, src, count);
    else if (d->flags & SHADOW) {
        if (!d->row_shown) return;
        if (d->level == 0xFF) remap_bytes(dst, 0, count);
        else remap_dithered(dst, count, d->level);
    }
    else if (d->flags & SHADE) (mirrored ? shade_dithered_reversed : shade_dithered)(d->level, count, src, dst);
    else if (d->flags & BLEND) (mirrored ? colors_blend_reversed : colors_blend)(dst, src, (int32_t)count);
    else if (d->flags & ADD) (mirrored ? mix_add_reversed : mix_add)(count, src, dst);
    else if (d->flags & SECOND) (mirrored ? second_colors_copy_reversed : second_colors_copy)(d->level, count, src, dst);
    else (mirrored ? copy_dithered_reversed : copy_dithered)(d->level, count, src, dst);
}

/* The work of drawing it, without its pixels: see sprite_draw_instead. What a blended pixel costs is counted where it is drawn,
   so it is, but then what was there comes back. */
static bool only_counting;
static void draw_or_count_run(struct drawing *d, gptr dst, gptr src, uint32_t count) {
    static uint8_t kept[SCREEN_PITCH];
    bool keep = only_counting && count <= sizeof kept;
    if (keep) memcpy(kept, mem + dst, count);
    draw_run(d, dst, src, count);
    if (keep) memcpy(mem + dst, kept, count);
}

static void draw_custom_run(struct drawing *d, gptr dst, gptr src, uint32_t count) {
    uint32_t fn = d->flags & MIRROR ? d->reversed : d->forward;
    if (fn == 0x5A158) remap_bytes(dst, src, count);
    else call_guest_at(fn, dst, src, count, ECX);
}

/* The screen row of row `n` of the sprite. */
static int32_t sprite_row(const struct drawing *d, int32_t n) {
    if (!d->plain) {
        if (U8(g_draw_scale) != 100) n = scaled(n);
        else if (d->flags & SHADOW) n >>= 2;
    }
    return d->flags & FLIP ? d->y - n : d->y + n;
}

/* Go through the sprite's data and draw every run of pixels inside the clip rectangle. The data
   is a list of 16-bit codes, operation in the low two bits, n above: 0 = go to column n,
   1 = n pixels follow, 2 = go to row n, 3 = end. */
static void draw_runs(struct drawing *d, void (*run)(struct drawing *, gptr, gptr, uint32_t)) {
    gptr data = U32(d->sprite + SPRITE_DATA);
    int32_t row = 0, column = 0, changed_x0 = 320, changed_x1 = 0, left = 0, right = 0;
    for (uint32_t at = 0; data && at < U16(d->sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at), n = code >> 2;
        at += 2;
        ICOUNT(18);
        if ((code & 3) == 3) break;
        if ((code & 3) == 0) {
            column = (int32_t)n;
        } else if ((code & 3) == 2) {
            ICOUNT(35);
            mark_row(row, &changed_x0, &changed_x1);
            row = sprite_row(d, (int32_t)n);
            if (d->flags & FLIP ? row < d->clip_y0 : row >= d->clip_y1) return;
            column = 0;
            d->row_shown = (n & 3) == 0;
        } else {
            gptr src = data + at;
            at += n;
            bool shown = row >= d->clip_y0 && row < d->clip_y1;
            ICOUNT(shown ? 55 : 12);
            if (!shown && !d->plain) continue;
            if (shown) {
                left = d->flags & MIRROR ? d->x - column - (int32_t)n : d->x + column;
                right = left + (int32_t)n;
                if (left < d->clip_x0) {
                    if (!(d->flags & MIRROR)) src += (uint32_t)(d->clip_x0 - left);
                    left = d->clip_x0;
                }
                if (right > d->clip_x1) {
                    if (d->flags & MIRROR) src += (uint32_t)(right - d->clip_x1);
                    right = d->clip_x1;
                }
                if (right > left) {
                    gptr at = d->pixels + (uint32_t)(row * d->pitch + left);
                    glow_before(at, (uint32_t)(right - left));
                    run(d, at, src, (uint32_t)(right - left));
                    glow_after(at, (uint32_t)(right - left));
                    if (dents_noted) dents_run(at, src, (uint32_t)(right - left), d->flags & MIRROR, d->flags & SHADE);
                    if (rain_sign_drawing) rain_sign_run(at, (uint32_t)(right - left));
                    if (element_drawing) element_run(at, src, (uint32_t)(right - left), d->flags & MIRROR);
                }
            }
            /* a plain sprite's hidden rows count the last visible run again, as in the original */
            if (left < changed_x0) changed_x0 = left < 0 ? 0 : left;
            if (right > changed_x1) changed_x1 = right >= 320 ? 319 : right;
        }
    }
    mark_row(row, &changed_x0, &changed_x1);
}

/* Draw a sprite with its runs of pixels handed to a guest function: `forward` or, for a mirrored
   sprite, `reversed`, called with the destination, the pixels and their number. */
void sprite_draw_with(gptr sprite, int32_t x, int32_t y, uint32_t forward, uint32_t reversed) {
    struct drawing d = drawing_begin(sprite, x, y);
    d.flags &= ~(uint32_t)SHADOW;
    d.forward = forward;
    d.reversed = reversed;
    ICOUNT(75);
    place_x(&d);
    place_y(&d);
    draw_runs(&d, draw_custom_run);
}

/* Variables with the drawing's limits, which only the assembly parts of the original use. */
static void note_limits(const struct drawing *d) {
    U32(0x90EFC) = (uint32_t)d->clip_x1;
    U32(0x90F00) = (uint32_t)d->clip_y1;
    U32(0x90EF4) = (uint32_t)d->clip_x0;
    U32(0x90EF8) = (uint32_t)d->clip_y0;
    U32(0x90F04) = (uint32_t)d->pitch;
}

/* The vertical place of a sprite that is only copied. */
static void place_y_plain(struct drawing *d) {
    int32_t height = I16(d->sprite + SPRITE_HEIGHT);
    d->plain = true;
    d->pitch = 320;
    if (d->flags & FLIP) {
        d->y -= I16(d->sprite + SPRITE_Y);
        text_box_y(d->y - height, d->y + 1);
    } else {
        d->y += I16(d->sprite + SPRITE_Y);
        text_box_y(d->y, d->y + height + 1);
    }
}

/* Draw a sprite at (x, y) as g_draw_flags says. The box it covers is left in g_text_box. */
void sprite_draw(gptr sprite, int32_t x, int32_t y) {
    ICOUNT(116);
    if (!U16(sprite + SPRITE_WIDTH)) return;
    struct drawing d = drawing_begin(sprite, x, y);
    note_limits(&d);
    if (d.flags & REMAP_MASK) {
        U32(g_remap_table) = REMAP_TABLES + ((d.flags & REMAP_MASK) >> 5) * 256;
        sprite_draw_with(sprite, x, y, 0x5A158 /* remap_bytes */, 0x5A158);
        U32(g_remap_table) = REMAP_SHADOW;
        return;
    }
    place_x(&d);
    if (!(d.flags & ~(uint32_t)(MIRROR | FLIP)) && d.level == 0xFF && U8(g_draw_scale_x) == 100 && U8(g_draw_scale) == 100) {
        place_y_plain(&d);
    } else if (d.flags & SHADOW) {
        int32_t quarter = I16(sprite + SPRITE_HEIGHT) >> 2, shown = scaled(quarter);
        if (d.flags & FLIP) {
            d.y += shown - quarter;
            text_box_y(d.y - shown, d.y + 1);
        } else {
            d.y += quarter - shown;
            text_box_y(d.y, d.y + shown + 1);
        }
    } else {
        place_y(&d);
    }
    draw_runs(&d, draw_or_count_run);
}

/* Draw a sprite without any effects but mirroring. */
void sprite_draw_plain(gptr sprite, int32_t x, int32_t y) {
    struct drawing d = drawing_begin(sprite, x, y);
    ICOUNT(60);
    note_limits(&d);
    place_x(&d);
    place_y_plain(&d);
    draw_runs(&d, draw_or_count_run);
}

/* A row's height above the ground is quartered for a shadow. */
static int32_t shadow_row(int32_t y) { return GROUND_Y - ((GROUND_Y - y) >> 2); }

/* Draw the shadow a sprite at (x, y) casts on the ground. With the shadow option at its highest
   (3) the shadow is soft: pixels are counted per column over four rows and each count darkens
   its pixel further. Otherwise every fourth row darkens the screen by the remap table. */
void sprite_draw_shadow(gptr sprite, int32_t x, int32_t y) {
    struct drawing d = drawing_begin(sprite, x, y);
    bool soft = ((U16(g_options) >> 2) & 3) == 3, mirrored = d.flags & MIRROR, flipped = d.flags & FLIP;
    int32_t width = I16(sprite + SPRITE_WIDTH), height = I16(sprite + SPRITE_HEIGHT);
    ICOUNT(110);
    if (mirrored) {
        d.x -= I16(sprite + SPRITE_X);
        text_box_x(d.x - width - (soft ? 0 : 1), d.x);
    } else {
        d.x += I16(sprite + SPRITE_X);
        text_box_x(d.x - (soft ? 0 : 1), d.x + width);
    }

    gptr counts = g_message_buffer, box = 0;    /* the message buffer holds the counts of a row */
    uint32_t box_size = 0;
    if (soft) {
        int32_t from = I32(g_text_box), to = I32(g_text_box + 4);
        from = from < 0 ? 0 : from > 320 ? 320 : from;
        to = to < 0 ? 0 : to > 320 ? 320 : to;
        box = counts + (uint32_t)from;
        box_size = (uint32_t)(to - from);
        memset(mem + box, 0, box_size);
    }

    gptr data = U32(sprite + SPRITE_DATA);
    int32_t row = 0, column = 0, first = 320, last = 0;
    for (uint16_t at = 0; data && at < U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at);
        int32_t n = (int32_t)(code >> 2);
        at += 2;
        ICOUNT(25);
        if ((code & 3) == 0) {
            column = n;
        } else if ((code & 3) == 1) {
            at += (uint16_t)n;
            if (row < d.clip_y0 || row >= d.clip_y1) continue;
            ICOUNT(40);
            int32_t left = mirrored ? d.x - column - n : d.x + column, right = left + n;
            if (left < d.clip_x0) left = d.clip_x0;
            if (right > d.clip_x1) right = d.clip_x1;
            if (right <= left) continue;
            if (soft) {
                ICOUNT(6 * (right - left));
                for (int32_t i = left; i < right; i++) U8(counts + (uint32_t)i)++;
                if (left < first) first = left;
                if (right > last) last = right;
            } else if (d.row_shown) {
                gptr p = d.pixels + (uint32_t)(row * d.pitch + left);
                uint32_t dither = p;
                ICOUNT((d.level == 0xFF ? 11 : 20) * (right - left));
                for (int32_t i = left; i < right; i++, p++, dither += 0x6B)
                    if (d.level == 0xFF || (dither & 0xFF) <= d.level) U8(p) = U8(U32(g_remap_table) + U8(p));
            }
        } else if ((code & 3) == 2) {
            ICOUNT(25);
            row = shadow_row(flipped ? y - n : y + n);
            if (flipped ? row < d.clip_y0 : row >= d.clip_y1) return;
            d.row_shown = ((y + n) & 3) == 0;
            if (soft && d.row_shown && last) {
                ICOUNT(24);
                blend_dithered(d.level, (uint32_t)(last - first), counts + (uint32_t)first,
                               d.pixels + (uint32_t)(row * 320 + first));
                memset(mem + box, 0, box_size);
                first = 320;
                last = 0;
            }
            column = 0;
        }
    }
    if (flipped) text_box_y(shadow_row(y - height), shadow_row(y) + 1);
    else text_box_y(shadow_row(y), shadow_row(y + height) + 1);
    dirty_mark(I32(g_text_box + 12), I32(g_text_box + 4), I32(g_text_box + 8), I32(g_text_box));
}

/* What the entries show, for the smooth slow motion (glide.c). */
static struct { uint16_t thing, pose_flags; bool new, left_behind; gptr instead, pose; } things[DRAW_ENTRIES];

void draw_list_thing(int32_t entry, uint32_t thing, bool new) {
    if (entry <= 0 || entry >= DRAW_ENTRIES) return;
    things[entry].thing = (uint16_t)thing;
    things[entry].new = new;
}

/* Show another sprite, one of our own, in place of an entry's; 0 = none. For the fight nothing changes: the entry keeps its
   sprite, and takes as long as if that one were drawn. */
void draw_list_instead(int32_t entry, gptr sprite) {
    if (entry > 0 && entry < DRAW_ENTRIES) things[entry].instead = sprite;
}

/* Show another pose of a robot in the window, but only there, as the game looks for robots in its frame: see poses.c. It can be mirrored or upside
   down when the game's own isn't, so it has g_draw_flags of its own. */
void draw_list_pose(int32_t entry, gptr sprite, uint32_t flags) {
    if (entry > 0 && entry < DRAW_ENTRIES) things[entry].pose = sprite, things[entry].pose_flags = (uint16_t)flags;
}

/* It is a shadow that a robot has left behind. */
void draw_list_left_behind(int32_t entry) {
    if (entry > 0 && entry < DRAW_ENTRIES) things[entry].left_behind = true;
}

/* Draw it, or its shadow, as a part for the window, and take it out of the frame again. */
static void pose_draw(gptr pose, void (*draw)(gptr, int32_t, int32_t), int32_t x, int32_t y, uint32_t thing, bool shadow, bool in_front) {
    cost_free_begin();
    glide_part_begin();
    dents_pose_begin();
    glow_pose_begin();
    if (!shadow) glow_sprite_begin(pose, thing, !(U16(g_draw_flags) & (SHADOW | REMAP_MASK))), dents_sprite_begin(pose, thing), element_part_begin(thing, true, x, y);
    draw(pose, x, y);
    element_part_end();
    if (!shadow && painted_is(pose, thing, U16(g_draw_flags))) painted_hide_begin(pose, x, y, U16(g_draw_flags));
    dents_sprite_end();
    glow_sprite_end();
    glide_part_end(thing, shadow, in_front);
    painted_hide_end();
    glide_part_undo();
    glow_pose_end();
    dents_pose_end();
    cost_free_end();
}

/* A robot has just been drawn: in slow motion the window also needs what of it is outside of the frame (glide_edge_begin). */
static void robot_beyond_edges(gptr sprite, int32_t x, int32_t y, uint32_t thing, bool in_front) {
    uint8_t box[16];
    int32_t dx, dy;
    memcpy(box, mem + g_text_box, sizeof box);
    cost_free_begin();
    for (int edge = 0; edge < GLIDE_EDGES; edge++) {
        if (!glide_edge_begin(edge, &dx, &dy)) continue;
        dents_pose_begin();
        glow_pose_begin();
        glow_sprite_begin(sprite, thing, !(U16(g_draw_flags) & (SHADOW | REMAP_MASK)));
        dents_sprite_begin(sprite, thing);
        sprite_draw(sprite, x + dx, y + dy);
        dents_sprite_end();
        glow_sprite_end();
        if (painted_is(sprite, thing, U16(g_draw_flags))) painted_hide_begin(sprite, x + dx, y + dy, U16(g_draw_flags));
        glide_edge_end(edge, thing, in_front);
        painted_hide_end();
        glow_pose_end();
        dents_pose_end();
        memcpy(mem + g_text_box, box, sizeof box);
    }
    cost_free_end();
}

/* The shadows that robots leave behind are in the game's frame, but the window shows others (trail.c): how a pixel looks with one, and
   without. */
static struct { bool there; uint8_t with, without; } behind[SCREEN_PITCH * 200];
static bool any_behind;

static void left_behind_draw(gptr sprite, int32_t x, int32_t y) {
    static uint8_t before[sizeof behind / sizeof *behind];
    const uint8_t *frame = mem + U32(g_frame_buffer);
    if (!any_behind) memset(behind, 0, sizeof behind);
    any_behind = true;
    memcpy(before, frame, sizeof before);
    sprite_draw(sprite, x, y);
    for (uint32_t i = 0; i < sizeof before; i++) {
        if (frame[i] == before[i]) continue;
        if (!behind[i].there || behind[i].with != before[i]) behind[i].there = true, behind[i].without = before[i];
        behind[i].with = frame[i];
    }
}

/* A shadow on the ground, or that of the `pose` that the window shows instead. What it makes of the colours below it becomes a part, so
   it is drawn for the window without what is left behind there, and then for the game. */
static void shadow_draw_apart(gptr sprite, int32_t y, gptr pose, int32_t pose_y, uint16_t pose_flags, int32_t x, uint32_t thing, bool in_front) {
    static uint8_t kept[sizeof behind / sizeof *behind], shaded[sizeof kept];
    uint8_t *frame = mem + U32(g_frame_buffer);
    const uint16_t flags = U16(g_draw_flags);
    memcpy(kept, frame, sizeof kept);
    for (uint32_t i = 0; i < sizeof kept; i++)
        if (behind[i].there && frame[i] == behind[i].with) frame[i] = behind[i].without;
    cost_free_begin();
    glide_part_begin();
    if (pose) U16(g_draw_flags) = pose_flags;
    sprite_draw_shadow(pose ? pose : sprite, x, pose ? pose_y : y);
    U16(g_draw_flags) = flags;
    glide_part_end(thing, true, in_front);
    cost_free_end();
    memcpy(shaded, frame, sizeof shaded);
    memcpy(frame, kept, sizeof kept);
    sprite_draw_shadow(sprite, x, y);
    for (uint32_t i = 0; i < sizeof kept; i++)
        if (frame[i] != kept[i] && behind[i].there && behind[i].with == kept[i]) behind[i].with = frame[i], behind[i].without = shaded[i];
}

static void sprite_draw_instead(gptr sprite, gptr other, int32_t x, int32_t y) {
    cost_free_begin();
    sprite_draw(other, x, y);
    cost_free_end();
    only_counting = true;
    sprite_draw(sprite, x, y);
    only_counting = false;
}

/* Draw the frame's sprites and texts in order. `before_robots` (a guest function, or 0) is
   called before entry 15, where the robots and what goes in front of them start. */
void draw_list_draw(gptr table, uint32_t before_robots) {
    enum { TEXT = 0x20, ADDS_LIGHT = 0x02, CASTS_SHADOW = 0x10, PARTICLES_FROM = 29 };
    ICOUNT(13 + 13 * DRAW_ENTRIES);
    U8(g_mix_mode) = 0;
    bool smooth = drawing_fight && particles_smooth();
    glow_frame_begin(drawing_fight);
    dents_frame_begin(drawing_fight);
    if (smooth) particles_drawing_begin();
    any_behind = false;
    for (int32_t i = 0; i < DRAW_ENTRIES; i++) {
        gptr e = DE(i), sprite;
        if (i == 15 && smooth) glide_trail_here();
        if (i == 15 && before_robots) {
            if (smooth) glide_part_begin();
            glow_cover_begin();
            call_guest_at(before_robots, EAX, EDX, EBX, ECX);
            glow_cover_end();
            glide_status(true);
            if (smooth) glide_part_end(0, false, false);
            glide_status(false);
        }
        if (i == GATES_FROM && gates_there) gates_behind();
        if (champion_there) champion_entry(i);
        if (!(sprite = U32(e + DRAW_SPRITE))) continue;
        bool particle = drawing_fight && is_particle(sprite);
        bool robot = things[i].thing >= GLIDE_ROBOT && things[i].thing < GLIDE_ANIMATION;
        bool shot = smooth && !(U8(e + DRAW_MODE + 1) & TEXT) && shot_is(sprite);     /* the window draws it itself */
        bool in_front = smooth && !shot && (i >= PARTICLES_FROM || robot);        /* of where sparks and scrap would be themselves */
        if (particle) cost_free_begin();
        ICOUNT(55);
        for (uint32_t k = 0; k < 5; k++) U8(g_draw_scale_x + k) = U8(e + DRAW_C52 + k);
        uint16_t mode = U16(e + DRAW_MODE);
        uint8_t kind = U8(e + DRAW_MODE + 1);
        int32_t x = I32(e + DRAW_X), y = I32(e + DRAW_Y);
        if (mode == 0xFF) {
            /* nothing to draw */
        } else if (kind & TEXT) {               /* `sprite` is a string: bright with an outline */
            if (!(U8(U32(g_font) + 0x1C) & 2)) {
                if (in_front) particles_front_begin();
                if (smooth) glide_part_begin();
                glow_cover_begin();
                font_draw_text(U32(g_font), sprite, x, y + 1, 0xF8, 0xFF);
                font_draw_text(U32(g_font), sprite, x + 1, y, 0xF8, 0xFF);
                font_draw_text(U32(g_font), sprite, x, y, 0xE7, 0xFF);
                glow_cover_end();
                U32(g_text_box + 4)++;
                U32(g_text_box + 12)++;
                glide_status(true);
                if (smooth) glide_part_end(things[i].thing, false, in_front);
                glide_status(false);
                if (in_front) particles_front_end(robot);
            }
        } else {
            gptr pose = smooth && glide_takes_apart() ? things[i].pose : 0;
            bool left_behind = things[i].left_behind && smooth && glide_takes_apart();
            const uint16_t pose_mode = things[i].pose_flags;
            U16(g_draw_flags) = mode;
            if ((U8(e + DRAW_EXTRA + 1) & CASTS_SHADOW) && y <= GROUND_Y) {
                gptr pose_shown = pose;                 /* what comes now is about its shadow, */
                if (pose && robot) pose = chains_with_shadow(things[i].thing - GLIDE_ROBOT, pose);
                int32_t offset = I16(sprite + SPRITE_Y), own = pose ? I16(pose + SPRITE_Y) : 0, ground = GROUND_Y + I32(e + 0x10) - 12;
                int32_t shadow_y = ground + (mode & FLIP ? -offset : offset), pose_y = ground + (pose_mode & FLIP ? -own : own);
                if (pose && !any_behind) U16(g_draw_flags) = pose_mode, pose_draw(pose, sprite_draw_shadow, x, pose_y, things[i].thing, true, in_front), U16(g_draw_flags) = mode;
                if (smooth && !pose && !any_behind) glide_part_begin();
                if (shot) shot_part_begin();
                if (smooth && !shot) shadows_part_begin(things[i].thing);
                if (any_behind) shadow_draw_apart(sprite, shadow_y, pose, pose_y, pose_mode, x, things[i].thing, in_front);
                else sprite_draw_shadow(sprite, x, shadow_y);
                if (smooth && !shot) shadows_part_end(things[i].thing, GROUND_Y - y);
                if (smooth && !pose && !any_behind) glide_part_end(things[i].thing, true, in_front);
                if (shot) shot_part_end(sprite, things[i].thing, true);
                pose = pose_shown;                      /* and then about itself */
                U16(g_draw_flags) = U16(e + DRAW_MODE);
                U32(e + 0x40) = U32(g_text_box + 8);
                U32(e + 0x44) = U32(g_text_box + 12);
            }
            const uint32_t steps = pose && robot ? poses_steps(things[i].thing - GLIDE_ROBOT) : 1;
            if (pose) U16(g_draw_flags) = pose_mode;
            for (uint32_t k = 0; k < steps && pose; k++) {              /* one after the other while this frame is shown */
                gptr then = k ? poses_later(things[i].thing - GLIDE_ROBOT, k) : pose;
                if (steps > 1) glide_step(k, steps);
                pose_draw(then ? then : pose, sprite_draw, x, y, things[i].thing, false, in_front);
            }
            if (pose) glide_step(0, 0), U16(g_draw_flags) = mode;
            if (in_front) particles_front_begin();      /* not for its shadow */
            if (smooth && !pose && !left_behind) glide_part_begin();
            if (smooth) mirrors_part_begin(), pearl_part_begin(sprite), shine_part_begin(things[i].thing);
            if (shot) shot_part_begin();
            gptr seen = smooth && things[i].instead ? things[i].instead : sprite;
            bool paint = ((smooth && !shot) || painted_choice()) && painted_is(seen, things[i].thing, mode);
            if (paint) painted_part_begin(seen, x, y, mode);
            glow_sprite_begin(sprite, things[i].thing, !(mode & (SHADOW | REMAP_MASK)));
            dents_sprite_begin(sprite, things[i].thing);
            if (smooth) element_part_begin(things[i].thing, false, x, y), rain_sign_begin(things[i].thing);
            if (smooth && things[i].instead) sprite_draw_instead(sprite, things[i].instead, x, y);
            else if (left_behind) left_behind_draw(sprite, x, y);
            else sprite_draw(sprite, x, y);
            rain_sign_end();
            element_part_end();
            dents_sprite_end();
            glow_sprite_end();
            if (paint) painted_part_end(seen, pose ? pose : seen, painted_choice() ? (uint32_t)i : things[i].thing, x, y, mode, U8(e + DRAW_C52 + 2));
            if (smooth && !pose && !left_behind) glide_part_end(things[i].thing, false, in_front);
            painted_hide_end();
            if (smooth) pearl_part_end(things[i].thing, U8(e + DRAW_C52 + 2)), shine_part_end(things[i].thing);
            if (shot) shot_part_end(sprite, things[i].thing, false);
            else if (smooth) mirrors_part_end(things[i].thing);
            if (in_front) particles_front_end(robot);
            if (pose) U16(g_draw_flags) = pose_mode;
            if (smooth && robot) robot_beyond_edges(pose ? pose : sprite, x, y, things[i].thing, in_front);
            U16(g_draw_flags) = mode;
            if (kind & ADDS_LIGHT) U8(g_mix_mode) = 1;
        }
        if (kind & TEXT) dirty_mark(I32(g_text_box + 12), I32(g_text_box + 4), I32(g_text_box + 8), I32(g_text_box));
        if (smooth && mode != 0xFF) glide_note(things[i].thing, x, y, things[i].new);
        gmemcpy(e + 0x20, g_text_box, 16);
        if (particle) cost_free_end();
    }
    if (smooth) particles_frame_end();
    glow_frame_end();
    dents_frame_end();
    memset(things, 0, sizeof things);
}

/* sprite_draw_with for callers that pass its last argument on. */
void sprite_draw_with2(gptr sprite, int32_t x, int32_t y, uint32_t forward, uint32_t reversed) {
    ICOUNT(6);
    sprite_draw_with(sprite, x, y, forward, reversed);
}

/* ---- making sprites, and drawing them smaller ------------------------------------------------ */

enum { CODE_COLUMN = 0, CODE_PIXELS = 1, CODE_ROW = 2, CODE_END = 3 };

/* Write a code at `size` bytes into the sprite's data, if there is any yet; returns the size after it. */
static uint32_t put_code(gptr data, uint32_t size, uint32_t code, uint32_t n) {
    ICOUNT(24);
    if (data) U16(data + (uint16_t)size) = (uint16_t)(n << 2 | code);
    return size + 2;
}

static uint32_t put_pixels(gptr data, uint32_t size, const uint8_t *pixels, uint32_t count) {
    size = put_code(data, size, CODE_PIXELS, count);
    ICOUNT(24);
    if (data) memcpy(mem + data + (uint16_t)size, pixels, count);
    return size + count;
}

static bool see_through(uint8_t color) { return color == 0 || color == 0xFF; }

/* Turn a part of the frame buffer into sprite data (see draw_runs) in the block that `slot` points to;
   colours 0 and 0xFF are left out. Returns its size; with no block that is all it does. As in the
   original this takes one row and one column more than asked for. */
uint32_t sprite_encode(gptr slot, int32_t x_arg, int32_t y_arg, int32_t width_arg, int32_t height_arg) {
    ICOUNT(40);
    int32_t x = (int16_t)x_arg, y = (int16_t)y_arg, width = (int16_t)width_arg, height = (int16_t)height_arg;
    uint32_t size = 0;
    uint8_t line[2 * SCREEN_PITCH] = {0};               /* nothing beyond the right edge */
    if (width >= (int32_t)sizeof line) width = sizeof line - 1;
    for (int32_t row = 0; row <= height; row++) {
        memcpy(line, mem + U32(g_frame_buffer) + (uint32_t)((y + row) * SCREEN_PITCH + x), SCREEN_PITCH);
        bool empty = true;
        ICOUNT(34 + 11 * (width + 1));
        for (int32_t column = 0; column <= width; column++) empty = empty && see_through(line[column]);
        if (empty) continue;
        ICOUNT(17 * (width + 1));
        gptr data = U32(slot);
        size = put_code(data, size, CODE_ROW, (uint32_t)row);
        int32_t run = 0, skipped = 0, column;
        for (column = 0; column <= width; column++) {
            if (see_through(line[column])) {
                skipped++;
                if (run) size = put_pixels(data, size, line + column - run, (uint32_t)run);
                run = 0;
            } else {
                run++;
                if (skipped) size = put_code(data, size, CODE_COLUMN, (uint32_t)column);
                skipped = 0;
            }
        }
        if (run) size = put_pixels(data, size, line + column - run, (uint32_t)run);
    }
    return put_code(U32(slot), size, CODE_END, 1);
}

/* Write pixels as sprite data into the block `data`, 0 = nothing there. Returns its size; without a block that is all it does. */
static uint32_t pixels_encode(gptr data, const uint8_t *pixels, int32_t pitch, int32_t width, int32_t height) {
    uint32_t size = 0;
    for (int32_t row = 0; row < height; row++) {
        const uint8_t *line = pixels + row * pitch;
        bool empty = true;
        for (int32_t from = 0, to; from < width; from = to) {
            for (to = from + 1; to < width && !line[to] == !line[from]; to++);
            if (!line[from]) continue;
            if (empty) size = put_code(data, size, CODE_ROW, (uint32_t)row);
            empty = false;
            size = put_code(data, size, CODE_COLUMN, (uint32_t)from);
            size = put_pixels(data, size, line + from, (uint32_t)(to - from));
        }
    }
    return put_code(data, size, CODE_END, 1);
}

/* Give a sprite a picture that our own code has made: rows of `pitch` colours, 0 = nothing there. Its left upper corner is
   at (x, y). */
void sprite_from_pixels(gptr sprite, const uint8_t *pixels, int32_t pitch, int32_t x, int32_t y, int32_t width, int32_t height) {
    uint32_t size = pixels_encode(0, pixels, pitch, width, height);
    gptr data = mem_alloc(size);
    if (!data) return;                                  /* it keeps the one it has */
    pixels_encode(data, pixels, pitch, width, height);
    sprite_init(sprite_free(sprite));
    U32(sprite + SPRITE_DATA) = data;
    U16(sprite + SPRITE_SIZE) = (uint16_t)size;
    U16(sprite + SPRITE_X) = (uint16_t)x;
    U16(sprite + SPRITE_Y) = (uint16_t)y;
    U16(sprite + SPRITE_WIDTH) = (uint16_t)width;
    U16(sprite + SPRITE_HEIGHT) = (uint16_t)height;
}

/* Give `sprite`, whose data has a block of `room` bytes of its own, the picture of another one with some more pixels over it, as above.
   Returns false if it doesn't fit. */
bool sprite_with_picture(gptr sprite, uint32_t room, gptr other, const uint8_t *pixels, int32_t pitch, int32_t x, int32_t y, int32_t width, int32_t height) {
    enum { MOST = 1 << 16 };
    static uint8_t both[MOST];
    gptr data = U32(other + SPRITE_DATA);
    int32_t column = 0, row = 0;
    if (width * height > MOST) return false;
    memset(both, 0, (size_t)(width * height));
    for (uint32_t at = 0; data && at + 2 <= U16(other + SPRITE_SIZE);) {
        uint32_t code = U16(data + at) & 3, n = U16(data + at) >> 2;
        at += 2;
        if (code == CODE_END) break;
        if (code == CODE_COLUMN) column = (int32_t)n;
        if (code == CODE_ROW) row = (int32_t)n, column = 0;
        if (code != CODE_PIXELS) continue;
        for (uint32_t i = 0; i < n; i++) {
            int32_t u = I16(other + SPRITE_X) - x + column + (int32_t)i, v = I16(other + SPRITE_Y) - y + row;
            if (u >= 0 && v >= 0 && u < width && v < height) both[v * width + u] = U8(data + at + i);
        }
        at += n;
    }
    for (int32_t i = 0; i < width * height; i++)
        if (pixels[i / width * pitch + i % width]) both[i] = pixels[i / width * pitch + i % width];
    uint32_t size = pixels_encode(0, both, width, width, height);
    if (size > room) return false;
    pixels_encode(U32(sprite + SPRITE_DATA), both, width, width, height);
    U16(sprite + SPRITE_SIZE) = (uint16_t)size;
    U16(sprite + SPRITE_X) = (uint16_t)x;
    U16(sprite + SPRITE_Y) = (uint16_t)y;
    U16(sprite + SPRITE_WIDTH) = (uint16_t)width;
    U16(sprite + SPRITE_HEIGHT) = (uint16_t)height;
    return true;
}

/* Read a sprite drawn at (x, y) as it is on the screen, 0 = nothing there. */
void sprite_to_pixels(gptr sprite, int32_t x, int32_t y, uint8_t colors[200][SCREEN_PITCH]) {
    gptr data = U32(sprite + SPRITE_DATA);
    int32_t column = 0, row = 0;
    x += I16(sprite + SPRITE_X), y += I16(sprite + SPRITE_Y);
    memset(colors, 0, 200 * SCREEN_PITCH);
    for (uint32_t at = 0; at + 2 <= U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at) & 3, n = U16(data + at) >> 2;
        at += 2;
        if (code == CODE_END) break;
        if (code == CODE_COLUMN) column = (int32_t)n;
        if (code == CODE_ROW) row = (int32_t)n, column = 0;
        if (code != CODE_PIXELS) continue;
        for (uint32_t i = 0; i < n; i++) {
            int32_t u = x + column + (int32_t)i, v = y + row;
            if (u >= 0 && v >= 0 && u < SCREEN_PITCH && v < 200) colors[v][u] = U8(data + at + i);
        }
        at += n;
    }
}

/* Make a sprite of what a part of the screen shows, cut down to its edges; `x` and `y` of the sprite are
   where it was in that part. An empty part gives an empty sprite. */
void sprite_grab(gptr sprite, int32_t x, int32_t y, int32_t width, int32_t height) {
    ICOUNT(60);
    int32_t left = 5000, right = 0, top = 5000, bottom = 0;
    bool empty = true;
    if (U32(sprite + SPRITE_DATA)) call_guest(w_free, U32(sprite + SPRITE_DATA), 0, 0, 0);
    U32(sprite + SPRITE_DATA) = 0;
    for (int16_t column = 0; column < width; column++) {
        ICOUNT(7);
        for (int16_t row = 0; row < height; row++) {
            ICOUNT(18);
            if (!screen_get_pixel(g_screen, (uint32_t)(x + column), (uint32_t)(y + row))) continue;
            ICOUNT(18);
            if (screen_get_pixel(g_screen, (uint32_t)(x + column), (uint32_t)(y + row)) == 0xFF) continue;
            empty = false;
            if (column > right) right = column;
            if (column < left) left = column;
            if (row > bottom) bottom = row;
            if (row < top) top = row;
        }
    }
    U16(sprite + SPRITE_WIDTH) = (uint16_t)(right - left + 1);
    U16(sprite + SPRITE_HEIGHT) = (uint16_t)(bottom - top + 1);
    if (empty) return;
    ICOUNT(42);
    int32_t shown_width = I16(sprite + SPRITE_WIDTH), shown_height = I16(sprite + SPRITE_HEIGHT);
    U16(sprite + SPRITE_SIZE) = (uint16_t)sprite_encode(sprite, x + left, y + top, shown_width, shown_height);
    U32(sprite + SPRITE_DATA) = mem_alloc(U16(sprite + SPRITE_SIZE));
    if (!U32(sprite + SPRITE_DATA)) {
        fatal_error(0x80F0C /* "RAN OUT OF MEMORY!!!!!!!!!!!!" */, 0x1A6, 0x80F00 /* "objover.cpp" */);
        return;
    }
    sprite_encode(sprite, x + left, y + top, shown_width, shown_height);
    U16(sprite + SPRITE_X) = (uint16_t)left;
    U16(sprite + SPRITE_Y) = (uint16_t)top;
}

/* The pixels of a sprite that fall on the same column of the smaller one, added up. */
#define REDUCED_WIDTH 200
struct color_sum { int16_t r, g, b, count; };

/* The nearest palette colour, of those for the arena and the pilots' photos. */
static uint32_t photo_color(int32_t r, int32_t g, int32_t b) {
    enum { FIRST = 0xA0, LAST = 0xF5 };
    ICOUNT(43 * (LAST - FIRST + 1));
    uint32_t best = 0;
    int32_t distance = 1000;
    for (uint32_t color = FIRST; color <= LAST; color++) {
        gptr p = g_robot_palette + 3 * color;
        int32_t d = abs(U8(p) - r) + abs(U8(p + 1) - g) + abs(U8(p + 2) - b);
        if (d < distance) distance = d, best = color;
    }
    return best;
}

/* Draw a sprite reduced to a percentage of its size, with the colours of the pixels that become one mixed.
   As in the original each row is drawn where the next one begins, and the last one isn't drawn. */
void sprite_draw_reduced(gptr sprite, int32_t x, int32_t y, uint32_t percent_x, uint32_t percent_y) {
    struct drawing d = drawing_begin(sprite, x, y);
    struct color_sum sums[REDUCED_WIDTH] = {0};
    ICOUNT(90 + 4 * 120);
    place_x(&d);
    if (d.flags & FLIP) {
        d.y -= I16(sprite + SPRITE_Y);
        text_box_y(d.y - I16(sprite + SPRITE_HEIGHT), d.y + 1);
    } else {
        d.y += I16(sprite + SPRITE_Y);
        text_box_y(d.y, d.y + I16(sprite + SPRITE_HEIGHT) + 1);
    }
    gptr data = U32(sprite + SPRITE_DATA);
    if (!data) return;
    int32_t row = 0, column = 0, reduced_row = 0, summed_row = -100;
    int16_t first = SCREEN_PITCH, last = 0;             /* of the reduced columns */
    for (uint16_t at = 0; at < U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at), n = code >> 2;
        at += 2;
        ICOUNT(24);
        if ((code & 3) == CODE_COLUMN) {
            column = (int32_t)n;
        } else if ((code & 3) == CODE_PIXELS) {
            gptr pixels = data + at;
            at += (uint16_t)n;
            if (row < d.clip_y0 || row >= d.clip_y1) continue;
            ICOUNT(35);
            int32_t from = (int16_t)(d.x + column), to = (int16_t)(d.x + column + (int32_t)n);
            if (from < d.clip_x0) from = d.clip_x0;     /* it still starts with the first pixel, as in the original */
            if (to > d.clip_x1) to = d.clip_x1;
            for (int32_t i = from; i < to; i++) {
                ICOUNT(58);
                gptr color = g_robot_palette + 3u * U8(pixels + (uint32_t)(i - from));
                int16_t reduced = (int16_t)((uint32_t)(i - d.x) * percent_x / 100);
                if (reduced >= 0 && reduced < REDUCED_WIDTH) {
                    struct color_sum *s = &sums[reduced];
                    s->r = (int16_t)(s->r + U8(color));
                    s->g = (int16_t)(s->g + U8(color + 1));
                    s->b = (int16_t)(s->b + U8(color + 2));
                    s->count++;
                }
                if (reduced > last) last = reduced;
                if (reduced < first) first = reduced;
            }
        } else if ((code & 3) == CODE_ROW) {
            ICOUNT(40);
            row = (int16_t)(d.flags & FLIP ? d.y - (int32_t)n : d.y + (int32_t)n);
            reduced_row = (int16_t)((uint32_t)row * percent_y / 100);
            column = 0;
            if (summed_row == -100) summed_row = reduced_row;
            if (reduced_row == summed_row && reduced_row) continue;
            for (int32_t i = first; i <= last && reduced_row >= d.clip_y0 && reduced_row < d.clip_y1; i++) {
                ICOUNT(9);
                if (i < 0 || i >= REDUCED_WIDTH || !sums[i].count) continue;
                ICOUNT(45);
                struct color_sum s = sums[i];
                uint32_t color = photo_color(s.r / s.count, s.g / s.count, s.b / s.count);
                U8(U32(g_frame_buffer) + (uint32_t)(reduced_row * SCREEN_PITCH + (d.flags & MIRROR ? d.x - i : d.x + i))) = (uint8_t)color;
            }
            ICOUNT(22 + 4 * 120);
            memset(sums, 0, sizeof sums);
            summed_row = reduced_row;
            last = 0;
            first = SCREEN_PITCH;
        }
    }
}
