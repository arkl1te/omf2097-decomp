/* aobject.cpp - animations and their script strings, rewritten from the recompiled code.
 *
 * An animation has up to 25 sprites and a script: letters (the sprite to show) each preceded by
 * tags and followed by a duration in ticks, separated by '-'. Robot moves (0x230 bytes) and
 * screen buttons (0x1F8 bytes) both begin with one and add fields of their own. */
#include "glow.h"
#include "guest.h"
#include "particles.h"
#include "tags.h"

/* Array element descriptions (size, constructor, destructor) of the C++ runtime. */
#define TYPE_SPRITE 0x49240u
#define TYPE_MOVE 0x1B050u

#define ANIM_X 0x000            /* int16 */
#define ANIM_Y 0x002            /* int16 */
#define ANIM_POINT_COUNT 0x008  /* uint16 */
#define ANIM_SPRITE_COUNT 0x00A /* uint8 */
#define ANIM_SPRITES 0x00C      /* 25 sprite records of 16 bytes */
#define ANIM_SCRIPT 0x19C       /* gptr: script string */
#define ANIM_EXTRA 0x1A0        /* 10 gptrs: alternative scripts */
#define ANIM_LENGTH 0x1C8       /* int16: total ticks */
#define ANIM_SLIDE_X 0x1CC      /* int16: start and end tick, start and end position of an x slide */
#define ANIM_SLIDE_Y 0x1D4      /* the same for y */
#define ANIM_FLAGS 0x1DC
#define ANIM_POINTS 0x1E0       /* gptr: collision points */

static bool is_letter(int8_t c) { return c >= 'A' && c <= 'Z'; }
static bool is_digit(int8_t c) { return c >= '0' && c <= '9'; }

/* atoi() on a string in guest memory (wraps around instead of overflowing, as the original). */
static int32_t guest_atoi(gptr s) { return (int32_t)call_guest(w_atol, s, 0, 0, 0); }

/* Construct an empty animation. */
gptr anim_init(gptr a) {
    ICOUNT(87);
    a = call_guest(w_array_construct, a + ANIM_SPRITES, 25, TYPE_SPRITE, 0) - ANIM_SPRITES;
    U32(a + ANIM_POINTS) = 0;
    U16(a + 8) = 0;
    U8(a + 0x0A) = 0;
    memset(mem + a + ANIM_SLIDE_X, 0, 16);
    U32(a + ANIM_SCRIPT) = 0;
    U16(a + ANIM_X) = U16(a + ANIM_Y) = 0;
    U8(a + ANIM_FLAGS) &= 0x20;
    for (uint32_t i = 0; i < 10; i++) U32(a + ANIM_EXTRA + 4 * i) = 0;
    return a;
}

/* Destroy an animation: its collision points, scripts and sprites. */
gptr anim_free(gptr a) {
    ICOUNT(47);
    mem_free(U32(a + ANIM_POINTS));
    U32(a + ANIM_POINTS) = 0;
    mem_free(U32(a + ANIM_SCRIPT));
    U32(a + ANIM_SCRIPT) = 0;
    for (uint32_t i = 0; i < 10; i++) {
        mem_free(U32(a + ANIM_EXTRA + 4 * i));
        U32(a + ANIM_EXTRA + 4 * i) = 0;
    }
    return call_guest(w_array_destroy, a + ANIM_SPRITES, 25, TYPE_SPRITE, 0) - ANIM_SPRITES;
}

/* Construct a robot move: an animation, its text (+0x210), input string (+0x1F9) and values. */
gptr move_init(gptr m) {
    ICOUNT(119);
    m = anim_init(m);
    U32(m + 0x1E4) = 0;
    memset(mem + m + 0x1F0, 0, 0x1E);
    U32(m + 0x210) = 0;
    U32(m + 0x228) = 0;
    U8(m + 0x22C) = 0;
    U8(m + 0x224) &= 0x80;
    U16(m + 0x220) &= 0x0004;
    U16(m + 0x222) = (U16(m + 0x222) & 0xF000) | 0x110;
    return m;
}

gptr move_free(gptr m) {
    mem_free(U32(m + 0x210));
    U32(m + 0x210) = 0;
    return anim_free(m);
}

/* Destroy a robot's 70 moves. */
gptr har_free(gptr har) {
    ICOUNT(8);
    return call_guest(w_array_destroy, har + 0x970, 70, TYPE_MOVE, 0) - 0x970;
}

/* Construct a screen button: an animation, its text (+0x1E4) and values. */
gptr button_init(gptr b) {
    b = anim_init(b);
    memset(mem + b + 0x1E4, 0, 0x10);
    U8(b + 0x1F4) &= 0xF8;
    return b;
}

gptr button_free(gptr b) {
    mem_free(U32(b + 0x1E4));
    U32(b + 0x1E4) = 0;
    return anim_free(b);
}

/* The parts of a script after each letter are durations; copy the one at `s` (at most 10
   characters, up to its '-' or the end of the string) to `digits`, which must hold two more.
   Returns the characters used, or 0 if no '-' was found (the copy is then not terminated). */
static int16_t copy_duration(gptr s, int32_t left, gptr digits) {
    for (int16_t i = 0; i < 10; i++) {
        U8(digits + i) = U8(s + i);
        U8(digits + i + 1) = U8(s + i + 1);
        if (U8(digits + i + 1) == '-' || i > left) {
            U8(digits + i + 1) = 0;
            return i + 2;
        }
    }
    return 0;
}

