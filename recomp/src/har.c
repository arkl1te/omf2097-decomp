/* Robots (HARs) in a fight: movement, input and the values of their moves, rewritten from the
 * recompiled code (in progress). Positions and speeds are 24.8 fixed point. */
#include "guest.h"

#define HAR_STATE 0x4C          /* uint8: current move */
#define HAR_INPUT 0x4E          /* uint8: who controls it, 9 = the network */
#define HAR_TICK 0x98           /* uint32: ticks into the current move */
#define HAR_X 0xA8
#define HAR_Y 0xAC
#define HAR_SPEED_Y 0xB0
#define HAR_SPEED_X 0xB4
#define HAR_OPPONENT 0xF8       /* gptr */
#define HAR_QUEUE 0x110         /* queued inputs, one dword each */
#define HAR_QUEUED 0x8E0        /* uint8: how many */
#define HAR_FACING 0x940        /* bit 1: faces left */
#define HAR_FLAGS 0x941         /* bit 4: see hars_push_apart, bit 7: on the ground */
#define HAR_SIDE 0x942          /* uint16, bit 14: second player's robot */
#define HAR_HIT_BY 0x96C        /* gptr: the opponent's move that hit it */
#define HAR_MOVES 0x970

#define MOVES 70
#define MOVE(har, i) ((har) + HAR_MOVES + (uint32_t)(i) * 0x230)
#define MOVE_FLAGS 0x1DC        /* bit 5: its script is running, bit 6: loaded */
#define MOVE_CATEGORY 0x1F1     /* uint8 */
#define MOVE_POWER 0x1F5        /* uint8 */
#define MOVE_KEYS 0x1F9         /* input string */
#define MOVE_NEXT 0x224         /* bits 0..6: move linked to this one */
#define MOVE_VALUE 0x228        /* int32: grows with the pilot's and robot's levels, shrinks with each hit */

static uint32_t har_side(gptr har) { return (U16(har + HAR_SIDE) >> 14) & 1; }
static gptr har_pilot(gptr har) { return U32(g_pilot1 + 4 * har_side(har)); }

/* Construct a robot for player 1 (second = 0) or 2. */
gptr har_init(gptr har, uint32_t second_arg) {
    ICOUNT(18730);
    uint32_t second = second_arg & 1;
    har = call_guest(w_array_construct, har + HAR_MOVES, MOVES, 0x1B050, 0) - HAR_MOVES;
    memset(mem + har, 0, 0xA294);
    U32(har + 0x48) = 0x19;
    U32(har + 0xD4) = 0x140;
    U32(har + 0xDC) = 0xC8;
    U8(har + HAR_STATE) = 0x0B;
    U8(har + 0x4D) = 0xFF;
    U8(har + 0x932) = 4;
    U16(har + HAR_SIDE) = (uint16_t)(second << 14);
    U8(har + 0x969) = (uint8_t)second;
    har_set_controller(har);
    return har;
}

/* Work out what each of a robot's moves is worth: its base value plus a bonus from the pilot
   and robot levels (int16 at +0xCA..+0xD4 of the pilot) that apply to its category (moves with a key
   sequence count as category 11), and at +0x214 a percentage of 100 * (2/3)^n for the n flags
   among bits 0..14 of +0x1E4. */
void har_init_move_values(gptr har) {
    ICOUNT(21 + 9 * MOVES);
    for (int16_t i = 0; i < MOVES; i++) {
        gptr m = MOVE(har, i), pilot = har_pilot(har);
        if (!(U8(m + MOVE_FLAGS) & 0x40)) continue;
        uint32_t category = U8(m + MOVE_CATEGORY), len = (uint32_t)strlen(gstr(m + MOVE_KEYS));
        ICOUNT(276 + len);
        if (len > 2) category = 11;
        int32_t bonus = 0;
        switch (category) {
        case 2: bonus = I16(pilot + 0xCA) * 9 + 10; break;
        case 11: bonus = I16(pilot + 0xCC) * 3; break;
        case 7: bonus = I16(pilot + 0xCE) * 3 + 10; break;
        case 4: bonus = I16(pilot + 0xD0) * 3; break;
        case 6: bonus = I16(pilot + 0xD2) * 3; break;
        case 5: bonus = I16(pilot + 0xD4) * 3; break;
        }
        I32(m + MOVE_VALUE) += bonus;
        U8(m + 0x214) = 100;
        for (int bit = 0; bit < 15; bit++)
            if (U16(m + 0x1E4) >> bit & 1) ICOUNT(9), U8(m + 0x214) = (uint8_t)(U8(m + 0x214) * 2 / 3);
    }
}

