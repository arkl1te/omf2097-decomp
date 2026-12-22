/* Sprite records and RLE sprite data, rewritten from the recompiled code.
 *
 * Sprite data is a sequence of 16-bit tokens: the low two bits are the operation and the rest
 * a count. Operation 1 is followed by `count` raw pixel bytes. */
#include "guest.h"
#include "structs.h"

gptr sprite_init(gptr s) {
    U32(s + SPRITE_DATA) = 0;
    U16(s + SPRITE_X) = 0;
    U16(s + SPRITE_Y) = 0;
    U16(s + SPRITE_SIZE) = 0;
    U8(s + SPRITE_SHARED) = 0;
    U8(s + SPRITE_FLAG_E) = 0;
    return s;
}

gptr sprite_free(gptr s) {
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
        ICOUNT(27);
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
    memset(mem + obj + 0x0C, 0, 0x4830);
    U8(obj + 8) = 0;
    return obj;
}

void empty_function(void) {}
void empty_function2(void) {}
void empty_function3(void) {}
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
    if (U32(slot)) call_guest(w_operator_delete, sprite_free(U32(slot)), 0, 0, 0);
    U32(slot) = 0;
}

/* Is (x, y) inside the sprite (relative to its origin)? */
uint32_t sprite_hit_test(gptr s, int32_t x, int32_t y) {
    x -= I16(s + SPRITE_X);
    y -= I16(s + SPRITE_Y);
    return x >= 0 && x <= I16(s + SPRITE_WIDTH) && y >= 0 && y < I16(s + SPRITE_HEIGHT);
}

/* Clear bit 0 of every arena object (200 of 0x44 bytes at +0x63FC) whose kind matches `kind`
   (non-zero) or whose owner is `owner` (non-zero). */
void arena_objects_disable(gptr arena, uint32_t kind_arg, uint32_t owner) {
    int32_t kind = (int8_t)kind_arg;
    for (int16_t i = 0; i < 200; i++) {
        gptr o = arena + (uint32_t)i * 0x44;
        uint32_t k = (uint32_t)((uint16_t)(U16(o + 0x642A) << 2) >> 8);
        if ((kind == (int32_t)k && kind != 0) || (owner && owner == U32(o + 0x6430))) U8(o + 0x6426) &= 0xFE;
    }
}

/* Same as sprite_delete, returning the slot. */
gptr sprite_slot_clear(gptr slot) {
    if (U32(slot)) call_guest(w_operator_delete, sprite_free(U32(slot)), 0, 0, 0);
    U32(slot) = 0;
    return slot;
}

/* Recolour a sprite's pixel runs through the colour map. The data is a list of 16-bit codes:
   type in the low two bits, n above; type 0 sets the current line (g_sprite_line), type 1 is
   followed by n pixels. */
void sprite_recolor(gptr s) {
    gptr data = U32(s);
    if (!data) return;
    for (uint16_t i = 0; i < U16(s + 4);) {
        uint16_t code = U16(data + i);
        uint16_t n = code >> 2;
        i += 2;
        if ((code & 3) == 0) U16(g_sprite_line) = n;
        else if ((code & 3) == 1) {
            colors_map(data + i, n);
            i += n;
        }
    }
}

/* Recolour every sprite of an animation (count at +0x0A, 16-byte sprites from +0x0C). */
void anim_recolor(gptr anim) {
    for (int16_t i = 0; i < U8(anim + 0x0A); i++) sprite_recolor(anim + 0x0C + (uint32_t)i * 16);
}