/* Give an animation a copy of `script` (0: keep the current one) and add up its length. */
void anim_set_script(gptr a, gptr script) {
    if (!script) return;
    ICOUNT(100 + 3 * (int32_t)strlen(gstr(script)));
    U16(a + ANIM_LENGTH) = 0;
    mem_free(U32(a + ANIM_SCRIPT));
    U32(a + ANIM_SCRIPT) = mem_alloc((uint32_t)strlen(gstr(script)) + 1);
    if (U32(a + ANIM_SCRIPT)) gstrcpy(U32(a + ANIM_SCRIPT), script);
    int16_t len = (int16_t)strlen(gstr(U32(a + ANIM_SCRIPT))), at = 0;
    gptr digits = stack_alloc(12);
    U32(digits + 8) = 0;
    while (at < 900 && at < len) {
        gptr s = U32(a + ANIM_SCRIPT);
        while (!is_letter(I8(s + at))) at++, ICOUNT(9);
        at++;
        int16_t used = copy_duration(s + at, len - at, digits);
        at += used;
        ICOUNT(35 + 27 * used);
        U16(a + ANIM_LENGTH) += (uint16_t)guest_atoi(digits);
        if (!used) break;
    }
    stack_free(12);
}

/* Read a string from a file into g_message_buffer: its length (int16), then the text and its end. */
static void read_text(uint32_t fd) {
    gptr length = stack_alloc(4);
    ICOUNT(13);
    call_guest(w_read, fd, length, 2, 0);
    call_guest(w_read, fd, g_message_buffer, (uint32_t)(int32_t)I16(length) + 1, 0);
    stack_free(4);
}

/* Read an animation from a robot's or a screen's file: collision points, its script and the alternative ones, and sprites. */
void anim_load(gptr a, int32_t fd_arg) {
    uint32_t fd = (uint32_t)(int32_t)(int16_t)fd_arg;
    ICOUNT(75);
    call_guest(w_read, fd, a, 11, 0);
    if (U16(a + ANIM_POINT_COUNT)) {
        ICOUNT(16);
        uint32_t size = U16(a + ANIM_POINT_COUNT) * 4u;
        U32(a + ANIM_POINTS) = mem_alloc(size);
        if (!U32(a + ANIM_POINTS)) fatal_message(0xA7, 0x5B9, 0x801CD /* "aobject.cpp" */);
        call_guest(w_read, fd, U32(a + ANIM_POINTS), size, 0);
    }
    read_text(fd);
    anim_set_script(a, g_message_buffer);
    gptr count = stack_alloc(4);                            /* uint8 */
    call_guest(w_read, fd, count, 1, 0);
    for (uint32_t i = 0; i < U8(count); i++) {
        gptr slot = a + ANIM_EXTRA + 4 * i;
        ICOUNT(50);
        read_text(fd);
        if (U32(slot)) call_guest(w_free, U32(slot), 0, 0, 0);
        U32(slot) = mem_alloc((uint32_t)strlen(gstr(g_message_buffer)) + 1);
        if (U32(slot)) gstrcpy(U32(slot), g_message_buffer);
    }
    stack_free(4);
    for (uint32_t i = 0; i < U8(a + ANIM_SPRITE_COUNT); i++) {
        gptr sprite = a + ANIM_SPRITES + i * 0x10;
        ICOUNT(19);
        record_read(sprite, (int32_t)fd);
        if (!U8(sprite + SPRITE_SHARED)) U32(g_shared_headers + 4 * U8(sprite + SPRITE_FLAG_E)) = sprite;
    }
    U8(a + ANIM_FLAGS) |= 0x40;                             /* loaded */
}

/* Read the signed number at s and move *pos past it. The digits go through the buffer at
   `digits`, which starts as "00"; a sign character leaves its '0' in place. */
static int32_t read_number(gptr s, int16_t *pos, gptr digits) {
    int32_t sign = 1;
    int16_t n = 0;
    ICOUNT(62);
    memcpy(mem + digits, "00", 3);
    if (U8(s) == '-') sign = -1, n = 1;
    if (U8(s + n) == '+') n++;
    while (is_digit(I8(s + n))) {
        ICOUNT(15);
        U8(digits + n) = U8(s + n);
        n++;
        U8(digits + n) = 0;
    }
    *pos += n;
    return guest_atoi(digits) * sign;
}

/* The number after a script tag; *pos (int16) moves past it. */
int32_t tag_number(gptr s, gptr pos) {
    ICOUNT(10);
    int16_t n = 0;
    int32_t value = read_number(s, &n, 0x82E10);
    U16(pos) += (uint16_t)n;
    return value;
}

/* The tags "x=N" and "y=N" move the animation: from N at tick `time` to the value of the next
   such tag in the script `s` (which starts at N) at the tick it is reached. Without another one
   the position just changes to N. `slide` receives the start (not set here) and end tick and
   the start and end position. */
