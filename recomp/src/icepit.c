/* The Ice Pit: a Fire Pit where the spheres make Shadow's ice shoot out of the floor. Not part of the original.
 *
 * It has no file of its own. ARENA3.BK already has what it needs to look cold: a blue palette, and cold mist over the torches, which the
 * original shows only while the hidden opponent Ice fights there. The ice is Shadow's, from its file: the crystals of move 60, and from
 * move 54, which makes them, its damage and what happens to a robot that is hit. They replace the fireball and its explosion after the
 * arena is loaded. */
#include "har.h"
#include "icepit.h"
#include "shared.h"
#include "vs.h"

enum { CRYSTALS = 17, FADING = 18, PULSE = 5 };         /* animations of the arena: a fireball and its explosion in the Fire Pit */
enum { ICE = 2 };                                       /* the scripts for this hidden opponent */
enum { BTN_REPEAT = 0x376 };                            /* uint8: 0xFF = the animation repeats for ever */
enum { WHITE = 231 };                                   /* the brightest colour of ice, the same in every arena; the darkest is 224 */

/* ---- Shadow's ice ------------------------------------------------------------------------------------------ */

/* The two moves in Shadow's file: see anim_load in anim.c and move_load in load.c. */
struct ice {
    gptr crystals[2];                                   /* sprites in the file: 12 bytes that belong to the record, then the data */
    gptr victim;                                        /* script of the robot that is hit */
    uint8_t power;
};

static bool ice_find(gptr file, uint32_t size, struct ice *ice) {
    enum { HEADER = 29, SPRITE_HEADER = 12, FIELDS = 0x2A, POWER = MOVE_POWER - 0x1E4, FREEZES = 54, SHOWS = 60 };
    gptr at = file + HEADER, end = file + size;
    memset(ice, 0, sizeof *ice);
    while (at < end && U8(at) < MOVES) {
        uint32_t move = U8(at), points = U16(at + 9), sprites = U8(at + 11);
        at += 12 + 4 * points;
        at += 2 + U16(at) + 1;
        for (uint32_t extra = U8(at++); extra; extra--) at += 2 + U16(at) + 1;
        for (uint32_t i = 0; i < sprites && at < end; i++) {
            if (move == SHOWS && i < 2) ice->crystals[i] = at;
            at += SPRITE_HEADER + (U8(at + 11) ? 0 : U16(at));
        }
        if (move == FREEZES) ice->power = U8(at + POWER), ice->victim = at + FIELDS + 2;
        at += FIELDS;
        at += 2 + U16(at);
    }
    return ice->crystals[0] && ice->crystals[1] && ice->victim && ice->power;
}

/* All of a file of the game, or 0; to be freed with mem_free. */
gptr file_read(gptr name, uint32_t *size) {
    enum { PIECE = 0x8000 };
    int32_t fd = (int16_t)call_guest_cdecl(w_sopen, 2, name, 0x200 /* binary, to read */);
    if (fd == -1) return 0;
    *size = call_guest(w_filelength, (uint32_t)fd, 0, 0, 0);
    gptr data = mem_alloc(*size);
    for (uint32_t at = 0; data && at < *size; at += PIECE) call_guest(w_read, (uint32_t)fd, data + at, *size - at < PIECE ? *size - at : PIECE, 0);
    call_guest(w_close, (uint32_t)fd, 0, 0, 0);
    return data;
}

/* Put a sprite of the file into `sprite`, with its middle where the object is. */
static void sprite_take(gptr sprite, gptr from) {
    uint32_t size = U16(from);
    gptr data = mem_alloc(size);
    if (!data) return;
    gmemcpy(data, from + 12, size);
    sprite_init(sprite_free(sprite));
    gmemcpy(sprite + SPRITE_SIZE, from, 10);
    U32(sprite + SPRITE_DATA) = data;
    U16(sprite + SPRITE_X) = (uint16_t)(-I16(sprite + SPRITE_WIDTH) / 2);
}

static void script_take(gptr anim, const char *script) {
    gptr text = stack_alloc(80);
    strcpy(gstr(text), script);
    anim_set_script(anim, text);
    stack_free(80);
}

/* The victim's script without its tags for how soon Shadow may do this again ("mm23mu25": not move 23 for 25 ticks), which would be
   about moves of any robot here. */
static void victim_take(gptr slot, gptr script) {
    str_assign(slot, script);
    if (!U32(slot)) return;
    for (char *tag; (tag = strstr(gstr(U32(slot)), "mm"));) {
        char *end = tag + 2;
        while (*end && strchr("0123456789mu", *end)) end++;
        memmove(tag, end, strlen(end) + 1);
    }
}

/* Where the crystals touch a robot: above the small ones, which are seen before the large ones hit, as what counts is the colour of
   the pixel on the screen (anim_hit_test). */
static void points_make(gptr anim) {
    enum { COLUMNS = 5, ROWS = 9, APART = 9, LOWEST = -31, STEP = 6, LARGE = 1 /* sprite */ };
    enum { COUNT = 0x08 /* uint16 */, POINTS = 0x1E0 };
    gptr points = mem_alloc(COLUMNS * ROWS * 4);
    if (!points) return;
    if (U32(anim + POINTS)) call_guest(w_free, U32(anim + POINTS), 0, 0, 0);
    U32(anim + POINTS) = points;
    U16(anim + COUNT) = COLUMNS * ROWS;
    for (int32_t i = 0; i < COLUMNS * ROWS; i++) {
        int32_t x = (i % COLUMNS - COLUMNS / 2) * APART, y = LOWEST - i / COLUMNS * STEP;
        U16(points + 4 * (uint32_t)i) = (uint16_t)(x & 0x3FF);
        U16(points + 4 * (uint32_t)i + 2) = (uint16_t)(LARGE << 10 | (y & 0x3FF));
    }
}

