/* Sprite records and RLE sprite data, rewritten from the recompiled code.
 *
 * Sprite data is a sequence of 16-bit tokens: the low two bits are the operation and the rest
 * a count. Operation 1 is followed by `count` raw pixel bytes. */
#include "guest.h"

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
    int32_t kind = (int8_t)kind_arg;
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

/* ---- drawing sprites ---------------------------------------------------------------------- */

#define DRAW_SURFACE 0x8E48Cu           /* gptr: pixels drawn into */
#define DRAW_PITCH 0x8E498u             /* int16: bytes per row */
#define DRAW_CLIP 0x8E49Cu              /* int16 x0, y0, x1, y1 */
#define DRAW_SCALE_X 0x8E4C4u           /* percent; only 100 is supported, others take the slow path */
#define DRAW_LEVEL 0x8E4C6u             /* opacity: 0xFF solid, less = dithered */
#define REMAP_TABLES 0x8BF7Bu           /* 256 bytes each, numbered from 1 */
#define REMAP_SHADOW 0x8C37Bu           /* the table g_remap_table normally points to */
#define GROUND_Y 190                    /* shadows are flattened towards this row */

/* g_draw_flags */
enum { MIRROR = 0x001, FLIP = 0x004, SHADOW = 0x010, REMAP_MASK = 0x0E0,
       BLEND = 0x100, ADD = 0x200, SHADE = 0x400, DIGITS = 0x800 };

struct drawing {
    gptr sprite, pixels;
    uint32_t flags;
    int32_t x, y;                       /* the sprite's origin corner on the screen */
    int32_t pitch, clip_x0, clip_y0, clip_x1, clip_y1;
    uint32_t level;
    bool plain;                         /* unscaled, solid: copy the pixels */
    bool row_shown;                     /* shadows show one source row in four */
    uint32_t forward, reversed;         /* guest functions that draw a run (sprite_draw_with) */
};

static void text_box_x(int32_t left, int32_t right) { U32(g_text_box) = (uint32_t)left, U32(g_text_box + 4) = (uint32_t)right; }
static void text_box_y(int32_t top, int32_t bottom) { U32(g_text_box + 8) = (uint32_t)top, U32(g_text_box + 12) = (uint32_t)bottom; }

static struct drawing drawing_begin(gptr sprite, int32_t x, int32_t y) {
    struct drawing d = {.sprite = sprite, .pixels = U32(DRAW_SURFACE), .flags = U16(g_draw_flags), .x = x, .y = y,
                        .pitch = I16(DRAW_PITCH), .clip_x0 = I16(DRAW_CLIP), .clip_y0 = I16(DRAW_CLIP + 2),
                        .clip_x1 = I16(DRAW_CLIP + 4), .clip_y1 = I16(DRAW_CLIP + 6), .level = U8(DRAW_LEVEL)};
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
        U8(g_dirty_cells + (uint32_t)cell) = 2;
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
    else if (d->flags & DIGITS) (mirrored ? digits_to_ascii_reversed : digits_to_ascii)(d->level, count, src, dst);
    else (mirrored ? copy_dithered_reversed : copy_dithered)(d->level, count, src, dst);
}

static void draw_custom_run(struct drawing *d, gptr dst, gptr src, uint32_t count) {
    uint32_t fn = d->flags & MIRROR ? d->reversed : d->forward;
    if (fn == 0x5A158) remap_bytes(dst, src, count);
    else call_guest_at(fn, dst, src, count, ECX);
}