static void tag_slide(gptr a, gptr s, int16_t *pos, int32_t time, char axis, uint32_t slide, uint32_t coordinate, gptr digits) {
    int16_t len = (int16_t)strlen(gstr(s)), at = 0;
    U16(a + slide + 4) = (uint16_t)read_number(s, &at, digits);
    *pos += at;
    ICOUNT(45);
    while (at < 1000 && at < len) {
        for (;; at++) {
            int8_t c = I8(s + at);
            ICOUNT(13);
            if (c >= 'A' && (c <= 'Z' || at >= 2000)) break;
            if (c == axis && U8(s + at + 1) == '=') {
                at += 2;
                U16(a + slide + 6) = (uint16_t)read_number(s + at, &at, 0x82E10);
                U16(a + slide + 2) = (uint16_t)time;
                return;
            }
        }
        at++;
        int16_t copied = copy_duration(s + at, len - at, digits);
        at += copied;
        ICOUNT(16 + 25 * copied);
        time += guest_atoi(digits);
    }
    uint16_t value = U16(a + slide + 4);
    U16(a + slide + 4) = 0;
    U16(a + slide) = 0;
    U16(a + coordinate) = value;
}

/* `pos` (int16 in guest memory) moves past the number at s. */
void anim_tag_x(gptr a, gptr s, gptr pos, int32_t time) {
    int16_t used = 0;
    tag_slide(a, s, &used, time, 'x', ANIM_SLIDE_X, ANIM_X, 0x82E24);
    U16(pos) += (uint16_t)used;
}
void anim_tag_y(gptr a, gptr s, gptr pos, int32_t time) {
    int16_t used = 0;
    tag_slide(a, s, &used, time, 'y', ANIM_SLIDE_Y, ANIM_Y, 0x82E34);
    U16(pos) += (uint16_t)used;
}

/* ---- the script interpreter ---------------------------------------------------------------
   Between the letters of a script stand tags: one or two lower-case letters (a few have three),
   some followed by a number. They set flags and values in one block of globals, which the
   callers read after running the script up to a tick. All of it is cleared at each new letter
   except the last one reached, so tags apply to the letter that follows them. */
#define SCRIPT_FRAME 0x82E44u           /* the current letter and its duration */
#define TAG_SIDE I8(0x8726A)            /* which player (0, 1) the script belongs to */

struct script {
    gptr anim, text;
    int16_t pos;
    bool players;           /* the "p" tags may change a robot */
    uint8_t other;          /* 1: they change the opponent instead */
    uint8_t blend_start;    /* bs: blend value at the start of the letter, 0 = constant */
    uint8_t tint_first, tint_count, tint_mode;
    bool tint_target;       /* fade towards the animation's palette instead */
    uint16_t move;          /* mm: the move that mo and mu change */
};

static uint8_t script_char(struct script *s) { return U8(s->text + (uint32_t)(int32_t)s->pos); }
static int32_t script_number(struct script *s) {
    ICOUNT(9);
    return read_number(s->text + (uint32_t)(int32_t)s->pos, &s->pos, 0x82E10);
}
static gptr script_har(uint32_t side) { return U32(g_player1 + 4 * side); }

static void tag_state_reset(void) {
    memset(mem + TAG_STATE, 0, TAG_STATE_SIZE);
    U16(TAG_POS_X) = U16(TAG_POS_Y) = 100;
}

/* The palette a frame of a fading animation is mixed with is stored after its last sprite. */
static gptr anim_palette(gptr a) { return U32(a + 16 * (uint32_t)U8(a + 0x0A) - 4); }

static void script_tag_a(struct script *s) {
    static const struct { char letter; uint32_t tag; } tags[] = {
        {'a', TAG_AA}, {'b', TAG_AB}, {'c', TAG_AC}, {'d', TAG_AD}, {'e', TAG_AE}, {'f', TAG_AF}, {'g', TAG_AG}, {'i', TAG_AI},
        {'m', TAG_AM}, {'o', TAG_AO}, {'r', TAG_AR}, {'s', TAG_AS}, {'t', TAG_AT}, {'w', TAG_AW}, {'x', TAG_AX},
    };
    char c = (char)script_char(s);
    if (c == 'l') U16(TAG_FLAGS_A) = U16(TAG_FLAGS_U) | 2;
    for (uint32_t i = 0; i < sizeof tags / sizeof *tags; i++)
        if (tags[i].letter == c) tag_set(tags[i].tag);
    s->pos++;
}

/* bp*: the palette tint that fades from `level` 2 to 1 while the letter lasts. */
static void script_tag_tint(struct script *s) {
    char c = (char)script_char(s);
    if (!c || !strchr("bdfnops", c)) return;
    s->pos++;
    switch (c) {
    case 'b': U8(g_screen + 19) = (uint8_t)script_number(s); break;
    case 'd': U8(g_screen + 20) = (uint8_t)script_number(s); break;
    case 'f':                           /* only the colours of the script's robot */
        s->tint_first = TAG_SIDE ? 0x30 : 1;
        s->tint_count = TAG_SIDE ? 0x30 : 0x2F;
        break;
    case 'n': s->tint_count = (uint8_t)script_number(s); break;
    case 'o': s->tint_target = true; break;
    case 'p': U8(g_screen + 18) = U8(g_screen + 19) = (uint8_t)script_number(s); break;
    case 's': s->tint_first = (uint8_t)script_number(s); break;
    }
}

static void script_blend_value(struct script *s, uint32_t tag) {
    tag_set(tag);
    U16(TAG_BLEND_VALUE) = (uint16_t)script_number(s);
}

