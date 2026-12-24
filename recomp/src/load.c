/* afover.cpp and backover.cpp - loading robots (FIGHTR0.AF to FIGHTR10.AF) and screens (.BK), rewritten from the
 * recompiled code. Both files are lists of animations with their numbers, read until one has a number too high.
 *
 * Pictures that are the same in several animations are stored once: see record_read. */
#include "float.h"
#include "har.h"

/* Keep the connection to the other player alive with every tenth animation. */
static void loaded_one(int32_t *until_frame) {
    ICOUNT(8);
    if (--*until_frame) return;
    ICOUNT(6);
    net_end_frame();
    *until_frame = 10;
    U32(g_net_frame)++;
}

static bool at_end(uint32_t fd) { return (int32_t)call_guest(w_tell, fd, 0, 0, 0) >= (int32_t)call_guest(w_filelength, fd, 0, 0, 0); }
static void read_to(uint32_t fd, gptr to, uint32_t size) { call_guest(w_read, fd, to, size, 0); }

/* The file `name` for reading; `line` and `file` are for the error if it is missing. */
static uint32_t open_file(gptr name, uint32_t line, gptr file) {
    int32_t fd = (int16_t)call_guest_cdecl(w_sopen, 2, name, 0x200 /* binary, to read */);
    ICOUNT(12);
    call_guest(w_lseek, (uint32_t)fd, 0, 0, 0);
    if (fd == -1) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0xA8), name);
        fatal_error(g_message_buffer, line, file);
    }
    return (uint32_t)fd;
}

/* ---- robots ------------------------------------------------------------------------------------------------------- */

/* The next move in the file, into its place among the robot's moves. */
static void move_load(gptr m, uint32_t fd) {
    ICOUNT(75);
    anim_load(m, (int32_t)fd);
    read_to(fd, m + 0x1E4, 0x2A);
    U8(m + MOVE_SCORE) *= 4;
    gptr length = stack_alloc(4);                           /* int16: of the script for the robot that is hit */
    read_to(fd, length, 2);
    U32(m + MOVE_VICTIM) = 0;
    if (U16(length)) {
        ICOUNT(20);
        U32(m + MOVE_VICTIM) = mem_alloc((uint32_t)(int32_t)I16(length));
        if (U32(m + MOVE_VICTIM)) read_to(fd, U32(m + MOVE_VICTIM), (uint32_t)(int32_t)I16(length));
    }
    stack_free(4);

    if (U8(m + MOVE_CATEGORY) == CAT_THROW && !(U8(m + MOVE_NEEDS) & 2)) {
        ICOUNT(18);
        int32_t range = U8(m + MOVE_RANGE) * I16(g_throw_range) / 100;
        U8(m + MOVE_RANGE) = (uint8_t)((int16_t)range > 255 ? 255 : range);
    }
    if (U16(g_block_damage)) {
        ICOUNT(22);
        U8(m + MOVE_BLOCK_DAMAGE) = (uint8_t)(U8(m + MOVE_POWER) * I16(g_block_damage) / 100);
        if (!U8(m + MOVE_BLOCK_DAMAGE)) U8(m + MOVE_BLOCK_DAMAGE) = 1;
    }
}

/* What the pilot's agility and endurance make of the robot: a value times (`ability` + `base`) / `divisor`. As in the
   original everything goes through floats, which round. */
static float agility_factor(gptr har, double base) { return flt_from_dbl(dbl_add(dbl_from_uint(pilot_agility(har_pilot(har))), base)); }
static void scale_by_agility(gptr har, uint32_t field, double base, double factor) {
    ICOUNT(38);
    float agility = agility_factor(har, base);
    float value = flt_from_dbl(dbl_mul(dbl_from_int(I32(har + field)), 1 / 256.0));
    U32(har + field) = (uint32_t)dbl_to_fixed(dbl_mul(dbl_from_flt(flt_mul(value, agility)), factor));
}
static int32_t from_agility(gptr har, double base, double factor) {
    ICOUNT(24);
    return dbl_to_fixed(dbl_mul(dbl_add(dbl_from_uint(pilot_agility(har_pilot(har))), base), factor));
}

