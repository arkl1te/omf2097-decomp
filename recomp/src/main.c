/* main.cpp - the start of the game, its main menu and its end, rewritten from the recompiled code; with the interrupt
 * handlers for the keyboard and the timer, and the settings. game_main() is what the C library calls. */
#include "endings.h"
#include "har.h"
#include "presence.h"
#include "vs.h"

/* Stop with language-file message `id`, reporting the source line and file. */
void fatal_message(int32_t id, int32_t line, gptr file) {
    ICOUNT(4);
    gptr text = lang_string((int16_t)id);
    fatal_error(text, (uint32_t)(int16_t)line, file);
}

/* ---- keyboard ------------------------------------------------------------------------------- */

#define KEY_DOWN(scancode) U8(g_key_down + (scancode))

/* IRQ1: after the previous handler (the BIOS) has run, record the key's state by scancode. */
void keyboard_interrupt(void) {
    icount += 33;            /* ICOUNT may call the interrupt code, which is running */
    cpu.df = 0;
    cpu.iflag = 0;
    chain_interrupt(g_old_keyboard_vector);
    uint8_t code = io_in8(0x60);
    U8(g_last_scancode) = code;
    if (code != 0xE0) {
        if (code > 0x7F) KEY_DOWN(code - 0x80) = 0;    /* release */
        else KEY_DOWN(code) = 1;
    }
    cpu.iflag = 1;
    IRQ_POLL();
    cpu.df = 0;
}

gptr keyboard_install(gptr self) {
    ICOUNT(201);
    memset(mem + g_key_down, 0, 0xFF);
    U32(g_old_keyboard_vector) = call_guest(w_dos_getvect, 9, 0, 0, 0);
    U16(g_old_keyboard_vector + 4) = (uint16_t)call_guest_edx;   /* selector, returned in DX */
    call_guest(w_dos_setvect, 9, 0, 0x38170 /* keyboard_interrupt */, cpu.cs);
    return self;
}

gptr keyboard_uninstall(gptr self) {
    ICOUNT(11);
    call_guest(w_dos_setvect, 9, 0, U32(g_old_keyboard_vector), U16(g_old_keyboard_vector + 4));
    return self;
}

/* ---- timer ----------------------------------------------------------------------------------- */

/* IRQ0, reprogrammed to g_timer_rate times the BIOS rate: counts g_timer_ticks and passes every
   g_timer_rate-th tick on to the BIOS, which keeps the time of day right. */
void timer_interrupt(void) {
    icount += 36;
    cpu.df = 0;
    io_out8(0x20, 0x20);                                    /* end of interrupt */
    if (U16(g_timer_ticks) > 32000) U16(g_timer_ticks) = 0;
    U16(g_timer_ticks)++;
    if (U8(g_bios_tick_countdown) == 0) {
        U8(g_bios_tick_countdown) = U8(g_timer_rate);
        chain_interrupt(g_old_timer_vector);
    }
    if (!U8(g_sound_ready) && (U8(g_options) & 2)) {        /* effects without a sound card */
        text_sound_play(cpu.cs);
    }
    U8(g_bios_tick_countdown)--;
}

gptr timer_install(gptr self) {
    ICOUNT(35);
    U32(g_old_timer_vector) = call_guest(w_dos_getvect, 8, 0, 0, 0);
    U16(g_old_timer_vector + 4) = (uint16_t)call_guest_edx;
    call_guest(w_dos_setvect, 8, 0, 0x38228 /* timer_interrupt */, cpu.cs);
    uint32_t divisor = (uint32_t)(0xFFFF / (int32_t)U16(g_timer_rate));
    io_out8(0x43, 0x36);                                    /* channel 0, square wave */
    io_out8(0x40, (uint8_t)divisor);
    io_out8(0x40, (uint8_t)(divisor >> 8));
    return self;
}

gptr timer_uninstall(gptr self) {
    ICOUNT(20);
    call_guest(w_dos_setvect, 8, 0, U32(g_old_timer_vector), U16(g_old_timer_vector + 4));
    io_out8(0x43, 0x36);
    io_out8(0x40, 0xFF);
    io_out8(0x40, 0xFF);
    return self;
}

/* ---- small utilities ----------------------------------------------------------------------- */

uint32_t file_exists(gptr name) {
    ICOUNT(9);
    int32_t fd = (int32_t)call_guest_cdecl(w_sopen, 2, name, 0x200);
    if (fd == -1) return 0;
    call_guest(w_close, (uint32_t)fd, 0, 0, 0);
    return 1;
}

