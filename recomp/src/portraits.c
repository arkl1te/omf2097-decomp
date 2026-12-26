/* The pilots' faces between the bars in one- and two-player games. Not part of the original, which shows them in tournaments only, where
 * each pilot has a photo of its own.
 *
 * The game's eleven pilots have none, but the screen before a fight shows them in pictures of the same kind and size, with colours that are
 * the same in all arenas but for a few shades. They are in its file, VS.BK, and are read from there, so that they are there however the
 * fight was started. portraits_create (fight.c) makes them smaller, as it does with the photos. */
#include "portraits.h"
#include "shared.h"
#include "vs.h"

/* Picture `number` of the animation `wanted` in a file of a screen, or 0: 12 bytes that belong to the record, then the data. See
   backdrop_load (load.c) and anim_load (anim.c). */
static gptr picture_find(gptr file, uint32_t size, uint32_t wanted, uint32_t number) {
    enum { HEADER = 9, BUTTON_FIELDS = 5 + 7, ANIM_FIELDS = 11, SPRITE_HEADER = 12 };
    gptr at = file + HEADER, end = file + size;
    while (at + BUTTON_FIELDS < end && U8(at + 4) != wanted) {
        gptr next = file + U32(at);
        if (next <= at || U8(at + 4) >= 50) return 0;
        at = next;
    }
    at += BUTTON_FIELDS;
    if (at >= end) return 0;
    at += 2 + U16(at);
    uint32_t points = U16(at + 8), sprites = U8(at + 10);
    at += ANIM_FIELDS + 4 * points;
    at += 2 + U16(at) + 1;
    for (uint32_t extra = U8(at++); extra && at < end; extra--) at += 2 + U16(at) + 1;
    if (number >= sprites) return 0;
    for (; number && at < end; number--) at += SPRITE_HEADER + (U8(at + 11) ? 0 : U16(at));
    return at + SPRITE_HEADER < end && at + SPRITE_HEADER + U16(at) <= end && !U8(at + 11) ? at : 0;
}

/* The picture of the game's pilot `number` as a new sprite, to be freed with sprite_delete, or 0. */
gptr portrait_load(uint32_t number) {
    uint32_t size = 0;
    gptr name = stack_alloc(8);
    strcpy(gstr(name), "vs.bk");
    gptr file = file_read(name, &size), sprite = 0;
    stack_free(8);
    if (!file) return 0;
    gptr from = picture_find(file, size, VS_PILOTS, number);
    gptr data = from ? mem_alloc(U16(from)) : 0;
    if (data) sprite = call_guest(w_operator_new, 0x10, 0, 0, 0);
    if (sprite) {
        sprite_init(sprite);
        gmemcpy(data, from + 12, U16(from));
        gmemcpy(sprite + SPRITE_SIZE, from, 10);
        U32(sprite + SPRITE_DATA) = data;
    } else if (data) {
        mem_free(data);
    }
    mem_free(file);
    return sprite;
}