static void script_tag_b(struct script *s) {
    char c = (char)script_char(s);
    if (!c || !strchr("abcdefghijklmnoprstuwxyz12", c)) return;
    s->pos++;
    switch (c) {
    case 'a': U8(g_mix_ceiling) = (uint8_t)script_number(s); break;
    case 'b': script_blend_value(s, TAG_BB); break;
    case 'c': U8(g_mix_volume) = (uint8_t)script_number(s); break;
    case 'd': U32(0x8B94C) = anim_palette(s->anim); break;
    case 'e': tag_set(TAG_BE); break;
    case 'f': script_blend_value(s, TAG_BF); break;
    case 'g': U8(TAG_DRAW + 1) |= 0x02; break;
    case 'h': tag_set(TAG_BH); break;
    case 'i': U8(g_mix_floor) = (uint8_t)script_number(s); break;
    case 'j': script_blend_value(s, TAG_BJ); break;
    case 'k': {                         /* the opponent is in move N, or an object of that move exists */
        int16_t move = (int16_t)script_number(s);
        gptr har = script_har((uint32_t)TAG_SIDE);
        if (!har || U8(U32(har + 0xF8) + 0x4C) == move) {
            if (!U32(g_buttons)) break;
            gptr owner = U32(har + 0xF8) + 0x970 + (uint32_t)move * 0x230;
            if (!(uint16_t)arena_object_exists(U32(g_buttons), 0, owner)) break;
        }
        tag_set(TAG_BK);
        break;
    }
    case 'l': script_blend_value(s, TAG_BL); break;
    case 'm': script_blend_value(s, TAG_BM); break;
    case 'n': tag_set(TAG_BN); break;
    case 'o': if (!(U16(TAG_SHADOW_OFFSET) = (uint16_t)script_number(s))) tag_set(TAG_BY); break;
    case 'p': script_tag_tint(s); break;
    case 'r': U8(TAG_DRAW + 1) |= 0x01; break;
    case 's': s->blend_start = (uint8_t)script_number(s); break;
    case 't': U8(TAG_DRAW + 1) |= 0x04; break;
    case 'u': tag_set(TAG_BU); break;
    case 'w': tag_set(TAG_BW); break;
    case 'x': tag_set(TAG_BX); break;
    case 'y': tag_set(TAG_BY); break;
    case 'z': s->tint_mode = 1; break;
    case '1': tag_set(TAG_B1); break;
    case '2': tag_set(TAG_B2); break;
    }
}

static void script_tag_c(struct script *s) {
    switch (script_char(s)) {
    case 'f': tag_set(TAG_CF); break;
    case 'g': tag_set(TAG_CG); break;
    case 'l': tag_set(TAG_CL); break;
    case 'p': tag_set(TAG_CP); break;
    case 'w': tag_set(TAG_CW); break;
    case 'x': s->pos++; U8(TAG_STEER_X) = (uint8_t)script_number(s); return;
    case 'y': s->pos++; U8(TAG_STEER_Y) = (uint8_t)script_number(s); return;
    default: return;
    }
    s->pos++;
}

/* The direction letters shared by the "j" (block) and "z" (invulnerable) tags. */
static uint8_t attack_kind_bit(char c) {
    switch (c) {
    case 'g': return 0x04;
    case 'h': return 0x40;
    case 'j': return 0x80;
    case 'l': return 0x10;
    case 'm': return 0x20;
    }
    return 0;
}

static void script_tag_j(struct script *s) {
    char c = (char)script_char(s);
    s->pos++;
    switch (c) {
    case 'f':
        if (script_char(s) == '2') U8(TAG_FLAGS_J + 1) |= 0x20, s->pos++;
        else U8(TAG_FLAGS_J + 1) |= 0x10;
        break;
    case 'n': U16(TAG_FOLLOW_UP) = (uint16_t)script_number(s); break;
    case 'p': U8(TAG_FLAGS_J + 1) |= 0x01; break;
    case 'z': U16(TAG_FLAGS_J) = 0xFFFF; break;
    default: U8(TAG_FLAGS_J) |= attack_kind_bit(c); break;
    }
}

static void script_tag_z(struct script *s) {
    char c = (char)script_char(s);
    s->pos++;
    if (c == 'p') U8(TAG_FLAGS_Z + 1) |= 0x01;
    else if (c == 'z') U16(TAG_FLAGS_Z) = 0xFFFF;
    else U8(TAG_FLAGS_Z) |= attack_kind_bit(c);
}

/* The move that mo and mu change: number `mm` of the script's robot, or of its opponent while
   the robot is in move 9. 0 if a fight is not under way or the move lacks flag 0x40. */
static gptr script_target_move(struct script *s) {
    gptr p1 = U32(g_player1), p2 = U32(g_player2);
    ICOUNT(35);
    if (!p1 || !p2 || (U8(p1 + 0x93D) & 8) || (U8(p2 + 0x93D) & 8)) return 0;
    if (U8(U32(g_buttons) + 0x120) & 2) return 0;
    int32_t side = TAG_SIDE;
    if (U8(script_har((uint32_t)side) + 0x4C) == 9) side = (int8_t)(side ^ 1);
    gptr m = script_har((uint32_t)side) + 0x970 + s->move * 0x230u;
    return U8(m + 0x1DC) & 0x40 ? m : 0;
}