/* Build the robot palette from the pilot's palette and its three chosen colours: 48-byte
   gradients either from the standard set (colour 0..15) or the pilot's own (above 15). `second`
   selects the second half (entries 48..). */
void robot_palette_build(gptr pilot, uint32_t second) {
    ICOUNT(420);
    uint16_t base = (uint16_t)second ? 0x30 : 0;
    U8(g_replay_flags) |= 0x20;
    int32_t pal = (int16_t)(I16(pilot + 0x1A) >> 8);
    gmemcpy(g_color_gradients, g_pilot_palettes + (uint32_t)pal * 0x300, 0x300);
    memset(mem + g_robot_palette + (uint32_t)(int16_t)base * 3, 0, 0x90);
    for (int16_t j = 0; j < 3; j++) {
        uint32_t color = U8(pilot + 0x2C + j);
        gptr dst = g_robot_palette + (uint32_t)((j << 4) + (int16_t)base) * 3;
        gmemcpy(dst, color <= 15 ? g_color_gradients + color * 0x30 : pilot + 0x118 + (uint32_t)j * 0x30, 0x30);
    }
    memset(mem + g_robot_palette, 0, 3);
}

/* Remember the smallest amount of free memory seen. */
uint32_t note_free_memory(void) {
    ICOUNT(5);
    uint32_t m = dpmi_largest_free_block();
    if ((int32_t)m < I32(g_min_free_memory)) U32(g_min_free_memory) = m;
    return m;
}

/* The computer opponent's parameters for difficulty `level`: one byte from each of eight
   per-level tables. */
void robot_load_limits(int32_t level_arg) {
    ICOUNT(170);
    int32_t level = (int16_t)level_arg;
    static const uint32_t dest[8] = {0x90b5a, 0x90b5b, 0x90b5d, 0x90b5c, 0x90b5e, 0x90b5f, 0x90b60, 0x90b61};
    for (int t = 0; t < 8; t++) U8(dest[t]) = U8(g_robot_limit_tables + 0x32 * t + 2 * (uint32_t)level);
    U8(g_robot_limits) = (uint8_t)level_arg;
}

/* A new object of `size` bytes, set up by `init`; 0 without memory. */
gptr new_object(uint32_t size, gptr (*init)(gptr)) {
    gptr p = call_guest(w_operator_new, size, 0, 0, 0);
    return p ? init(p) : 0;
}

/* Create the long-lived game objects at the start. */
void game_create_globals(void) {
    ICOUNT(75);
    U32(g_font) = new_object(0xC2C, gtxt_font_init);
    U32(g_pilot1) = new_object(0x1AC, robot_reset);
    U32(g_pilot2) = new_object(0x1AC, robot_reset);
    U32(g_anim_table) = new_object(0x483C, anim_block_clear);
    U32(g_controls) = new_object(0x498, controls_init);
    if (!U8(g_no_timer)) {
        U32(g_timer_installed) = new_object(1, timer_install);
        if (!U32(g_timer_installed)) fatal_message(0xA7, 0x3E0, 0x80E07 /* "miscover.cpp" */);
    }
    if (!U32(g_controls) || !U32(g_font) || !U32(g_pilot2) || !U32(g_pilot1) || !U32(g_anim_table))
        fatal_message(0xA7, 0x3E4, 0x80E14 /* "miscover.cpp" */);
    U32(g_blend_ptr) = 0x8BF7B;
    U32(g_remap_table) = 0x8C37B;
    U32(g_scores_buffer) = mem_alloc(30000);
    U8(g_net_recorder) = 2;
}

/* Free the long-lived game objects at exit. */
void game_free_globals(void) {
    ICOUNT(60);
    if (U32(g_timer_installed)) call_guest(w_operator_delete, timer_uninstall(U32(g_timer_installed)), 0, 0, 0);
    if (U32(g_font)) call_guest(w_operator_delete, U32(g_font), 0, 0, 0);
    if (U32(g_controls)) call_guest(w_operator_delete, U32(g_controls), 0, 0, 0);
    if (U32(g_pilot2)) call_guest(w_operator_delete, robot_clear(U32(g_pilot2)), 0, 0, 0);
    if (U32(g_pilot1)) call_guest(w_operator_delete, robot_clear(U32(g_pilot1)), 0, 0, 0);
    if (U32(g_anim_table)) {
        empty_function();          /* its destructor */
        call_guest(w_operator_delete, U32(g_anim_table), 0, 0, 0);
    }
    if (U32(g_scores_buffer)) call_guest(w_free, U32(g_scores_buffer), 0, 0, 0);
    U32(g_timer_installed) = 0;
    U32(g_font) = 0;
    U32(g_controls) = 0;
    U32(g_anim_table) = 0;
    U32(g_pilot1) = 0;
    U32(g_pilot2) = 0;
    U32(g_scores_buffer) = 0;
}