/* Lower the value of move `move` (from 15 up) by (damage + 5) * the pilot's factor at +0xE0 / 4,
   and do the same for the moves linked to it. */
void har_wear_move(gptr har, int32_t move, int32_t damage) {
    ICOUNT(8);
    while (move > 0 && move < MOVES) {
        ICOUNT(15);
        if (move >= 15) {
            ICOUNT(13);
            uint32_t f = call_guest(w_int_to_float, (uint32_t)(damage + 5), 0, 0, 0);
            f = call_guest(w_float_mul, f, U32(har_pilot(har) + 0xE0), 0, 0);
            I32(MOVE(har, move) + MOVE_VALUE) -= (int32_t)call_guest(w_float_to_int, f, 0, 0, 0) >> 2;
        }
        int32_t next = U8(MOVE(har, move) + MOVE_NEXT) & 0x7F;
        if (!next || next == move || (U8(MOVE(har, next) + MOVE_NEXT) & 0x7F) == move) return;
        move = next;
    }
}

/* Start a robot's move: on the ground, first turn to face an opponent more than 4 pixels behind. */
void har_start_move(gptr har, uint32_t move_arg) {
    ICOUNT(76);
    int16_t move = (int16_t)move_arg;
    gptr opponent = U32(har + HAR_OPPONENT);
    if (!U32(0x8E4C0)) {
        if (U8(har + HAR_FLAGS) & 0x80) {
            int32_t x = I32(har + HAR_X), other = I32(opponent + HAR_X);
            if ((U8(har + HAR_FACING) & 2) && other - 0x400 > x) U8(har + HAR_FACING) &= 0xFD;
            if (!(U8(har + HAR_FACING) & 2) && other + 0x400 < x) U8(har + HAR_FACING) |= 2;
        }
        gptr pilot = har_pilot(har);                    /* a 12-bit count of moves made */
        U16(pilot + 0xA4) = (U16(pilot + 0xA4) & 0xF000) | ((U16(pilot + 0xA4) + 1) & 0x0FFF);
    }
    U8(har + HAR_STATE) = (uint8_t)move;
    U8(har + 0x942) &= 0xFE;
    U32(har + HAR_TICK) = 0;
    U8(MOVE(har, U8(har + HAR_STATE)) + 0x222) &= 0xF0;
    gptr m = MOVE(har, move);
    U8(m + 0x222) = 0x10;
    U8(m + 0x220) &= 0xFE;
    U8(har + 0x945) &= 0x1F;
    U8(har + 0x942) &= 0xF7;
    U8(har + 0x946) &= 0xF0;
    af_moves_clear_flag10(opponent);
    if (U8(m + MOVE_KEYS) == 'P') U32(har + 0x920) = 0;
    if (U8(m + MOVE_KEYS) == 'K') U32(har + 0x924) = 0;
    if (U8(m + MOVE_CATEGORY) == 2) {
        U8(har + HAR_FLAGS) |= 0x10;
        if (U8(opponent + HAR_STATE) == 3) U32(opponent + 0x88) = 0;
    } else {
        U32(opponent + HAR_HIT_BY) = 0;
        U8(opponent + 0x93D) &= 0xFE;
    }
}

/* Throw a robot into the air (move 9) at speed (forward, vertical), scaled by its factors at
   +0xCC and +0xC8, with `script` (0: the current one) as the animation. */
void har_launch(gptr har, int32_t forward, int32_t vertical, gptr script) {
    ICOUNT(38);
    int32_t direction = U8(har + HAR_FACING) & 2 ? -1 : 1;
    U8(har + HAR_STATE) = 9;
    if (script) {
        anim_set_script(MOVE(har, 9), script);
        U32(har + HAR_TICK) = 0;
    }
    I32(har + HAR_SPEED_Y) = (int32_t)((int64_t)((int32_t)(int16_t)vertical * 256) * I32(har + 0xC8) >> 8);
    I32(har + HAR_SPEED_X) = (int32_t)((int64_t)((int32_t)(int16_t)forward * direction * 256) * I32(har + 0xCC) >> 8);
    U8(har + 0x942) |= 8;
    U8(har + 0x943) &= 0x7F;
}