/* The abilities outside tournaments: from the pilot only. */
static void apply_pilot(gptr har) {
    gptr pilot = har_pilot(har);
    int32_t endurance = (int32_t)pilot_endurance(pilot);
    ICOUNT(75);
    U16(pilot + PILOT_HEALTH_MAX) = (uint16_t)((endurance + 25) * I16(pilot + PILOT_HEALTH_MAX) / 35);
    U16(pilot + PILOT_HEALTH_MAX) = (uint16_t)dbl_to_int(dbl_mul(dbl_from_int(I16(pilot + PILOT_HEALTH_MAX)), 1.1));
    U16(pilot + PILOT_HEALTH) = U16(pilot + PILOT_HEALTH_MAX);
    U32(har + HAR_STUN_MAX) = (uint32_t)(I32(har + HAR_STUN_MAX) * (endurance + 16) / 23);
    double rate = dbl_mul(dbl_mul(dbl_add(dbl_from_uint((uint32_t)endurance), 30.0), 0.025), 1.2);
    U32(har + HAR_STUN_RATE) = (uint32_t)dbl_to_fixed(rate);
}

/* And in tournaments: also from the robot's upgrades. */
static void apply_pilot_and_upgrades(gptr har) {
    gptr pilot = har_pilot(har);
    int32_t endurance = (int32_t)pilot_endurance(pilot);
    uint32_t resistance = U16(pilot + PILOT_UPGRADES + 2) >> 10 & 0x1F;
    ICOUNT(115);
    U16(pilot + PILOT_HEALTH_MAX) = (uint16_t)((endurance + 25) * I16(pilot + PILOT_HEALTH_MAX) / 35 * 3);
    U16(pilot + PILOT_HEALTH) = (uint16_t)dbl_to_int(dbl_mul(dbl_from_int(I16(pilot + PILOT_HEALTH_MAX)), 1.5));
    U32(har + HAR_STUN_MAX) = (uint32_t)((endurance + 25) * I32(har + HAR_STUN_MAX) / 37);
    U32(har + HAR_STUN_MAX) = (uint32_t)(((int32_t)resistance + 2) * I32(har + HAR_STUN_MAX) / 3);
    double rate = dbl_mul(dbl_mul(dbl_add(dbl_from_uint(resistance), 3.0), 0.2), 0.9);
    rate = dbl_mul(rate, dbl_mul(dbl_add(dbl_from_uint((uint32_t)endurance), 30.0), 0.025));
    U32(har + HAR_STUN_RATE) = (uint32_t)dbl_to_fixed(rate);
}

static void apply_speeds(gptr har) {
    ICOUNT(20);
    U32(har + HAR_IDLE_SPEED) = (uint32_t)dbl_to_fixed(dbl_mul(dbl_from_flt(agility_factor(har, 20)), 1 / 30.0));
    scale_by_agility(har, HAR_WALK_FORWARD, 20, 1 / 30.0);
    scale_by_agility(har, HAR_WALK_BACK, 20, 1 / 30.0);
    scale_by_agility(har, HAR_JUMP, 35, 1 / 45.0);
    scale_by_agility(har, HAR_GRAVITY, 20, 1 / 30.0);
    U32(har + HAR_FLY_Y) = (uint32_t)from_agility(har, 35, 1 / 45.0);
    U32(har + HAR_FLY_X) = (uint32_t)from_agility(har, 20, 1 / 30.0);
}