static void delete_object(gptr variable, gptr (*done)(gptr)) {
    ICOUNT(9);
    if (U32(variable)) call_guest(w_operator_delete, done(U32(variable)), 0, 0, 0);
    U32(variable) = 0;
}

static gptr new_robot(uint32_t second) {
    gptr p = call_guest(w_operator_new, HAR_SIZE, 0, 0, 0);
    return p ? har_init(p, second) : 0;
}

/* Make both robots and the screen; `line` and `file` are for the error without memory. */
static void create_objects(int32_t line, gptr file) {
    ICOUNT(24);
    U32(g_player1) = new_robot(0);
    U32(g_player2) = new_robot(1);
    U32(g_buttons) = new_object(BACKDROP_SIZE, backdrop_init);
    if (!U32(g_player1) || !U32(g_player2) || !U32(g_buttons))
        fatal_error(lang_string(0xA7) /* out of memory */, (uint32_t)line, file);
}

/* Default settings (`s` = g_settings_speed): speed, difficulty and option bits. Option bits
   0x0603 of the word at +0xFA (g_options) are kept. */
void settings_set_defaults(gptr s) {
    ICOUNT(40);
    U16(s + 0xEE) = 100;
    U16(s + 0xF0) = 4;
    U16(s + 0xF2) = 0;
    U16(s + 0xF4) = 100;
    U16(s + 0xF6) = 100;
    U16(s + 0xD4) = 8;
    U16(s + 0xD6) = 7;
    U16(s + 0xD8) = 7;
    U8(s + 0xED) = 2;
    U8(s + 0xEC) = 1;
    U8(s + 0x100) = 10;
    U8(s + 0x101) = 10;
    U32(s + 0x104) = 10000;
    U16(s + 0xF8) = 0x14A0;
    U16(s + 0xFA) = 0x21DC | (U16(s + 0xFA) & 0x0603);
    U8(s + 0xFC) = (U8(s + 0xFC) | 2) & 0xFA;
}

static void save_file(gptr name, gptr data, uint32_t size) {
    gstrcpy(g_message_buffer, g_data_path);
    gstrcat(g_message_buffer, name);
    int16_t fd = (int16_t)call_guest_cdecl(w_sopen, 3, g_message_buffer, 0x261, 0x180);
    if (fd != -1) call_guest(w_write, (uint32_t)(int32_t)fd, data, size, 0);
    call_guest(w_close, (uint32_t)(int32_t)fd, 0, 0, 0);
}

/* Save the settings (to `name` in the data folder) and SCORES.DAT, unless playing back a
   recording. After a network game, a player whose input was the network (9) gets back the
   input saved in g_saved_inputs. */
void settings_save(gptr name) {
    ICOUNT(14);
    if (U8(g_playing)) return;
    if (U8(g_net_mode) == 1) {
        if (I16(g_player1_input) == 9) U16(g_player1_input) = U8(g_saved_inputs);
        if (I16(g_player2_input) == 9) U16(g_player2_input) = U8(g_saved_inputs + 1);
    }
    ICOUNT(100 + 9 * (uint32_t)strlen(gstr(name)));
    save_file(name, g_settings_speed, 0x128);
    save_file(0x80dd3 /* "scores.dat" */, g_scores, 0x780);
}

/* Read the settings from `name` in the data folder, and the high scores. Settings that make no sense are replaced by the
   defaults; without the file both custom keyboards get their keys back. */