static void script_tag_m(struct script *s) {
    char c = (char)script_char(s);
    if (!c || !strchr("acdgimnoprsuxy", c)) {
        U16(TAG_OBJECT) = (uint16_t)script_number(s);
        return;
    }
    s->pos++;
    switch (c) {
    case 'a':
        U16(TAG_ANGLE) = (uint16_t)script_number(s);
        if (U16(TAG_ANGLE) == 1000) U16(TAG_ANGLE) = (uint16_t)random_below(360);
        break;
    case 'c': tag_set(TAG_MC); break;
    case 'd': U16(TAG_OBJECT_END) = (uint16_t)script_number(s); break;
    case 'g': U16(TAG_OBJECT_GRAVITY) = (uint16_t)script_number(s); break;
    case 'i': U16(TAG_OBJECT_COUNT) = (uint16_t)script_number(s); break;
    case 'm': s->move = (uint16_t)script_number(s); break;
    case 'n': U16(TAG_OBJECT_PLACE) = (uint16_t)script_number(s); break;
    case 'o': {
        gptr m = script_target_move(s);
        if (m) U8(m + 0x221) |= 0x80;
        break;
    }
    case 'p': U16(TAG_OBJECT_LAYER) = (uint16_t)script_number(s); break;
    case 'r': {                         /* a random position at least N from the edges */
        c = (char)script_char(s);
        if (c != 'x' && c != 'y') break;
        s->pos++;
        int32_t margin = (int8_t)script_number(s);
        int32_t size = c == 'x' ? 320 : 200;
        ICOUNT(10);
        U16(c == 'x' ? TAG_OBJECT_X : TAG_OBJECT_Y) = (uint16_t)(random_below((uint32_t)(size - 2 * margin)) + (uint32_t)margin);
        break;
    }
    case 's': U16(TAG_OBJECT_Y) = (uint16_t)-((U16(0x8498C) - 0xBC) << 2); break;
    case 'u': {
        gptr m = script_target_move(s);
        if (m) U16(m + 0x220) = (uint16_t)((U16(m + 0x220) & 0x801F) | ((uint32_t)script_number(s) & 0x3FF) << 5);
        break;
    }
    case 'x': U16(TAG_OBJECT_X) = (uint16_t)script_number(s); break;
    case 'y': U16(TAG_OBJECT_Y) = (uint16_t)script_number(s); break;
    }
}

/* p*: effects on a robot (the script's own, or after "pe" the other one). A number is skipped
   even when there is no robot to change. */
static void script_tag_p(struct script *s) {
    char c = (char)script_char(s), c2 = 0;
    if (!c || !strchr("abcdehpst", c)) return;
    s->pos++;
    if (c == 'e') { s->other = 1; return; }
    if (c == 's') { gmemcpy(g_robot_palette, anim_palette(s->anim), 0x300); return; }
    if (c == 't') {
        c2 = (char)script_char(s);
        if (c2 != 'd' && c2 != 'p' && c2 != 'r') return;
        s->pos++;
    }
    gptr har = script_har(s->other ^ (uint32_t)TAG_SIDE);
    ICOUNT(12);
    if (c == 'h') { if (U8(har + 0x4C) != 9) s->players = false; return; }
    if (c == 'a') { if (s->players) U8(har + 0x6A) |= 1; return; }
    uint32_t n = (uint32_t)script_number(s);
    if (!s->players) return;
    switch (c) {
    case 'b': U16(har + 0x62) = (uint16_t)((U16(har + 0x62) & 0xFE00) | (n & 0x1FF)); break;
    case 'c': U16(har + 0x64) = (uint16_t)((U16(har + 0x64) & 0xFE00) | (n & 0x1FF)); break;
    case 'd':
        ICOUNT(43);
        U8(har + 0x5E) = (uint8_t)n;
        U8(har + 0x69) &= 0x3F;
        U8(har + 0x5F) = 0;
        U8(har + 0x6A) &= 0xFE;
        U8(har + 0x60) &= 0xE0;
        U16(har + 0x60) &= 0xF01F;
        break;
    case 'p':
        U16(har + 0x66) = (uint16_t)((U16(har + 0x66) & 0xFE00) | (n & 0x1FF));
        U16(har + 0x62) &= 0xFE00;
        U16(har + 0x64) &= 0xFE00;
        break;
    case 't':
        if (c2 == 'd') U16(har + 0x66) = (uint16_t)((U16(har + 0x66) & 0x01FF) | (n & 0x7F) << 9);
        else if (c2 == 'p') U16(har + 0x68) = (uint16_t)((U16(har + 0x68) & 0xFF80) | (n & 0x7F));
        else U16(har + 0x68) = (uint16_t)((U16(har + 0x68) & 0xC07F) | (n & 0x7F) << 7);
        break;
    }
}