/* The robot's armor, and the power of its arms and legs. */
static void apply_power(gptr har, bool upgrades) {
    gptr pilot = har_pilot(har);
    if (!upgrades) {
        FLT(har + HAR_POWER_ARMS) = FLT(har + HAR_POWER_LEGS) = FLT(har + HAR_ARMOR) = 1;
        return;
    }
    ICOUNT(48);
    uint32_t armor = U16(pilot + PILOT_UPGRADES + 2) >> 5 & 0x1F;
    int32_t arms = U16(pilot + PILOT_UPGRADES) & 0x1F, legs = U16(pilot + PILOT_UPGRADES) >> 5 & 0x1F;
    FLT(har + HAR_ARMOR) = flt_from_dbl(dbl_mul(dbl_add(dbl_from_uint(armor), 2.5), 0.25));
    FLT(har + HAR_POWER_ARMS) = flt_from_dbl(dbl_mul(dbl_from_int(arms + 3), 5 / 26.0));
    FLT(har + HAR_POWER_LEGS) = flt_from_dbl(dbl_mul(dbl_from_int(legs + 3), 5 / 26.0));
}

/* The settings of the GAMEPLAY menu and its advanced options, for fights that aren't part of a tournament. POWER 1 and 2
   weaken the other player's robot. */
static void apply_settings(gptr har) {
    bool second = U8(har + HAR_FLAGS3) & 0x40;
    gptr pilot = U32(second ? g_pilot2 : g_pilot1);
    ICOUNT(38);
    float jump = flt_from_dbl(dbl_mul(dbl_from_int(I32(har + HAR_JUMP)), 1 / 256.0));
    U32(har + HAR_JUMP) = (uint32_t)dbl_to_fixed(dbl_mul(dbl_from_flt(flt_mul(jump, flt_from_int(I16(g_jump_height)))), 0.01));
    U16(pilot + PILOT_HEALTH_MAX) = (uint16_t)(I16(g_vitality) * I16(pilot + PILOT_HEALTH_MAX) / 100);
    if (U8(g_match_kind) != MATCH || U8(U32(g_player2) + HAR_INPUT) == INPUT_COMPUTER) return;
    ICOUNT(18);
    int32_t power = U16(g_options_hi) >> (second ? 5 : 10) & 0x1F;
    U16(pilot + PILOT_HEALTH_MAX) = (uint16_t)(I16(pilot + PILOT_HEALTH_MAX) * (9 - power) / 4);
}

/* What the computer likes to do, from its pilot. */
static void apply_likes(gptr har) {
    gptr pilot = har_pilot(har);
    ICOUNT(68);
    har_init_move_values(har);
    U32(har + HAR_AI_SKILL) = (uint32_t)I16(pilot + PILOT_SKILL);
    U32(har + HAR_AI_BLOCKS) = (uint32_t)I16(pilot + PILOT_BLOCKS);
    U32(har + HAR_AI_JUMPS) = (uint32_t)I16(pilot + PILOT_LIKES_JUMPS);
    U32(har + HAR_AI_FORWARD) = (uint32_t)I16(pilot + PILOT_LIKES_FORWARD);
    U32(har + HAR_AI_BACK) = (uint32_t)I16(pilot + PILOT_LIKES_BACK);
    memset(mem + har + 0x29, 0, 3);
}

/* In a network game or a recording, announce the checksum of the robot, which is also stored at its start. */
static void send_checksum(gptr har) {
    if (!U8(g_net_mode) && !U8(g_recording) && !U8(g_playing)) return;
    ICOUNT(16);
    gptr data = stack_alloc(8);
    U8(data + 4) = U8(har + HAR_FLAGS3) & 0x40 ? 2 : 1;
    U32(data) = U32(har) = har_checksum(har);
    if (!U8(g_playing)) event_send(0x12, U8(g_local_player), data);
    stack_free(8);
}