void settings_load(gptr name) {
    enum { KEYS = 10 };
    static const uint8_t arrows[KEYS] = {0x48, 0x49, 0x4D, 0x51, 0x50, 0x4F, 0x4B, 0x47, 0x1C /* Enter */, 0x36 /* right Shift */};
    static const uint8_t letters[KEYS] = {0x11, 0x12, 0x20, 0x2E, 0x2D, 0x2C, 0x1E, 0x10, 0x0F /* Tab */, 0x1D /* Ctrl */};  /* around S */
    ICOUNT(190);
    gstrcpy(g_message_buffer, g_data_path);
    gstrcat(g_message_buffer, name);
    int32_t fd = (int16_t)call_guest_cdecl(w_sopen, 2, g_message_buffer, 0x200 /* binary, to read */);
    if (fd != -1) {
        call_guest(w_read, (uint32_t)fd, g_settings_speed, SETTINGS_SIZE, 0);
        if (!U16(g_vitality) || !U16(g_jump_height) || I16(g_jump_height) > 150 || I16(g_vitality) > 600) settings_set_defaults(g_settings_speed);
    } else {
        memset(mem + g_settings_speed, 0, SETTINGS_SIZE);
        settings_set_defaults(g_settings_speed);
    }
    memcpy(mem + g_layout_custom2, arrows, KEYS);
    if (fd == -1) memcpy(mem + g_layout_left, arrows, KEYS);
    memcpy(mem + g_layout_custom1, letters, KEYS);
    if (fd == -1) memcpy(mem + g_layout_right, letters, KEYS);
    if (fd != -1) call_guest(w_close, (uint32_t)fd, 0, 0, 0);

    gstrcpy(g_message_buffer, g_data_path);
    strcat(gstr(g_message_buffer), "scores.dat");
    fd = (int16_t)call_guest_cdecl(w_sopen, 2, g_message_buffer, 0x200);
    if (fd != -1) call_guest(w_read, (uint32_t)fd, g_scores, 0x780, 0);
    else memset(mem + g_scores, 0, 0x780);
    call_guest(w_close, (uint32_t)fd, 0, 0, 0);
    U8(g_saved_inputs) = U8(g_player1_input);
    U8(g_saved_inputs + 1) = U8(g_player2_input);
    U8(g_arena) = 0;
}

/* Read the language from SETUP.INI ("LANG=1" for the first one). As in the original the file stays open. */
void read_setup_ini(void) {
    enum { LINE = 1000 };
    gptr path = stack_alloc(100), line = stack_alloc(LINE);
    ICOUNT(60);
    gstrcpy(path, g_data_path);
    strcat(gstr(path), "setup.ini");
    gptr file = call_guest(w_fopen, path, 0x80A32 /* "rt" */, 0, 0);
    if (!file) fatal_error(lang_string(0xD1) /* "Please run SETUP.EXE..." */, 0x26, 0x80A35 /* "main.cpp" */);
    uint32_t value = 0;
    while (call_guest(w_fgets, line, LINE, file, 0)) {
        int32_t length = (int32_t)strlen(gstr(line));
        ICOUNT(35 + 5 * length);
        U8(line + (uint32_t)length - 1) = 0;
        str_remove_char(line, '"');
        for (int32_t i = 0; i < length; i++) {
            if (U8(line + (uint32_t)i) != '=') continue;
            value = call_guest(w_atoi, line + (uint32_t)i + 1, 0, 0, 0);
            U8(line + (uint32_t)length + 1) = 0;
            break;
        }
        if ((uint16_t)str_has_prefix(line, 0x80A3E /* "LANG" */)) U8(g_language) = (uint8_t)(value - 1);
    }
    stack_free(LINE);
    stack_free(100);
}

/* ---- the main menu --------------------------------------------------------------------------------------------- */

#define MENU_CALLBACK 0x1E5F0u                          /* menu_screen_draw, to draw what is behind a menu */

/* In a network game: take where a joystick stands now as its middle, the average of 20 readings. As in the original the
   sums are never reset, and what should leave out the four lowest readings only leaves out the first one. */
struct joystick_sums { int32_t x, y; };
static void joystick_center(struct joystick_sums *sum) {
    enum { READINGS = 20, PER_FRAME = 6 };
    int32_t input = I16(g_player1_input);
    bool present = input == INPUT_JOYSTICK_1 || input == INPUT_JOYSTICK_2;
    gptr joystick = U32(g_controls) + (input == INPUT_JOYSTICK_1 ? CTL_JOY_A : CTL_JOY_B);
    int32_t first_x = 0, first_y = 0;
    for (int32_t i = 0; i < READINGS; i++) {
        ICOUNT(28);
        if (present) {
            joystick_read(U32(g_controls));
            int32_t x = I32(joystick + JOY_X), y = I32(joystick + JOY_Y);
            if (!i) first_x = x, first_y = y;
            sum->x += x;
            sum->y += y;
        }
        if (i % PER_FRAME == 0) {
            net_lib_poll();
            net_end_frame();
        }
    }
    if (!present) return;
    ICOUNT(500);
    sum->x -= first_x;
    sum->y -= first_y;
    I32(joystick + JOY_CENTER) = 2 * sum->x / READINGS;
    I32(joystick + JOY_CENTER + 4) = 2 * sum->y / READINGS;
}