/* s*: sound options; sN names the sound. */
static void script_tag_s(struct script *s) {
    char c = (char)script_char(s);
    if (!c || !strchr("abcdeflmpw", c)) {
        U32(TAG_SOUND) = (uint32_t)(int32_t)(int16_t)script_number(s);
        return;
    }
    s->pos++;
    switch (c) {
    case 'a': U8(g_sound_tags + 1) |= 2; break;
    case 'b': U8(g_sound_override) = U8(g_sound_override + 2) = (uint8_t)(script_number(s) + 1); break;
    case 'c': {
        uint8_t v = (uint8_t)script_number(s);
        if (v) U16(g_sound_tags) |= (v << 3) & 0xF8;
        else U8(g_sound_tags) |= 4;
        break;
    }
    case 'd': U8(g_sound_tags) |= 2; break;
    case 'e': U8(g_sound_override + 2) = (uint8_t)(script_number(s) + 1); break;
    case 'f': U16(TAG_SOUND_PITCH) = (uint16_t)script_number(s); break;
    case 'l': U16(g_sound_override + 2) = (uint16_t)script_number(s); break;
    case 'm':                           /* music: mfN, moN */
        c = (char)script_char(s);
        if (c != 'f' && c != 'o') break;
        s->pos++;
        U8(c == 'f' ? TAG_MUSIC_STOP : TAG_MUSIC_START) = (uint8_t)(script_number(s) + 1);
        break;
    case 'p': U16(TAG_SOUND_PRIORITY) = (uint16_t)script_number(s); break;
    case 'w': {
        int32_t v = (int8_t)script_number(s);
        if (v > I32(g_freeze)) I32(g_freeze) = v;
        break;
    }
    }
}

static void script_tag_u(struct script *s) {
    switch (script_char(s)) {
    case 'a': tag_set(TAG_UA); break;
    case 'b': U16(TAG_AFTERIMAGE) = 1; break;
    case 'c': tag_set(TAG_UC); break;
    case 'd': tag_set(TAG_UD); break;
    case 'e': tag_set(TAG_UE); break;
    case 'f': tag_set(TAG_UF); break;
    case 'g': tag_set(TAG_UG); break;
    case 'h': tag_set(TAG_UH); break;
    case 'j': tag_set(TAG_UJ); break;
    case 'l': tag_set(TAG_UL); break;
    case 'n': U8(s->anim + ANIM_FLAGS) &= 0xDF; break;
    case 'r': tag_set(TAG_UR); break;
    case 's': tag_set(TAG_US); break;
    case 'z': tag_set(TAG_UZ); break;
    default: tag_set(TAG_U); return;
    }
    s->pos++;
}

/* x and y: "=N" slides to the position of the next such tag, "+N" and "-N" move, N sets. */
static void script_tag_axis(struct script *s, int16_t total, char axis) {
    int32_t sign = 0;
    ICOUNT(10);
    if (script_char(s) == '-') sign = -1, s->pos++;
    if (script_char(s) == '+') sign = 1, s->pos++;
    if (script_char(s) == '=') {
        s->pos++;
        gptr at = s->text + (uint32_t)(int32_t)s->pos;
        ICOUNT(15);
        U16(s->anim + (axis == 'x' ? ANIM_SLIDE_X : ANIM_SLIDE_Y)) = (uint16_t)total;
        if (axis == 'x') tag_slide(s->anim, at, &s->pos, (uint16_t)total, 'x', ANIM_SLIDE_X, ANIM_X, 0x82E24);
        else tag_slide(s->anim, at, &s->pos, (uint16_t)total, 'y', ANIM_SLIDE_Y, ANIM_Y, 0x82E34);
        return;
    }
    uint16_t n = (uint16_t)script_number(s);
    if (sign) U16(axis == 'x' ? TAG_MOVE_X : TAG_MOVE_Y) = (uint16_t)(n * sign);
    else U16(axis == 'x' ? TAG_POS_X : TAG_POS_Y) = n;
}

/* One tag; s->pos is on its first letter (a..z). */
static void script_tag(struct script *s, int16_t total) {
    char c = (char)script_char(s);
    s->pos++;
    ICOUNT(26);
    if (strchr("abcjmopsuz", c)) ICOUNT(21);
    switch (c) {
    case 'a': script_tag_a(s); break;
    case 'b': script_tag_b(s); break;
    case 'c': script_tag_c(s); break;
    case 'd': U16(TAG_GO_TO) = (uint16_t)script_number(s); break;
    case 'e': U16(TAG_AT_OPPONENT) = 1; break;
    case 'f': U8(TAG_DRAW) ^= 4; break;
    case 'g': U16(TAG_GROUND) = 1; break;
    case 'h': U16(TAG_STOP) = 1; break;
    case 'i': U16(TAG_I) = 1; break;
    case 'j': script_tag_j(s); break;
    case 'k': U16(TAG_DAMAGE) = (uint16_t)script_number(s); break;
    case 'l': U16(TAG_SOUND_VOLUME) = (uint16_t)script_number(s); break;
    case 'm': script_tag_m(s); break;
    case 'n': U16(TAG_HARMLESS) = 1; break;
    case 'o':
        c = (char)script_char(s);
        if (c != 'x' && c != 'y') break;
        s->pos++;
        U16(c == 'x' ? TAG_OFFSET_X : TAG_OFFSET_Y) = (uint16_t)script_number(s);
        break;
    case 'p': script_tag_p(s); break;
    case 'q': U16(TAG_COUNT) = (uint16_t)script_number(s); break;
    case 'r': U8(TAG_DRAW) ^= 1; break;
    case 's': script_tag_s(s); break;
    case 't': U16(TAG_SOUND_IF_HIT) = 1; break;
    case 'u': script_tag_u(s); break;
    case 'v':
        if (script_char(s) == 's') {
            s->pos++;
            tag_set(script_char(s) == 'x' ? TAG_VSX : TAG_VSY);
            s->pos++;
        }
        U16(TAG_VELOCITY) = 1;
        break;
    case 'w': U16(TAG_BEHIND) = 1; break;
    case 'x': case 'y': script_tag_axis(s, total, c); break;
    case 'z': script_tag_z(s); break;
    }
}