/* Load the robot `model` from the file `name`, for the first or `second` player, and adapt it to its pilot. */
void har_load(gptr har, gptr name, uint32_t second, uint32_t model) {
    enum { SHARES_NOTHING = 0x0C /* .. 0x0E: scrap */ };
    ICOUNT(24);
    if (U8(g_net_lost)) return;
    uint32_t fd = open_file(name, 0xEE, 0x801A3 /* "afover.cpp" */);
    ICOUNT(90);
    U8(har + HAR_FLAGS3) &= 0xBF;
    U16(har + HAR_SIDE) |= (uint16_t)((second & 1) << 14);
    uint32_t progress = U16(g_load_progress);
    U8(har + HAR_PUSHED) |= 8;
    memset(mem + g_shared_headers, 0, 0x400);
    U32(g_shared_count) = 0;
    U32(g_records_loaded) = 0;
    read_to(fd, har + HAR_MODEL, 2);
    read_to(fd, har + HAR_DIR_REPEAT, 2);
    read_to(fd, har + HAR_STUN_MAX, 4);
    read_to(fd, har + HAR_JUMP_SPRITE, 1);
    read_to(fd, har_pilot(har) + PILOT_HEALTH_MAX, 2);
    read_to(fd, har + HAR_WALK_FORWARD, 4);
    read_to(fd, har + HAR_WALK_BACK, 4);
    read_to(fd, har + HAR_JUMP, 4);
    read_to(fd, har + HAR_GRAVITY, 4);
    read_to(fd, har + 0x8E2, 1);
    read_to(fd, har + 0x8E3, 1);
    memset(mem + g_shared_data, 0, 0x400);

    gptr number = stack_alloc(4);                           /* uint8: of the move */
    U8(number) = 0;
    for (int32_t until_frame = 10; !at_end(fd) && U8(number) < MOVES;) {
        loaded_one(&until_frame);
        ICOUNT(16);
        read_to(fd, number, 1);
        uint32_t move = U8(number);
        if (move >= MOVES) continue;
        ICOUNT(16);
        U16(g_load_progress) = (uint16_t)(progress + move);
        call_guest(w_tell, fd, 0, 0, 0);
        U8(g_skip_unsaved) = move < SHARES_NOTHING || move > SHARES_NOTHING + 2;
        move_load(MOVE(har, move), fd);
        progress_bar_update(g_screen);
    }
    stack_free(4);

    ICOUNT(23);
    read_to(fd, har + HAR_SOUNDS, 30);
    U16(g_load_progress) = (uint16_t)(progress + MOVES);
    note_free_memory();
    U8(har + HAR_PUSHED) &= 0xF7;
    U32(har + HAR_STUN_MAX) = (uint32_t)dbl_to_int(dbl_mul(dbl_from_int(I32(har + HAR_STUN_MAX)), 3.6));
    if (U8(g_match_kind) != TOURNAMENT) apply_settings(har);
    if (U8(g_match_kind) == MATCH) apply_pilot(har);
    else apply_pilot_and_upgrades(har);
    apply_speeds(har);
    apply_power(har, U8(g_match_kind) != MATCH);
    apply_likes(har);
    call_guest(w_close, fd, 0, 0, 0);
    ICOUNT(MOVES * 6);
    for (uint32_t i = 0; i < MOVES; i++) U8(MOVE(har, i) + MOVE_NUMBER) = (uint8_t)i;
    if (I16(har + HAR_MODEL) != (int32_t)model) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0xA8), name);
        fatal_error(g_message_buffer, 0x10A, 0x801AE /* "afover.cpp" */);
    }
    send_checksum(har);
}

/* ---- screens -------------------------------------------------------------------------------------------------------- */

static gptr button_sprite(gptr b, uint32_t i) { return b + BTN_SPRITES + i * 0x10; }