/* The first time the menu is shown: a joystick that points somewhere though nobody touches it should be calibrated again. */
static void check_joystick(void) {
    if (I16(g_player1_input) != INPUT_JOYSTICK_1 && I16(g_player1_input) != INPUT_JOYSTICK_2) return;
    if (U8(g_joystick_checked)) return;
    ICOUNT(40);
    U8(g_joystick_checked) = 1;
    int32_t number = I16(g_player1_input) == INPUT_JOYSTICK_1 ? 1 : 2;
    uint32_t offset = number == 1 ? CTL_JOY_A : CTL_JOY_B;
    joystick_direction(U32(g_controls) + offset);
    if (!(U8(U32(g_controls) + offset + JOY_STATE) & 0xF0)) return;
    U32(g_menu_background) = MENU_CALLBACK;
    call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0x98), number);
    uint16_t input = U16(g_player1_input);
    U16(g_player1_input) = INPUT_KEYS_RIGHT;
    if ((uint16_t)yes_no_box(0x32, 0x46, 0x10E, 0x82, g_message_buffer, 1, 1, MENU_CALLBACK)) {
        wait_key_release(U32(g_controls));
        joystick_menu(number);
    }
    U16(g_player1_input) = input;
    menu_screen_draw();
    screen_present_all();
    wait_key_release(U32(g_controls));
}

/* Show the help from `page` on over the menu. */
static void menu_help(uint32_t page) {
    ICOUNT(18);
    menu_screen_draw();
    screen_present_all();
    help_show(MENU_CALLBACK, page);
    menu_screen_draw();
    anim_table_new_frame(U32(g_anim_table));
    screen_present_all();
    U32(g_main_menu_redraw) = 1;
}

/* The sound of an entry that leads somewhere else, and the second player's input device there. */
static void leave_menu(void) {
    ICOUNT(5);
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
}
static void second_player(int32_t input) { U16(g_player2_input) = (uint16_t)input; }

enum { ONE_PLAYER, TWO_PLAYERS, TOURNAMENT_PLAY, CONFIGURATION, GAMEPLAY, ORDERING, HELP, DEMO, SCOREBOARD, QUIT };

/* In a network game the other one may have chosen something else already: g_net_choice. */
static bool other_chose(uint32_t kind, int32_t message) {
    if (!U8(g_net_choice) || U8(g_net_choice) == kind) return false;
    ICOUNT(9);
    text_box_show(lang_string(message), 0x28, 0x3C, 0x118, 0x74);
    return true;
}

/* Do what Enter on `entry` does. True if this was something that takes the place of the menu, which is then set up anew. */
static bool enter_entry(uint32_t entry) {
    enum { CHOSE_TOURNAMENT = 1, CHOSE_TWO_PLAYERS = 2 };       /* g_net_choice */
    ICOUNT(25);
    switch (entry) {
    case ONE_PLAYER:
        second_player(INPUT_COMPUTER);
        leave_menu();
        melee_run();
        return true;
    case TWO_PLAYERS:
        if (other_chose(CHOSE_TWO_PLAYERS, 0xB7)) return true;
        second_player(I16(g_player2_input_kept));
        leave_menu();
        melee_run();
        U8(g_match_kind) = 0;
        net_send_event(3, 0);
        return true;
    case TOURNAMENT_PLAY:
        if (other_chose(CHOSE_TOURNAMENT, 0xB8)) return true;
        second_player(I16(g_player2_input_kept));
        leave_menu();
        lab_run();
        return true;
    case CONFIGURATION:
        config_menu(MENU_CALLBACK);
        U32(g_main_menu_unused) = U32(g_main_menu_redraw) = 1;
        return false;
    case GAMEPLAY:
        gameplay_menu();
        U32(g_main_menu_unused) = U32(g_main_menu_redraw) = 1;
        return false;
    case ORDERING:
        if (endings_there()) {
            if (endings_menu()) return true;
            menu_screen_draw();                             /* the list was larger than the menu */
            anim_table_new_frame(U32(g_anim_table));
            screen_present_all();
            U32(g_main_menu_redraw) = 1;
            return false;
        }
        lang_string(0);
        leave_menu();
        run_order_program();
        return true;
    case HELP:
        menu_help(1);
        return false;
    case DEMO:
        U8(g_demo) = 1;
        second_player(INPUT_COMPUTER);
        leave_menu();
        melee_run();
        return true;
    case SCOREBOARD:
        leave_menu();
        scores_show(-1);
        return true;
    }
    return false;
}

