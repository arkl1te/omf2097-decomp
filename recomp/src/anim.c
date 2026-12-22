/* aobject.cpp - animations and their script strings, rewritten from the recompiled code (in progress).
 *
 * An animation has up to 25 sprites and a script: letters (the sprite to show) each preceded by
 * tags and followed by a duration in ticks, separated by '-'. Robot moves (0x230 bytes) and
 * screen buttons (0x1F8 bytes) both begin with one and add fields of their own. */
#include "guest.h"

/* Array element descriptions (size, constructor, destructor) of the C++ runtime. */
#define TYPE_SPRITE 0x49240u
#define TYPE_MOVE 0x1B050u

#define ANIM_X 0x000            /* int16 */
#define ANIM_Y 0x002            /* int16 */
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
    U16(a + ANIM_LENGTH) = 0;
    mem_free(U32(a + ANIM_SCRIPT));
    U32(a + ANIM_SCRIPT) = mem_alloc((uint32_t)strlen(gstr(script)) + 1);
    if (U32(a + ANIM_SCRIPT)) gstrcpy(U32(a + ANIM_SCRIPT), script);
    int16_t len = (int16_t)strlen(gstr(U32(a + ANIM_SCRIPT))), at = 0;
    gptr digits = stack_alloc(12);
    U32(digits + 8) = 0;
    while (at < 900 && at < len) {
        gptr s = U32(a + ANIM_SCRIPT);
        while (!is_letter(I8(s + at))) at++;
        at++;
        int16_t used = copy_duration(s + at, len - at, digits);
        at += used;
        U16(a + ANIM_LENGTH) += (uint16_t)guest_atoi(digits);
        if (!used) break;
    }
    stack_free(12);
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
    int16_t n = 0;
    int32_t value = read_number(s, &n, 0x82E10);
    U16(pos) += (uint16_t)n;
    return value;
}

/* The tags "x=N" and "y=N" move the animation: from N at tick `time` to the value of the next
   such tag in the script `s` (which starts at N) at the tick it is reached. Without another one
   the position just changes to N. `slide` receives the start (not set here) and end tick and
   the start and end position. */
static void tag_slide(gptr a, gptr s, gptr pos, int32_t time, char axis, uint32_t slide, uint32_t coordinate, gptr digits) {
    int16_t len = (int16_t)strlen(gstr(s)), at = 0;
    U16(a + slide + 4) = (uint16_t)read_number(s, &at, digits);
    U16(pos) += (uint16_t)at;
    while (at < 1000 && at < len) {
        for (;; at++) {
            int8_t c = I8(s + at);
            if (c >= 'A' && (c <= 'Z' || at >= 2000)) break;
            if (c == axis && U8(s + at + 1) == '=') {
                at += 2;
                U16(a + slide + 6) = (uint16_t)read_number(s + at, &at, 0x82E10);
                U16(a + slide + 2) = (uint16_t)time;
                return;
            }
        }
        at++;
        at += copy_duration(s + at, len - at, digits);
        time += guest_atoi(digits);
    }
    uint16_t value = U16(a + slide + 4);
    U16(a + slide + 4) = 0;
    U16(a + slide) = 0;
    U16(a + coordinate) = value;
}

void anim_tag_x(gptr a, gptr s, gptr pos, int32_t time) { tag_slide(a, s, pos, time, 'x', ANIM_SLIDE_X, ANIM_X, 0x82E24); }
void anim_tag_y(gptr a, gptr s, gptr pos, int32_t time) { tag_slide(a, s, pos, time, 'y', ANIM_SLIDE_Y, ANIM_Y, 0x82E34); }

#define TAG_COUNT 0x84840u      /* int16, set by a script tag: how many steps the move's counter has */

/* Interpret a move's script at tick `tick` and update the state its tags control: flags 2 and 8
   of +0x220, and the step counter in the low byte of +0x222 (steps left in the low nibble, the
   total in the high one). */
void move_run_script(gptr m, int32_t tick) {
    ICOUNT(22);
    call_guest(anim_run_script, m, (uint32_t)(int32_t)(int16_t)tick, 0, 0);
    U8(m + 0x220) &= 0xF5;
    if (U8(0x847F0) & 4) U8(m + 0x220) |= 2;
    if (U8(0x8483A) & 0x20) U8(m + 0x220) |= 8;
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
    call_guest(anim_run_script, a, (uint32_t)(int32_t)(int16_t)tick, 0, 0);
    bool mirrored = (flip ^ U16(0x84984)) & 1;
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