/* If another animation, already loaded, has as many pictures of the same sizes, use those instead of this one's. */
static void share_sprites(gptr screen, uint32_t number) {
    gptr b = BUTTON(screen, number);
    ICOUNT(26);
    for (uint32_t k = 0; k < BUTTONS; k++) {
        gptr other = BUTTON(screen, k);
        ICOUNT(13);
        if (k == number || !(U8(other + BTN_STYLE) & 0x40)) continue;
        bool same = U8(other + BTN_SPRITE_COUNT) == U8(b + BTN_SPRITE_COUNT);
        ICOUNT(10);
        for (uint32_t i = 0; i < U8(other + BTN_SPRITE_COUNT); i++) {
            ICOUNT(19);
            if (record_same_size(button_sprite(other, i), button_sprite(b, i))) continue;
            same = false;
            break;
        }
        if (!same) continue;
        for (uint32_t i = 0; i < U8(b + BTN_SPRITE_COUNT); i++) {
            gptr own = button_sprite(b, i);
            ICOUNT(18);
            if (!U8(own + SPRITE_SHARED)) {
                call_guest(w_free, U32(own), 0, 0, 0);
                U32(own) = U32(button_sprite(other, i));
            }
            U8(own + SPRITE_SHARED) = 1;
        }
    }
}

/* The next button or animation of a screen file, which has the number `number`. */
static void button_load(gptr screen, uint32_t number, uint32_t fd) {
    static const uint32_t bytes[] = {0x37F, 0x37D, 0x37E, 0x376};
    gptr b = BUTTON(screen, number);
    ICOUNT(100);
    for (uint32_t i = 0; i < 4; i++) read_to(fd, b + bytes[i], 1);
    read_to(fd, b + BTN_KIND, 2);
    read_to(fd, b + BTN_GROUP, 1);
    gptr length = stack_alloc(4);                           /* int16 */
    read_to(fd, length, 2);
    if (U16(length)) load_block(b + BTN_TEXT, fd, (uint32_t)(int32_t)I16(length));
    stack_free(4);
    anim_load(b + BTN_X, (int32_t)fd);
    share_sprites(screen, number);
    anim_run_script(b + BTN_X, 0);
    progress_bar_update(g_screen);
}

/* The palettes, each with its tables for mixing colours. An arena can have several, one of which is chosen by its hazards or
   time of day (bits 3..6 of ARENA_FLAGS). */
static void palettes_load(gptr screen, uint32_t fd) {
    enum { MIXING = 0x400, SHADES = 0xF00 };
    ICOUNT(45);
    read_to(fd, g_palettes_in_file, 1);
    if ((U16(screen + ARENA_FLAGS) >> 3 & 0xF) >= U8(g_palettes_in_file)) U8(screen + ARENA_FLAGS) &= 0x87;
    uint32_t wanted = U16(screen + ARENA_FLAGS) >> 3 & 0xF;
    for (uint8_t i = 0; i < U8(g_palettes_in_file); i++) {
        gptr palette = g_desert_palettes + i * (uint32_t)PALETTE_SIZE;
        ICOUNT(62);
        read_to(fd, palette, PALETTE_SIZE);
        if (i == wanted) {
            gmemcpy(g_robot_palette, palette, PALETTE_SIZE);
            read_to(fd, g_mixing_tables, MIXING);
            read_to(fd, g_box_shades, SHADES);
        } else {
            call_guest(w_lseek, fd, MIXING, 1, 0);
            call_guest(w_lseek, fd, SHADES, 1, 0);
        }
    }
}

/* The last six colours are always the same, for texts, boxes and the player's bars. */
static void set_fixed_colors(void) {
    enum { FIRST = 250 };
    static const uint8_t rgb[6][3] = {{0, 0, 42}, {0, 0, 60}, {0, 0, 22}, {0, 63, 0}, {0, 30, 0}, {20, 63, 20}};
    ICOUNT(50);
    U8(g_screen + 1) = U8(g_screen + 2) = 251;
    U8(g_screen + 3) = U8(g_screen + 4) = 250;
    U8(g_screen) = (uint8_t)palette_find_nearest(g_screen, 0x61, 0xFD, 0, 0, 25);
    memcpy(mem + g_robot_palette + FIRST * 3, rgb, sizeof rgb);
}