/* Run the main menu until something else takes its place (true) or the player quits. */
static bool main_menu_choose(void) {
    presence_scene(SCENE_MENU);
    const gptr choice = g_main_menu_choice;
    ICOUNT(25);
    palette_fade_out(g_screen);
    backdrop_load(0x80A4C /* "main.bk" */);
    draw_list_clear();
    U32(g_menu_background) = MENU_CALLBACK;
    menu_screen_draw();
    screen_present_all();
    palette_fade_in(g_screen);
    check_joystick();
    ticks_since_last_frame(g_screen, 0);
    for (;;) {
        ICOUNT(75);
        U16(g_menu_x) = 0xA5;
        U16(g_menu_y) = 5;
        U16(g_menu_width) = 0x96;
        U16(g_menu_height) = 0x76;
        menu_screen_draw();
        frame_present();
        anim_table_new_frame(U32(g_anim_table));
        load_menu_strings(0xF9, 10);
        if (endings_there()) strcpy(gstr(g_menu_strings + ORDERING * MENU_TEXTS), "ENDINGSa");      /* see menu_popup for the last letter */
        if (U8(g_net_mode) == 2) {                          /* no ordering information */
            gptr text = g_menu_strings + ORDERING * MENU_TEXTS;
            U8(text + (uint32_t)strlen(gstr(text)) - 2) = 0;
        }
        settings_apply();
        if (endings_open_again && enter_entry(ORDERING)) return true;
        if (U32(g_main_menu_redraw)) screen_copy_rect(g_screen, 0, 0x8C, 0x140, 0xC8);
        wait_key_release(U32(g_controls));
        int32_t x = I16(g_menu_x), y = I16(g_menu_y);
        menu_stays = true;                                  /* two clicks too many would end the game */
        int32_t key = menu_popup(x, y, x + I16(g_menu_width), y + I16(g_menu_height), 11, 0, choice, 0x80A54 /* "" */, MENU_CALLBACK);
        menu_stays = false;
        U8(g_demo) = 0;
        if (key == KEY_ENTER && U32(choice) != QUIT && enter_entry(U32(choice))) return true;
        if ((key == KEY_ENTER || key == KEY_ESCAPE) && U32(choice) == QUIT) return false;
        if (key == KEY_ESCAPE) U32(choice) = QUIT;
        if (key == KEY_F1) menu_help(I32(choice) < ORDERING ? 2 : 3);
        bios_keys_drop();
    }
}

/* The main menu and everything that is reached from it, until the player quits. With ONE_PLAYER, TWO_PLAYER or TOURN on the
   command line only that is played, once; as in the original this gives the wrong player the computer's controls. */
void main_menu_run(void) {
    enum { START_ONE_PLAYER = 1, START_TWO_PLAYERS = 2, START_TOURNAMENT = 3 };     /* g_start_with */
    const gptr started = FIXED ? g_player2_input : g_player1_input;    /* whose controls these change */
    struct joystick_sums sums = {0, 0};
    ICOUNT(10);
    U32(g_main_menu_choice) = 0;
    do {
        ICOUNT(25);
        if (U8(g_order_wanted)) run_order_program();
        delete_object(g_buttons, backdrop_free);
        delete_object(g_player1, har_free);
        delete_object(g_player2, har_free);
        create_objects(0x6A, 0x80A43 /* "main.cpp" */);
        if (U8(g_net_mode)) joystick_center(&sums);
        if (U8(g_net_mode) == 1) {
            melee_run();
            return;
        }
        if (U8(g_net_mode)) continue;
        switch (U32(g_start_with)) {
        case START_TOURNAMENT:
            U16(started) = INPUT_COMPUTER;
            lab_run();
            return;
        case START_ONE_PLAYER:
            U16(started) = INPUT_COMPUTER;
            melee_run();
            return;
        case START_TWO_PLAYERS:
            U16(started) = U16(g_player2_input_kept);
            melee_run();
            return;
        }
    } while (main_menu_choose());
}

/* ---- start and end ---------------------------------------------------------------------------------------------- */

/* The C++ constructor of the variables in this file. The C library calls it before game_main. */
void main_construct(void) {
    enum { SOUNDS = 300 };
    ICOUNT(33);
    call_guest(w_register_static, 0x81CD0, 0, 0, 0);
    netmsg_slot_clear(g_record_mode);
    U32(g_main_constructed) = 1;                            /* how far this has got, for the destructor */
    netmsg_slot_clear(g_net_recorder);
    U32(g_main_constructed) = 2;
    screen_construct(g_screen);
    U32(g_main_constructed) = 3;
    call_guest(w_array_construct, g_sound_table, SOUNDS, 0x397F0, 0);
    U32(g_main_constructed) = 4;
    call_guest(w_array_construct, g_net_sync, 2, 0x397D0, 0);
}

/* One of the two in g_net_sync. */
gptr net_sync_init(gptr m) {
    ICOUNT(13);
    memset(mem + m, 0, 0x24);
    U8(m + 0x1D) = 0xFF;
    return m;
}

static bool is(gptr argument, const char *name) { return !strcmp(gstr(argument), name); }
static bool begins(gptr argument, const char *name) { return !strncmp(gstr(argument), name, strlen(name)); }