/* The sprite of an animation at a tick is known: remember it and work out the values that
   change during its `duration`, of which `elapsed` ticks have passed. */
static void script_show_letter(struct script *s, uint8_t letter, int16_t elapsed, int16_t duration) {
    ICOUNT(36);
    U16(s->anim + ANIM_FLAGS) = (uint16_t)((U16(s->anim + ANIM_FLAGS) & 0xFFE0) | (letter & 0x1F));
    if ((letter & 0x1F) == 'Z' - 'A') U8(s->anim + ANIM_FLAGS) |= 0x80;
    if (s->blend_start) {
        ICOUNT(13);
        U16(TAG_BLEND_VALUE) = (uint16_t)(elapsed * (I16(TAG_BLEND_VALUE) - s->blend_start) / duration + s->blend_start);
    }
    if (!s->tint_count || !(U8(g_video_options) & 1)) return;
    ICOUNT(25);
    int32_t from = U8(g_screen + 19), to = U8(g_screen + 18);
    uint8_t level = (uint8_t)(elapsed * (to - from) / duration + from);
    U8(g_screen + 18) = level;
    if ((U8(g_replay_flags) & 0x10) && U8(g_brightness) > 60 && !s->tint_target) {
        gptr color = g_robot_palette + 3u * U8(g_screen + 20);
        bool black = !U8(g_screen + 20);
        ICOUNT(24);
        palette_tint(g_screen, black ? 0 : U8(color), black ? 0 : U8(color + 1), black ? 0 : U8(color + 2), level,
                     s->tint_first, s->tint_count, s->tint_mode);
        if (!s->tint_mode) flash_note(level, s->tint_count);
        if (!black) glow_flash_note(level, s->tint_count);
    }
    if (s->tint_target) palette_fade_shades(g_screen, U8(g_screen + 18));
    U8(g_replay_flags) &= 0xEF;
}

/* The position of a slide (see tag_slide) at `tick`. */
static void anim_slide(gptr a, int32_t tick, uint32_t slide, uint32_t coordinate) {
    int32_t t0 = I16(a + slide), t1 = I16(a + slide + 2), v0 = I16(a + slide + 4), v1 = I16(a + slide + 6);
    if (!v0) return;
    ICOUNT(18);
    U16(a + coordinate) = (uint16_t)((tick - t0) * (v1 - v0) / (t1 - t0) + v0);
}

/* Run an animation's script up to `tick` (which wraps around at its length): sets the letter
   shown in +0x1DC, the position while it slides, and the tag globals above. */
void anim_run_script(gptr a, int32_t tick_arg) {
    int16_t tick = (int16_t)tick_arg, total = 0;
    struct script s = {.anim = a, .text = U32(a + ANIM_SCRIPT), .players = U32(g_player1) && U32(g_player2)};
    U16(TAG_DRAW) = 0;
    U8(a + ANIM_FLAGS) |= 0x20;
    U32(TAG_SOUND) = 0;
    int16_t len = (int16_t)strlen(gstr(s.text));
    ICOUNT(290 + len);
    tag_state_reset();
    if (!U16(a + ANIM_LENGTH)) U16(a + ANIM_LENGTH) = 1;
    int16_t t = (int16_t)(tick % I16(a + ANIM_LENGTH));
    if (!U32(0x8E4BC)) {                /* skip the letters that are over by then */
        gptr total_out = stack_alloc(4);
        U32(total_out) = 0;
        s.pos = (int16_t)anim_string_seek(a, t, total_out);
        total = I16(total_out);
        stack_free(4);
    }
    U32(SCRIPT_TAIL) = s.text + (uint32_t)(int32_t)s.pos;
    U8(a + ANIM_FLAGS) &= 0x7F;
    anim_slide(a, tick, ANIM_SLIDE_X, ANIM_X);
    anim_slide(a, tick, ANIM_SLIDE_Y, ANIM_Y);
    bool cut = false;
    while (s.pos < 1000 && s.pos < len && !cut) {
        uint8_t c = script_char(&s);
        if (c >= 'a' && c <= 'z') {
            script_tag(&s, total);
            continue;
        }
        cut = true;                     /* a duration of 10 characters or more ends the script */
        for (int16_t i = 0; i < 10; i++) {
            ICOUNT(33);
            U16(SCRIPT_FRAME + i) = U16(s.text + (uint32_t)(s.pos + i));
            if (U8(SCRIPT_FRAME + 1 + i) != '-' && s.pos + i <= len) continue;
            U8(SCRIPT_FRAME + 1 + i) = 0;
            s.pos += i + 2;
            cut = false;
            break;
        }
        ICOUNT(80);
        if (total != t && !(t == 1 && total == 0) && !(U8(g_screen_busy) & 1)) U32(TAG_SOUND) = 0;
        int16_t elapsed = (int16_t)(t - total), duration = (int16_t)guest_atoi(SCRIPT_FRAME + 1);
        total = (int16_t)(total + duration);
        uint16_t letter = (uint16_t)(I8(SCRIPT_FRAME) - 'A');
        U16(0x82EA8) = letter;
        if (total > t) {                /* this is the letter shown */
            U32(TAG_TIME) = total < 0 ? 0 : (uint32_t)total;
            s.pos = 901;
            script_show_letter(&s, (uint8_t)letter, elapsed, duration);
            continue;
        }
        ICOUNT(83);                     /* over already: its tags no longer count */
        U16(TAG_DRAW) = 0;
        s.tint_count = 0;
        s.other = 0;
        U32(TAG_SOUND) = 0;
        U8(a + ANIM_FLAGS) &= 0xE0;
        memset(mem + 0x8E4D8, 0, 0x10);
        tag_state_reset();
    }
}