/* Turn the Fire Pit, just loaded, into the Ice Pit. Its palette was already chosen in arena_start. */
void ice_pit_prepare(gptr screen) {
    enum { SHADOW = 1 };
    gptr crystals = BUTTON(screen, CRYSTALS), fading = BUTTON(screen, FADING);
    if (!(U8(crystals + BTN_STYLE) & 0x40) || !(U8(fading + BTN_STYLE) & 0x40)) return;
    uint32_t size;
    struct ice ice;
    gptr file = file_read(U32(g_robot_files + 4 * SHADOW), &size);
    if (file && ice_find(file, size, &ice)) {
        for (uint32_t i = 0; i < 2; i++) sprite_take(crystals + BTN_SPRITES + 0x10 * i, ice.crystals[i]);
        U8(crystals + BTN_SPRITE_COUNT) = 2;
        sprite_take(fading + BTN_SPRITES, ice.crystals[1]);
        /* They come up at the opponent's feet, small, then large; then they hit, and fade as fast as Shadow's. */
        script_take(crystals + BTN_X, "geZ2-gnA2-gB6");
        script_take(fading + BTN_X, "A1-bf200A1-bf150A1-bf100A1");
        points_make(crystals + BTN_X);
        U8(crystals + BTN_GROUP) = ice.power;
        victim_take(crystals + BTN_TEXT, ice.victim);
    }
    if (file) mem_free(file);
}

/* Is this a sprite of the ice? It gives off no light. */
bool ice_pit_is_ice(gptr sprite) {
    return U8(g_arena) == ARENA_ICE_PIT && U32(g_buttons) && sprite >= BUTTON(U32(g_buttons), CRYSTALS) && sprite < BUTTON(U32(g_buttons), FADING + 1);
}

/* Ice that is about to come up under a robot waits, at most for so long, until that can be hit: not in the air, nor lying on the floor. */
bool ice_pit_waits(gptr o, gptr target) {
    enum { MOST = 120 /* ticks */ };
    if (U8(g_arena) != ARENA_ICE_PIT || !target || U32(o + OBJECT_SCRIPT) || (U16(o + OBJECT_KIND) >> 6 & 0xFF) != CRYSTALS) return false;
    if (I16(o + OBJECT_FRAME) > 1 || U32(o + OBJECT_AGE) > MOST || U32(g_fight_over)) return false;
    uint32_t state = U8(target + HAR_STATE);
    return !har_grounded(target) || state == STATE_HURT || state == STATE_GET_UP || (U8(target + HAR_FLAGS) & HAR_THROWING) ||
           (U8(U32(target + HAR_OPPONENT) + HAR_FLAGS) & HAR_THROWING);
}

/* The torches are out, with a little mist over them, and the light of the room pulses slowly, as when Ice fights here. */
void ice_pit_put_out_torches(gptr screen) {
    buttons_use_script(screen, ICE);
    U16(BUTTON(screen, PULSE) + BTN_KIND) = 1;
    U8(BUTTON(screen, PULSE) + BTN_REPEAT) = 0xFF;
}

/* ---- the screen before a fight ------------------------------------------------------------------------------- */

/* VS.BK has a grey picture of each arena. Add one of the Ice Pit: that of the Fire Pit in the colours of ice. */
void ice_pit_add_picture(void) {
    enum { FIRST_DARK = 128, WHITEST = 63 };
    gptr arenas = BUTTON(U32(g_buttons), VS_ARENAS), from = arenas + BTN_SPRITES + ARENA_FIRE_PIT * 0x10, to = arenas + BTN_SPRITES + ARENA_ICE_PIT * 0x10;
    if (!FIXED || U8(arenas + BTN_SPRITE_COUNT) != ARENA_ICE_PIT) return;
    uint32_t size = U16(from + SPRITE_SIZE);
    gptr data = mem_alloc(size);
    if (!data) return;
    gmemcpy(data, U32(from + SPRITE_DATA), size);
    for (uint32_t at = 0; at + 2 <= size;) {
        uint32_t code = U16(data + at), n = code >> 2;
        at += 2;
        if ((code & 3) == 3) break;
        if ((code & 3) != 1) continue;
        for (uint32_t end = at + n; at < end && at < size; at++) {
            uint32_t level = U8(g_robot_palette + 3 * U8(data + at));          /* 0..63 */
            if (level >= 8) U8(data + at) = (uint8_t)(WHITE - 7 + (level - 8) * 7 / (WHITEST - 8));
            else U8(data + at) = (uint8_t)(FIRST_DARK + level);
        }
    }
    gmemcpy(to, from, 0x10);
    U32(to + SPRITE_DATA) = data;
    U8(to + SPRITE_SHARED) = 0;
    U8(arenas + BTN_SPRITE_COUNT)++;
}

/* The language files have ten names and descriptions of arenas; those without an arena repeat the Fire Pit's. This is what
   the Ice Pit's say instead, or 0 for any other text. */
const char *ice_pit_text(int32_t id) {
    enum { NAME = 0x39 + ARENA_ICE_PIT, DESCRIPTION = 0x43 + ARENA_ICE_PIT, GERMAN = 1 };
    if (!FIXED) return 0;
    if (id == NAME) return "Ice Pit";
    if (id != DESCRIPTION) return 0;
    if (U8(g_language) == GERMAN)                       /* \x81 is u umlaut, as in the file */
        return "Der eisige Zwilling der Fire Pit: Wer eine Holographie ber\x81hrt, friert den Gegner ein.";
    return "The Fire Pit's frozen twin: when hit, its holographic spheres make ice shoot up under your enemy's feet and freeze them.";
}