/* The screen row of row `n` of the sprite. */
static int32_t sprite_row(const struct drawing *d, int32_t n) {
    if (U8(g_draw_scale) != 100) n = scaled(n);
    else if (d->flags & SHADOW) n >>= 2;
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
                if (right > left) run(d, d->pixels + (uint32_t)(row * d->pitch + left), src, (uint32_t)(right - left));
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

/* Draw a sprite at (x, y) as g_draw_flags says. The box it covers is left in g_text_box. */
void sprite_draw(gptr sprite, int32_t x, int32_t y) {
    ICOUNT(116);
    if (!U16(sprite + SPRITE_WIDTH)) return;
    struct drawing d = drawing_begin(sprite, x, y);
    U32(0x90EFC) = (uint32_t)d.clip_x1;
    U32(0x90F00) = (uint32_t)d.clip_y1;
    U32(0x90EF4) = (uint32_t)d.clip_x0;
    U32(0x90EF8) = (uint32_t)d.clip_y0;
    U32(0x90F04) = (uint32_t)d.pitch;
    if (d.flags & REMAP_MASK) {
        U32(g_remap_table) = REMAP_TABLES + ((d.flags & REMAP_MASK) >> 5) * 256;
        sprite_draw_with(sprite, x, y, 0x5A158 /* remap_bytes */, 0x5A158);
        U32(g_remap_table) = REMAP_SHADOW;
        return;
    }
    place_x(&d);
    int32_t height = I16(sprite + SPRITE_HEIGHT);
    if (!(d.flags & ~(uint32_t)(MIRROR | FLIP)) && d.level == 0xFF && U8(DRAW_SCALE_X) == 100 && U8(g_draw_scale) == 100) {
        d.plain = true;
        d.pitch = 320;
        if (d.flags & FLIP) {
            d.y -= I16(sprite + SPRITE_Y);
            text_box_y(d.y - height, d.y + 1);
        } else {
            d.y += I16(sprite + SPRITE_Y);
            text_box_y(d.y, d.y + height + 1);
        }
    } else if (d.flags & SHADOW) {
        int32_t quarter = height >> 2, shown = scaled(quarter);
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
    draw_runs(&d, draw_run);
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

/* Draw the frame's sprites and texts in order. `before_robots` (a guest function, or 0) is
   called before entry 15, where the robots and what goes in front of them start. */
void draw_list_draw(gptr table, uint32_t before_robots) {
    enum { TEXT = 0x20, ADDS_LIGHT = 0x02, CASTS_SHADOW = 0x10 };
    ICOUNT(13 + 13 * DRAW_ENTRIES);
    U8(g_mix_mode) = 0;
    for (int32_t i = 0; i < DRAW_ENTRIES; i++) {
        gptr e = DE(i), sprite;
        if (i == 15 && before_robots) call_guest_at(before_robots, EAX, EDX, EBX, ECX);
        if (!(sprite = U32(e + DRAW_SPRITE))) continue;
        ICOUNT(55);
        for (uint32_t k = 0; k < 5; k++) U8(DRAW_SCALE_X + k) = U8(e + DRAW_C52 + k);
        uint16_t mode = U16(e + DRAW_MODE);
        uint8_t kind = U8(e + DRAW_MODE + 1);
        int32_t x = I32(e + DRAW_X), y = I32(e + DRAW_Y);
        if (mode == 0xFF) {
            /* nothing to draw */
        } else if (kind & TEXT) {               /* `sprite` is a string: bright with an outline */
            if (!(U8(U32(g_font) + 0x1C) & 2)) {
                font_draw_text(U32(g_font), sprite, x, y + 1, 0xF8, 0xFF);
                font_draw_text(U32(g_font), sprite, x + 1, y, 0xF8, 0xFF);
                font_draw_text(U32(g_font), sprite, x, y, 0xE7, 0xFF);
                U32(g_text_box + 4)++;
                U32(g_text_box + 12)++;
            }
        } else {
            U16(g_draw_flags) = mode;
            if ((U8(e + DRAW_EXTRA + 1) & CASTS_SHADOW) && y <= GROUND_Y) {
                int32_t offset = I16(sprite + SPRITE_Y);
                sprite_draw_shadow(sprite, x, GROUND_Y + (mode & FLIP ? -offset : offset) + I32(e + 0x10) - 12);
                U16(g_draw_flags) = U16(e + DRAW_MODE);
                U32(e + 0x40) = U32(g_text_box + 8);
                U32(e + 0x44) = U32(g_text_box + 12);
            }
            sprite_draw(sprite, x, y);
            if (kind & ADDS_LIGHT) U8(g_mix_mode) = 1;
        }
        if (kind & TEXT) dirty_mark(I32(g_text_box + 12), I32(g_text_box + 4), I32(g_text_box + 8), I32(g_text_box));
        gmemcpy(e + 0x20, g_text_box, 16);
    }
}

/* sprite_draw_with for callers that pass its last argument on. */
void sprite_draw_with2(gptr sprite, int32_t x, int32_t y, uint32_t forward, uint32_t reversed) {
    ICOUNT(6);
    sprite_draw_with(sprite, x, y, forward, reversed);
}