/* Load the file `name` into the screen: its buttons and animations, background, palette, sounds and music. */
void screen_load(gptr screen, gptr name) {
    enum { LOADING = 2 };                                   /* in ARENA_FLAGS */
    ICOUNT(20);
    if (U8(g_net_lost)) return;
    uint8_t skip_unsaved = U8(g_skip_unsaved);
    ICOUNT(80);
    lang_string(0);
    anim_table_new_frame(U32(g_anim_table));
    memset(mem + g_shared_headers, 0, 0x400);
    U8(g_skip_unsaved) = 0;
    uint32_t fd = open_file(name, 0xED, 0x801F9 /* "backover.cpp" */);
    uint32_t progress = U16(g_load_progress);
    if (U8(g_message_hidden)) message_show(0, 0);
    U32(g_screen_unused) = 0;
    U16(g_draw_flags) = 0;
    U8(g_draw_scale_x) = U8(g_draw_scale) = 100;
    U8(g_draw_level) = 0xFF;
    U8(g_draw_level + 1) = U8(g_draw_level + 2) = 0xFF;
    U8(screen + ARENA_FLAGS) |= LOADING;
    U32(g_fight_wait) = 130;
    read_to(fd, g_music_wanted, 4);
    read_to(fd, screen + 0x0D, 1);
    sounds_unload();
    read_to(fd, screen + SCREEN_FILE_WIDTH, 2);
    read_to(fd, screen + SCREEN_FILE_HEIGHT, 2);

    gptr header = stack_alloc(8), number = header + 4;      /* uint32: where the next button is; uint8: this one's number */
    U8(number) = 0;
    for (int32_t until_frame = 10; !at_end(fd) && U8(number) < BUTTONS;) {
        loaded_one(&until_frame);
        ICOUNT(34);
        read_to(fd, header, 4);
        read_to(fd, number, 1);
        uint32_t n = U8(number);
        if (n < BUTTONS && U8(screen + SCREEN_SKIPS + n)) call_guest(w_lseek, fd, U32(header), 0, 0);
        else if (n < BUTTONS) {
            U16(g_load_progress) = (uint16_t)(progress + n);
            button_load(screen, n, fd);
        }
    }
    stack_free(8);

    ICOUNT(70);
    read_to(fd, U32(screen + 0x14), (uint32_t)(I16(screen + SCREEN_FILE_WIDTH) * I16(screen + SCREEN_FILE_HEIGHT)));
    palettes_load(screen, fd);
    read_to(fd, screen + SCREEN_SOUNDS, 30);
    if (U32(g_player1)) sounds_mark_wanted(U32(g_player1) + HAR_SOUNDS, 30);
    if (U32(g_player2)) sounds_mark_wanted(U32(g_player2) + HAR_SOUNDS, 30);
    sounds_mark_wanted(screen + SCREEN_SOUNDS, 30);
    U8(screen + ARENA_FLAGS) &= (uint8_t)~LOADING;
    U16(g_load_progress) = (uint16_t)(progress + BUTTONS);
    music_unload_unwanted();
    music_reload_all();
    if (U8(g_options) & 2 && U8(g_sound_ready)) {
        sounds_wanted_size();
        sounds_load_wanted();
    }

    set_fixed_colors();
    screen_init_buffers(g_screen);
    progress_bar_update(g_screen);
    call_guest(w_close, fd, 0, 0, 0);
    U8(g_skip_unsaved) = skip_unsaved;
    note_free_memory();
    palette_noop(g_screen);
    U8(g_replay_flags) |= 0x20;
    U8(g_help_color) = (uint8_t)(U8(g_pause_allowed) ? palette_find_nearest(g_screen, 0xA2, 0xF0, 42, 42, 64)
                                                     : palette_find_nearest(g_screen, 1, 0xFC, 32, 32, 64));
    memset(mem + g_key_down, 0, 255);
    arena_send_checksum(screen, name);
}