/* A robot has gone `depth` past a wall while the opponent may be hitting it: push the opponent
   away from the wall (`away`: +1 from the left one, -1 from the right one). */
static void har_push_opponent(gptr har, int32_t depth, int32_t away) {
    gptr opponent = U32(har + HAR_OPPONENT), hit = U32(har + HAR_HIT_BY);
    uint8_t state = U8(har + HAR_STATE);
    bool hit_running = hit && (U8(hit + MOVE_FLAGS) & 0x20);
    bool grounded = U8(har + HAR_FLAGS) & 0x80;
    if (state == 5 || state == 6) {
        if (hit_running) I32(opponent + HAR_X) += away * depth;
        return;
    }
    if (state != 9) return;
    if (U8(opponent + HAR_FLAGS) & 0x10) I32(opponent + HAR_X) += away * depth;
    if (!hit_running || !(U8(opponent + HAR_FLAGS) & 0x80)) return;
    if (grounded) {
        I32(opponent + HAR_X) += away * (depth / 2 + 0x200);
        return;
    }
    /* With option bit 4, an airborne robot hit against the wall sends the opponent sliding back
       once per hit, by a third of the move's power (at most 9 pixels a tick). */
    uint8_t category = U8(hit + MOVE_CATEGORY);
    if (!(U8(g_options_hi) & 4) || category == 2 || category == 7 || U32(har + HAR_TICK) > 2) return;
    if ((U8(har + HAR_FLAGS) | U8(opponent + HAR_FLAGS)) & 0x10) return;
    if (!(U8(har + 0x93D) & 1)) I32(opponent + HAR_SPEED_X) = away * ((U8(hit + MOVE_POWER) + 15) / 3) * 256;
    if (away * I32(opponent + HAR_SPEED_X) > 9 * 256) I32(opponent + HAR_SPEED_X) = away * 9 * 256;
    U8(har + 0x93D) |= 1;
}

/* A robot in the air moving into a wall stops, unless its flag 0x20 of +0x93D is set. */
static void har_stop_at_wall(gptr har, void (*wall_flash)(int32_t)) {
    wall_flash(I32(har + HAR_SPEED_X) >> 8);
    if (!(U8(har + 0x93D) & 0x20)) I32(har + HAR_SPEED_X) = 0;
}

/* Keep a robot between the walls (x = 20 and 299, or 300 on the ground). */
void har_clamp_to_arena(gptr har) {
    int32_t left = 20 << 8, right = (U8(har + HAR_FLAGS) & 0x80 ? 300 : 299) << 8;
    ICOUNT(21);
    if (U8(har + 0x942) & 0x80) return;
    if (I32(har + HAR_X) < left) {
        ICOUNT(22);
        har_push_opponent(har, left - I32(har + HAR_X), 1);
        I32(har + HAR_X) = left;
        if (!(U8(har + HAR_FLAGS) & 0x80) && I32(har + HAR_SPEED_X) < 0 && U8(har + HAR_STATE) != 9)
            ICOUNT(38), har_stop_at_wall(har, button20_start);
    }
    if (I32(har + HAR_X) > right) {
        ICOUNT(22);
        har_push_opponent(har, I32(har + HAR_X) - right, -1);
        I32(har + HAR_X) = right;
        if (!(U8(har + HAR_FLAGS) & 0x80) && I32(har + HAR_SPEED_X) > 0 && U8(har + HAR_STATE) != 9)
            ICOUNT(38), har_stop_at_wall(har, button21_start);
    }
}

static int32_t distance(gptr a, gptr b, uint32_t field) {
    int32_t d = I32(a + field) - I32(b + field);
    return (d < 0 ? -d : d) >> 8;
}

/* Two robots, at least one on the ground and neither with flag 0x10 (nor beaten: the pilots'
   +0x108), may not stand closer than 30 pixels unless the lower one's height (+0x8E4) separates
   them vertically: move both apart a pixel at a time. */