/* End the program at once, without a message. */
static void quit(int32_t line, gptr file) { fatal_error(0x80A54 /* "" */, (uint32_t)line, file); }

/* Take the settings from the command line: see the README. Returns false for "KO", which leaves the keyboard alone, and
   sets `ignore` for "IGNORE", to start with too little memory. */
static bool read_arguments(int32_t argc, gptr argv, bool *ignore) {
    bool keyboard = true;
    for (int32_t i = 1; i < argc; i++) {
        gptr argument = U32(argv + 4 * (uint32_t)i);
        ICOUNT(100 + 60);
        str_upper(argument);
        if (is(argument, "ADVANCED")) U8(g_advanced_mode) = 1;
        if (is(argument, "IGNORE")) *ignore = true;
        if (begins(argument, "PATH=")) gstrcpy(g_data_path, argument + 5);
        if (is(argument, "DATA")) {
            i++;
            argument = U32(argv + 4 * (uint32_t)i);
            gstrcpy(g_data_path, argument);
        }
        if (begins(argument, "R=")) str_assign(g_play_folder, argument + 2);
        if (is(argument, "SAVE_REC")) U8(g_keep_recordings) = 1;
        if (is(argument, "REC")) U8(g_recording) = 1, U8(g_playing) = 0;
        if (is(argument, "PLAY")) {
            i++;
            gptr name = U32(argv + 4 * (uint32_t)i);
            if (!is(name, "MASI")) str_assign(g_play_name, name);
            U8(g_playing) = 1;
            U8(g_recording) = 0;
        }
        if (is(argument, "MO")) U8(g_options) &= 0xFE;      /* no music */
        if (is(argument, "TOURN")) U32(g_start_with) = 3;
        if (is(argument, "ONE_PLAYER")) U32(g_start_with) = 1;
        if (is(argument, "TWO_PLAYER")) U32(g_start_with) = 2;
        if (is(argument, "KO")) keyboard = false;
        if (is(argument, "SO")) U8(g_options) &= 0xFD;      /* no sound effects */
        if (is(argument, "MAKENEW")) {                      /* write a new SETUP.CFG */
            game_create_globals();
            settings_set_defaults(g_settings_speed);
            quit(0x237, 0x80ACD /* "main.cpp" */);
        }
        if (is(argument, "IRQ_OFF")) U8(g_no_timer) = 1;
    }
    return keyboard;
}

/* Without a sound driver's settings the game was never set up. */
static void check_setup(void) {
    gptr path = stack_alloc(100);
    ICOUNT(40);
    gstrcpy(path, g_data_path);
    strcat(gstr(path), "SOUNDCRD.INF");
    uint32_t fd = call_guest_cdecl(w_sopen, 2, path, 0x200 /* binary, to read */);
    stack_free(100);
    if (fd == 0xFFFFFFFF) fatal_error(lang_string(0xD1) /* "Please run SETUP.EXE..." */, 0x260, 0x80AF5 /* "main.cpp" */);
    call_guest(w_close, fd, 0, 0, 0);
}

static void load_palettes(void) {
    ICOUNT(17);
    uint32_t fd = call_guest_cdecl(w_sopen, 2, 0x80B10 /* "altpals.dat" */, 0x200);
    if (fd == 0xFFFFFFFF) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0xA8), 0x80B1C /* "altpals.dat" */);
        fatal_error(g_message_buffer, 0x2A0, 0x80B28 /* "main.cpp" */);
    }
    call_guest(w_read, fd, g_pilot_palettes, 11 * PALETTE_SIZE, 0);
    call_guest(w_close, fd, 0, 0, 0);
}