/* Interpret a move's script at tick `tick` and update the state its tags control: flags 2 and 8
   of +0x220, and the step counter in the low byte of +0x222 (steps left in the low nibble, the
   total in the high one). */
void move_run_script(gptr m, int32_t tick) {
    ICOUNT(22);
    anim_run_script(m, tick);
    U8(m + 0x220) &= 0xF5;
    if (tagged(TAG_AF)) U8(m + 0x220) |= 2;
    if (tagged(TAG_UE)) U8(m + 0x220) |= 8;
    int16_t count = I16(TAG_COUNT);
    if (!count) return;
    ICOUNT(35);
    uint8_t left = U8(m + 0x222) & 0x0F;
    if (left < count - 1) left = (uint8_t)((count - 1) & 0x0F);
    if ((count & 0x0F) == 1) left = 0;
    U8(m + 0x222) = (uint8_t)(count << 4) | left;
    U8(m + 0x220) &= 0xFE;
}

/* Run the script of a robot's move `move`. When that changes the number of steps, the opponent
   forgets the move that hit it. */
void har_run_move_script(gptr har, int32_t move, int32_t tick) {
    ICOUNT(35);
    U8(0x8726A) = (U16(har + 0x942) >> 14) & 1;
    gptr m = har + 0x970 + (uint32_t)(int16_t)move * 0x230;
    move_run_script(m, tick);
    if (U16(TAG_COUNT) && ((U16(m + 0x222) >> 4) & 0xF) != I16(TAG_COUNT)) U32(U32(har + 0xF8) + 0x96C) = 0;
}

static int32_t point_coordinate(uint16_t v) { return (int16_t)(uint16_t)(v << 6) >> 6; }

/* Does an animation at (x, y) touch a robot at tick `tick`? Its collision points for the
   sprite shown (x and y in the low 10 bits of two words, the sprite in the high 6 of the
   second) are looked up in the frame: colours 1..47 belong to player 1's robot, 48..95 to
   player 2's. `players`: 0 = either, 1 = only player 2, 2 = only player 1. `flip` bit 0
   mirrors the points; the script can flip them too.
   Returns 1 or 2 for the player touched, or 0; a robot counts only with flag 0x40 of +0x941 and
   without flag 8 of +0x5C. The point is left at 0x8E4E4. Independently, the last point on a
   colour the screen marks as special (+0x20) is left with its mark at 0x8E4DA and 0x8E4E0. */
int16_t anim_hit_test(gptr a, int32_t x_arg, int32_t y_arg, int32_t tick, uint32_t players, uint32_t flip) {
    int16_t x = (int16_t)x_arg, y = (int16_t)y_arg, result = 0;
    int32_t low = 1, high = 1;
    ICOUNT(50);
    U8(0x8E4DA) = 0;
    U16(0x8E4E4) = 0;
    U16(0x8E4E6) = 0;
    anim_run_script(a, tick);
    bool mirrored = (flip ^ U16(TAG_DRAW)) & 1;
    switch ((uint8_t)players) {
    case 0: low = 1, high = 96; break;
    case 1: low = 48, high = 96; break;
    case 2: low = 1, high = 48; break;
    }
    gptr point = U32(a + ANIM_POINTS);
    for (int16_t i = 0; i < U16(a + 8); i++, point += 4) {
        ICOUNT(18);
        if (U16(point + 2) >> 10 != (U16(a + ANIM_FLAGS) & 0x1F)) continue;
        ICOUNT(38);
        int32_t px = point_coordinate(U16(point)), py = point_coordinate(U16(point + 2)) + y;
        int32_t seen_x = x + (mirrored ? -(px + 1) : px);
        uint8_t color = screen_get_pixel(g_screen, (uint32_t)seen_x, (uint32_t)py);
        uint8_t mark = U8(U32(g_buttons) + 0x20 + color);
        if (mark) {
            ICOUNT(24);
            U8(0x8E4DA) = mark;
            U16(0x8E4E0) = (uint16_t)seen_x;
            U16(0x8E4E2) = (uint16_t)py;
        }
        if (color >= high || color < low) continue;
        ICOUNT(30);
        U16(0x8E4E4) = (uint16_t)(x + (mirrored ? -px : px));
        U16(0x8E4E6) = (uint16_t)py;
        if (color && color < 48) result = 1;
        if (color >= 48 && color < 96) result = 2;
        break;
    }
    if (result) {
        gptr har = U32(g_player1 + 4 * (uint32_t)(result - 1));
        if (!(U8(har + 0x941) & 0x40) || (U8(har + 0x5C) & 8)) result = 0;
    }
    return result;
}