void hars_push_apart(gptr a, gptr b) {
    int32_t height = U8((I32(a + HAR_Y) < I32(b + HAR_Y) ? b : a) + 0x8E4);
    ICOUNT(19);
    if (!((U8(a + HAR_FLAGS) | U8(b + HAR_FLAGS)) & 0x80)) return;
    if (I16(U32(g_pilot1) + 0x108) < 0 || I16(U32(g_pilot2) + 0x108) < 0) return;
    for (;;) {
        ICOUNT(24);
        if (distance(a, b, HAR_X) >= 30 || distance(a, b, HAR_Y) >= height) return;
        if ((U8(a + HAR_FLAGS) | U8(b + HAR_FLAGS)) & 0x10) return;
        int32_t step = I32(a + HAR_X) < I32(b + HAR_X) ? -0x100 : 0x100;
        I32(a + HAR_X) += step;
        I32(b + HAR_X) -= step;
        har_clamp_to_arena(a);
        har_clamp_to_arena(b);
        IRQ_POLL_AT(0x1125Bu);
    }
}

/* Queue an input for a robot (bit 0 punch, bit 1 kick, direction in bits 4..7) unless it equals
   the last one queued. Inputs of a robot not controlled over the network go out as events, and
   the time of the last change of direction is kept at +0x44. */
void har_queue_input(gptr har, uint32_t input) {
    uint32_t count = U8(har + HAR_QUEUED);
    ICOUNT(34);
    if (count && !((U32(har + HAR_QUEUE + 4 * (count - 1)) ^ input) & 0xFF)) {
        ICOUNT(24);
        return;
    }
    ICOUNT(16);
    U32(har + HAR_QUEUE + 4 * count) = input;
    U8(har + HAR_QUEUED)++;
    if (U8(har + HAR_INPUT) == 9 || U8(g_playing)) return;
    gptr data = stack_alloc(4);
    U32(data) = input;
    event_send(2, U8(har + 0x969), data);
    if ((U32(har + 0x34) ^ U32(data)) & 0xF0) U32(har + 0x44) = (uint32_t)get_ticks();
    stack_free(4);
    /* The original drops the oldest of 499 queued inputs here, which an 8-bit count never reaches. */
}

/* The same with left and right as seen by the robot. */
void har_queue_mirrored_input(gptr har, uint32_t input) {
    gptr state = stack_alloc(4);
    ICOUNT(12);
    U32(state) = input;
    har_mirror_direction(har, state);
    har_queue_input(har, U32(state));
    stack_free(4);
}

/* Enter a move's key sequence for a computer-controlled robot. Sequences are stored last key
   first: digits are directions on the numeric keypad, P and K punch and kick. */
void har_press_keys(gptr har, gptr keys) {
    /* Direction codes by digit. 7 gives the same as 8, unlike in the player's controls. */
    static const uint8_t direction[10] = {0, 0x60, 0x50, 0x40, 0x70, 0, 0x30, 0x80, 0x80, 0x20};
    uint8_t input = 0;
    ICOUNT(24 + 45);
    for (int32_t i = (int32_t)strlen(gstr(keys)) - 1; i >= 0; i--) {
        uint8_t key = U8(keys + i);
        ICOUNT(30);
        if (key == 'P') input |= 1;
        else if (key == 'K') input |= 2;
        else if (key >= '1' && key <= '9') input = (input & 0x0F) | direction[key - '0'];
        har_queue_mirrored_input(har, input);
    }
}

/* Checksum of a robot, to compare both sides of a network game or a recording with the game. */
uint32_t har_checksum(gptr har) {
    ICOUNT(556);
    static const struct { uint16_t offset, size; } fields[] = {
        {0x30, 2}, {0x906, 2}, {0x90, 4}, {0xD0, 1}, {0xB8, 4}, {0xBC, 4}, {0xC0, 4}, {0xC4, 4}, {0x8E2, 1}, {0x8E3, 1},
    };
    uint32_t sum = data_checksum(har_pilot(har) + 0x10A, 2);
    for (int32_t i = 0; i < MOVES; i++)
        if (U8(MOVE(har, i) + MOVE_FLAGS) & 0x40) sum ^= move_checksum(MOVE(har, i));
    for (unsigned i = 0; i < sizeof fields / sizeof *fields; i++) sum ^= data_checksum(har + fields[i].offset, fields[i].size);
    return sum;
}
