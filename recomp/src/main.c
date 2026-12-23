/* main.cpp - start-up and error handling, rewritten from the recompiled code (in progress). */
#include "guest.h"

/* Stop with language-file message `id`, reporting the source line and file. */
void fatal_message(int32_t id, int32_t line, gptr file) {
    ICOUNT(4);
    gptr text = lang_string((int16_t)id);
    call_guest(fatal_error, text, (uint32_t)(int16_t)line, file, 0);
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
        PUSH32(cpu.cs);                                     /* a far routine: retf pops CS too */
        call_guest(f_06510c, EAX, EDX, EBX, ECX);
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
    if (!U8(0x847E2)) {
        U32(g_timer_installed) = new_object(1, timer_install);
        if (!U32(g_timer_installed)) fatal_message(0xA7, 0x3E0, 0x80E07 /* "miscover.cpp" */);
    }
    if (!U32(g_controls) || !U32(g_font) || !U32(g_pilot2) || !U32(g_pilot1) || !U32(g_anim_table))
        fatal_message(0xA7, 0x3E4, 0x80E14 /* "miscover.cpp" */);
    U32(g_blend_ptr) = 0x8BF7B;
    U32(g_remap_table) = 0x8C37B;
    U32(g_scores_buffer) = mem_alloc(30000);
    U8(0x843A4) = 2;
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
    strcpy(gstr(g_message_buffer), gstr(g_data_path));
    strcat(gstr(g_message_buffer), gstr(name));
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