/* The game: `argc` (its low byte) and `argv` are the command line. It never returns, as fatal_error ends the program. */
int32_t game_main(int32_t argc, gptr argv) {
    enum { MEMORY = 2000000, FULL_VERSION = 0x13 /* event: 1 player hasn't got it */ };
    bool ignore = false;
    argc = (uint8_t)argc;
    ICOUNT(60);
    U32(g_argc) = (uint32_t)argc;
    U32(g_argv) = argv;
    memset(mem + g_data_path, 0, 150);
    if (file_exists(0x80A55 /* "fightr10.af" */)) U8(g_melee_extra) = 1;
    uint32_t memory = dpmi_largest_free_block();
    U32(g_memory_at_start) = memory;
    U32(g_memory_free) = memory;
    settings_load(0x80A61 /* "setup.cfg" */);
    U8(g_options_hi) &= 0xEF;
    U8(g_options) |= 3;
    net_start();
    bool keyboard = read_arguments(argc, argv, &ignore);
    memory = U32(g_memory_at_start);
    if (memory < MEMORY && !ignore) {
        ICOUNT(15);
        call_guest_cdecl(w_sprintf, 4, g_message_buffer, lang_string(0xA6), (MEMORY - memory) >> 10, MEMORY - memory);
        fatal_error(g_message_buffer, 0x24F, 0x80ADF /* "main.cpp" */);
    }
    read_setup_ini();
    game_create_globals();
    check_setup();
    if (U8(g_net_mode) == 1) U8(g_advanced_mode) = 1;

    create_objects(0x273, 0x80AFE /* "main.cpp" */);
    set_video_mode(g_screen, 0x13);
    if (keyboard) keyboard_create(g_screen);
    screen_init_buffers(g_screen);
    inputs_check();
    screen_free_pixels(g_screen);
    delete_object(g_player1, har_free);
    delete_object(g_player2, har_free);
    delete_object(g_buttons, backdrop_free);
    screen_init_buffers(g_screen);
    sound_init();
    sound_card_is_none_or_ultrasound();
    create_objects(0x294, 0x80B07 /* "main.cpp" */);
    ICOUNT(60);
    U8(g_melee_saved) = 0;
    U8(g_melee_saved + 1) = 0;
    settings_apply();
    load_palettes();
    if (!U8(g_melee_extra)) {
        event_send(FULL_VERSION, U8(g_local_player), 0);
        event_send(FULL_VERSION, 0, 0);
    }
    net_flush_frames();
    if (!U8(g_melee_extra)) U8(g_options) &= 0xDF;          /* no hyper mode */
    if (U8(g_net_mode) == 1) {
        main_menu_run();
        quit(0x2B4, 0x80B31 /* "main.cpp" */);
    }
    if (U8(g_playing)) {
        gptr saved = stack_alloc(SETTINGS_SIZE);
        gmemcpy(saved, g_settings_speed, SETTINGS_SIZE);
        fight_run(0);
        gmemcpy(g_settings_speed, saved, SETTINGS_SIZE);
        stack_free(SETTINGS_SIZE);
        quit(0x2BC, 0x80B3B /* "main.cpp" */);
    }
    if (file_exists(0x80B45 /* "intro.bk" */)) intro_play();
    wait_key_release(U32(g_controls));
    main_menu_run();
    if (U8(g_net_mode) != 2) credits_play();
    quit(0x2C6, 0x80B4E /* "main.cpp" */);
    return 0;
}

/* End the program, with a message or, when the player quits, with an empty text and the farewell picture: free everything,
   save the settings, and leave with code 10. `line` and `file` are where in the original's source the error is. */
void fatal_error(gptr text, uint32_t line, gptr file) {
    enum { TEXT_MODE = 3, TEXT_MEMORY = 0xB8000, TEXT_SCREEN = 80 * 25 * 2 };
    bool networked = U8(g_net_mode) != 0;
    host_fatal_error(text, line, file);
    ICOUNT(120);
    dpmi_largest_free_block();
    palette_fade_out(g_screen);
    wait_retrace();
    set_video_mode(g_screen, TEXT_MODE);
    if (networked && text) {
        uint32_t length = (uint32_t)strlen(gstr(text));
        if (length > 2 && length < 150) net_lib_send_text(text);
    }
    net_leave();
    call_guest(w_nosound, 0, 0, 0, 0);
    if (U8(text)) {
        call_guest_cdecl(w_printf, 1, text);
    } else if (!networked) {
        uint32_t fd = call_guest_cdecl(w_sopen, 2, lang_string(0xBD) /* "OMF_END.BIN" */, 0x200 /* binary, to read */);
        call_guest_cdecl(w_printf, 1, 0x80B58 /* 22 line breaks */);
        call_guest(w_read, (uint32_t)(int32_t)(int16_t)fd, TEXT_MEMORY, TEXT_SCREEN, 0);
        gmemcpy(g_robot_palette, g_palette_faded, PALETTE_SIZE);
        call_guest(w_close, (uint32_t)(int32_t)(int16_t)fd, 0, 0, 0);
    }
    lang_string(-1);
    lang_string(-1);
    gstrcpy(g_message_buffer, text);
    delete_object(g_player2, har_free);
    delete_object(g_player1, har_free);
    delete_object(g_buttons, backdrop_free);
    delete_object(g_timer_installed, timer_uninstall);
    sound_shutdown();
    settings_save(0x80B6F /* "setup.cfg" */);
    game_free_globals();
    bios_keys_drop();
    call_guest(w_exit, 10, 0, 0, 0);
}
