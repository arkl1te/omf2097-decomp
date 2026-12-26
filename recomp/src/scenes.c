/* intro.cpp, credits.cpp, end.cpp - the intro, the credits, the story endings and the help pages,
 * rewritten from the recompiled code. */
#include "endings.h"
#include "fields.h"
#include "finale.h"
#include "flames.h"
#include "guest.h"
#include "painted.h"
#include "presence.h"
#include "spikes.h"
#include "spotlight.h"

/* ---- shared by all screens ------------------------------------------------------------------ */

/* Replace the current screen by an empty one. `line` and `file` are for the error when there is no
   memory. */
void backdrop_replace(uint32_t line, gptr file) {
    loading_begin();
    fields_leave();
    flames_leave();
    spikes_leave();
    spotlight_leave();
    painted_clear();
    ICOUNT(16);
    if (U32(g_buttons)) call_guest(w_operator_delete, backdrop_free(U32(g_buttons)), 0, 0, 0);
    gptr screen = call_guest(w_operator_new, BACKDROP_SIZE, 0, 0, 0);
    if (screen) screen = backdrop_init(screen);
    U32(g_buttons) = screen;
    if (!screen) fatal_message(0xA7, (int32_t)line, file);
    loading_end();
}

/* Load the .BK file `name` into the current screen. */
void backdrop_load(gptr name) {
    loading_begin();
    fields_leave();
    flames_leave();
    spikes_leave();
    spotlight_leave();
    screen_load(U32(g_buttons), name);
    spotlight_prepare(U32(g_buttons), name);
    loading_end();
}

/* Collect the drawings of the current screen and its objects and draw them into the frame buffer. */
static void scene_draw_objects(void) {
    screen_collect_drawings(U32(g_buttons), U32(g_anim_table));
    draw_list_draw(U32(g_anim_table), 0);
}

/* Move the current screen's animations on by `step` ticks, to `time`, and draw them. */
void scene_draw(uint32_t time, uint32_t step) {
    screen_animate(U32(g_buttons), (uint16_t)time, (uint16_t)step);
    scene_draw_objects();
}

/* Note the reference palette as the one shown, and make the palette of the frame on the screen, with
   its fades, the reference: what a key press leaves goes on from there. */
static void palette_keep(void) { gmemcpy(g_screen + SCREEN_PALETTE_SHOWN, g_screen + SCREEN_PALETTE, PALETTE_SIZE); }
static void palette_take_current(void) { gmemcpy(g_screen + SCREEN_PALETTE, g_screen + SCREEN_PALETTE_WORK, PALETTE_SIZE); }

static bool skips(int32_t key) { return key == KEY_ESCAPE || key == KEY_ENTER || key == ' '; }

/* ---- the intro and the credits ---------------------------------------------------------------- */

/* Show the next frame, or with `skip` only move on; the first one is copied whole. */
static void film_frame(uint32_t skip) {
    ICOUNT(18);
    gptr table = U32(g_anim_table);
    screen_collect_drawings(U32(g_buttons), table);
    if (!(uint8_t)skip) {
        ICOUNT(5);
        draw_list_draw(table, 0);
        frame_present();
    }
    anim_table_new_frame(U32(g_anim_table));
    arena_update_hazards(U32(g_buttons));
    if (U8(g_film_shown)) return;
    ICOUNT(4);
    screen_present_all();
    U8(g_film_shown) = 1;
}
void intro_frame(uint32_t skip) { film_frame(skip); }
void credits_frame(uint32_t skip) { film_frame(skip); }

/* Play the current screen's animations until the last one has ended or a key is pressed. In the
   credits only buttons with an animation of their own (style bit 6) count. */
static void film_play(bool credits) {
    enum { SLOW = 9 };                      /* ticks per frame from which on frames are left out */
    uint32_t time = 0;
    bool active = true, done = false;
    while (active && !done) {
        ICOUNT(40);
        int32_t key = (int16_t)menu_input_read(U32(g_controls), 0xFF);
        active = false;
        uint32_t step = ticks_since_last_frame(g_screen, SLOW);
        if (!credits) step = (uint16_t)step;
        time += step;
        ICOUNT(BUTTONS * (credits ? 7 : 11));
        for (uint32_t i = 0; i < BUTTONS; i++) {
            gptr b = BUTTON(U32(g_buttons), i);
            if (credits && !(U8(b + BTN_STYLE) & 0x40)) continue;
            if (credits) ICOUNT(4);
            if ((uint32_t)I16(b + BTN_START_FRAME) <= time || !(U8(b + BTN_FLAGS) & 1)) continue;
            ICOUNT(6);
            U16(b + BTN_FRAME) = (uint16_t)time;
            active = true;
        }
        ICOUNT(ARENA_OBJECTS * (credits ? 7 : 9));
        for (uint32_t i = 0; i < ARENA_OBJECTS; i++) {
            gptr o = ARENA_OBJECT(U32(g_buttons), i);
            if (U8(o + OBJ_FLAGS) & 1) U16(o + OBJ_FRAME) += (uint16_t)(step - 1), ICOUNT(2);
        }
        (credits ? credits_frame : intro_frame)(step == SLOW);
        if (skips(key)) {
            ICOUNT(200);
            palette_take_current();
            done = true;
        }
    }
}

/* Set up a film: the settings are kept in `saved` while it plays with `options` switched on. */
static void film_begin(gptr saved, uint16_t options, uint32_t line, gptr file) {
    ICOUNT(120);
    U8(g_film_shown) = 0;
    gmemcpy(saved, g_settings_speed, SETTINGS_SIZE);
    U16(g_options) |= options;
    memset(mem + U32(g_back_buffer), 0, FRAME_SIZE);
    backdrop_replace(line, file);
    palette_set_level(g_screen, 0);
    palette_keep();
}

static void film_load(gptr name) {
    ICOUNT(35);
    backdrop_load(name);
    U8(g_screen + SCREEN_LEVEL) = 63;
    draw_list_clear();
}

static void film_end(gptr saved) {
    ICOUNT(100);
    players_leave();
    U8(g_screen_busy) &= 0xFE;
    gmemcpy(g_settings_speed, saved, SETTINGS_SIZE);
}

/* Play the intro (INTRO.BK). */
void intro_play(void) {
    presence_scene(SCENE_INTRO);
    gptr saved = stack_alloc(SETTINGS_SIZE);
    film_begin(saved, 0x980, 0x33, 0x80A14 /* "intro.cpp" */);
    film_load(0x80A1E /* "intro.bk" */);
    U8(BUTTON(U32(g_buttons), 25) + BTN_FLAGS) |= 1;
    U8(g_screen_busy) |= 1;
    ticks_since_last_frame(g_screen, 0);
    film_play(false);
    film_end(saved);
    stack_free(SETTINGS_SIZE);
}

/* Play the credits (CREDITS.BK). Without the file the settings stay changed, as in the original. */
void credits_play(void) {
    presence_scene(SCENE_CREDITS);
    gptr saved = stack_alloc(SETTINGS_SIZE);
    film_begin(saved, 0x180, 0x2D, 0x80804 /* "credits.cpp" */);
    if (file_exists(0x80810 /* "credits.bk" */)) {
        film_load(0x8081B /* "credits.bk" */);
        U8(g_screen_busy) |= 1;
        ticks_since_last_frame(g_screen, 0);
        U8(BUTTON(U32(g_buttons), 0) + BTN_FLAGS) |= 1;
        film_play(true);
        ICOUNT(200);
        palette_take_current();
        film_end(saved);
    }
    stack_free(SETTINGS_SIZE);
}

/* ---- the endings ------------------------------------------------------------------------------ */

/* Draw the ending's next frame. */
void ending_frame_draw(void) {
    ICOUNT(28);
    uint32_t step = ticks_since_last_frame(g_screen, 10);
    U32(g_ending_step) = step;
    U32(g_ending_time) += step;
    U8(g_screen_busy) |= 1;
    scene_draw(U32(g_ending_time), step);
    U8(g_screen_busy) &= 0xFE;
}

/* Load the picture of part `part` (0..2) of an ending and return its text, or -1 if the file is
   missing: the end of the story for the pilot with picture `photo`, or for a player without the
   story (g_melee_extra clear) the only part, the invitation to order the game. Later parts have
   nothing to load (0). */
static int32_t ending_load(int32_t part, uint8_t photo) {
    if (!U8(g_melee_extra)) {
        if (part) return 0;
        sounds_unload();
        if (!file_exists(0x8085E /* "credits.bk" */)) return -1;
        ICOUNT(270);
        backdrop_load(0x80869 /* "credits.bk" */);
        music_unload_all();
        sounds_unload();
        U32(g_music_wanted) = 2;
        U8(U32(g_buttons) + 0x0D) = 1;
        music_reload_all();
        for (uint32_t i = 1; i < BUTTONS; i++) U16(BUTTON(U32(g_buttons), i) + BTN_KIND) = 0;
        return 0x3E0;
    }
    if (part == 0) {
        if (!file_exists(0x80830 /* "end.bk" */)) return -1;
        backdrop_load(0x80837 /* "end.bk" */);
        return 0x3E1;
    }
    if (part == 1) {                        /* the pilot in front of the robot */
        if (!file_exists(0x8083E /* "end1.bk" */)) return -1;
        ICOUNT(29);
        backdrop_load(0x80846 /* "end1.bk" */);
        gptr screen = U32(g_buttons), pilot = BUTTON(screen, photo + 10u);
        U8(BUTTON(screen, 2) + BTN_FLAGS) |= 1;
        U8(BUTTON(screen, 1) + BTN_FLAGS) |= 1;
        U16(pilot + BTN_KIND) = 1;
        U8(pilot + BTN_FLAGS) |= 1;
        backdrop_draw_sprite(screen, 0, 0, BUTTON(screen, 3) + BTN_SPRITES + photo * 0x10u);
        return 0x3E2 + photo;
    }
    if (part == 2) {
        if (!file_exists(0x8084E /* "end2.bk" */)) return -1;
        ICOUNT(24);
        backdrop_load(0x80856 /* "end2.bk" */);
        gmemcpy(U32(g_back_buffer), U32(U32(g_buttons) + 0x14), FRAME_SIZE);
        return 0x3EC + photo;
    }
    return 0;
}

/* The fades of the endings are tints of their scripts. If a slow frame jumps over the end of one, nothing changes the colours any
   more, and what is left of the fade would stay. So show the plain palette in the first frame without a tint. */
static void ending_fade_finish(bool *tinted) {
    bool now = palette_work_active(g_screen);
    if (FIXED && *tinted && !now) palette_work_set(g_screen, 0, 0, NULL);
    *tinted = now;
}

/* Until the key that turned to the next line is let go, ignore it, but don't wait for that: the picture and its fade go on. As in
   wait_key_release, that lasts for at most 250 ticks. */
static int32_t ending_key(int32_t key, bool *held, int32_t since) {
    enum { LONGEST = 250 };
    if (!*held) return key;
    bool still = anything_held();
    if (!still) wait_key_release(U32(g_controls));      /* returns at once, and forgets what the key has typed meanwhile */
    *held = still && get_ticks() - since < LONGEST;
    return 0;
}

/* Show the ending after the last fight of the story, line by line at each key press, or what
   there is instead for a player without it (see ending_load). */
void ending_show(void) {
    presence_scene(SCENE_ENDING);
    enum { PARTS = 3 };
    ICOUNT(110);
    gptr saved = stack_alloc(SETTINGS_SIZE);
    gmemcpy(saved, g_settings_speed, SETTINGS_SIZE);
    U16(g_options) |= 0x980;
    uint8_t photo = U8(U32(g_pilot1) + 0x98);
    wait_key_release(U32(g_controls));
    U8(0x8358C) = 0;
    memset(mem + U32(g_back_buffer), 0, FRAME_SIZE);

    int32_t part = 0;
    gptr text = 0;                          /* the end of the line shown, see str_first_line */
    bool present = true, done = false, load = true, tinted = false, held = false;
    int32_t held_since = 0;
    while (!done) {
        if (load) {
            ICOUNT(210);
            load = tinted = false;
            backdrop_replace(0x4B, 0x80828 /* "end.cpp" */);
            palette_set_level(g_screen, 0);
            palette_keep();
            U8(g_screen + SCREEN_LEVEL) = 63;
            int32_t id = ending_load(part, photo);
            if (id < 0) {                   /* leaves the settings changed, as in the original */
                stack_free(SETTINGS_SIZE);
                return;
            }
            if (id) text = str_first_line(lang_string(id));
            finale_begin(part, photo);
            draw_list_clear();
            U8(g_screen_busy) |= 1;
            ticks_since_last_frame(g_screen, 0);
        }
        ICOUNT(70);
        int32_t key = (int16_t)menu_input_read(U32(g_controls), 0xFF);
        bool quits = ending_quits(key);
        key = ending_key(key, &held, held_since);
        ending_frame_draw();
        ending_fade_finish(&tinted);
        finale_step(U32(g_ending_step));
        finale_drawn();
        gptr font = U32(g_font);
        int32_t height = (int16_t)text_wrapped_height(font, 0xA0, 0xAF, g_message_buffer, 0xCF, 0xFF, 50, 8, 6, 0);
        text_draw_wrapped(font, 0xA0, (int16_t)((part == 0 ? 0x16 : 0xB0) - height / 2), g_message_buffer, 0xF8, 0xFF, 50, 8, 6, 0);
        finale_frame_end();
        frame_present();
        if (present) screen_present_all();
        anim_table_new_frame(U32(g_anim_table));
        present = false;
        if (quits) {
            palette_take_current();
            break;
        }
        if (!skips(key)) continue;

        ICOUNT(230);
        bool more = U8(text) != 0;
        if (U8(g_melee_extra)) {
            if (FIXED && more) held = true, held_since = get_ticks();
            else wait_key_release(U32(g_controls));
            present = true;
            if (more) text = str_first_line(text + 1);
            else if (part < PARTS - 1) {
                finale_leave();
                part++;
                load = true;
                continue;
            } else done = true;
        } else if (more) {
            present = true;
            text = str_first_line(text + 1);
        } else {
            done = true;
        }
        if (done || !FIXED) palette_take_current();     /* the next screen fades out from there; before that, a fade would get stuck */
    }
    finale_leave();
    if (!U8(g_melee_extra)) run_order_program();
    gmemcpy(g_settings_speed, saved, SETTINGS_SIZE);
    stack_free(SETTINGS_SIZE);
}

/* Shut down sound and video, run ORDER.EXE (told the game's folder), and start them again. */
void run_order_program(void) {
    ICOUNT(70);
    uint32_t music = U32(g_music_wanted);
    sounds_unload();
    U32(g_music_wanted) = 2;
    music_unload_unwanted();
    voice_samples_release();
    music_reload_all();
    music_play(1);
    U8(0x84986) = 0;
    palette_fade_out(g_screen);
    cpu.iflag = 0;
    io_out16(0x3D4, 0x000C);                /* CRTC: show the screen from address 0 */
    io_out16(0x3D4, 0x000D);
    cpu.iflag = 1;
    IRQ_POLL();
    gptr command = 0x80E36 /* "order.exe /V" */;
    if (U8(g_data_path)) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, 0x80E21 /* "order.exe /V path=%s" */, g_data_path);
        command = g_message_buffer;
    }
    call_guest(w_system, command, 0, 0, 0);
    U32(g_music_wanted) = music;
    music_unload_unwanted();
    sample_reserve_buffers();
    music_reload_all();
    screen_set_scroll(g_screen, 0, 0);
    palette_fade_out(g_screen);
}

/* ---- the help pages --------------------------------------------------------------------------- */

/* Show the help from page `page` (from 1; 0 = the one seen last) until Escape, F1, Space or
   Enter. Up and Down turn the pages. `callback` (0 = none) draws what is behind them. */
void help_show(uint32_t callback, uint32_t page_arg) {
    enum { PAGES = 13 };
    ICOUNT(33);
    gptr item = stack_alloc(ITEM_SIZE), number = stack_alloc(0x20);
    uint32_t color = palette_find_nearest(g_screen, 0, 0xFF, 0x40, 0x40, 0) & 0xFF;
    menu_item_init(item, 0x0F, 0x0C, 0x131, 0xBC, 1, 0x80A10 /* "" */, 0);
    if ((uint16_t)page_arg) U8(g_help_page) = (uint8_t)(page_arg - 1);
    bool turned = true, present = true;
    int32_t key;
    do {
        ICOUNT(130);
        if (callback) call_guest_at(callback, 0, 0, 0, 0);
        U8(item + ITEM_FLAGS) = (U8(item + ITEM_FLAGS) | 2) & 0xFE;
        menu_item_draw(item);
        uint32_t page = U8(g_help_page);
        text_draw_page(U32(g_font), (int32_t)page + 1, 0x0F, 0x0C, 0xFD, 0xFF, 0x122, 0xB0);
        text_draw_wrapped(U32(g_font), 0x87, 0xAE, lang_string(0xC7), color, 0xFF, 0x30, 0x16, 6, 0);
        font_draw_text(U32(g_font), lang_string(0xC8), 0x117, 0xAE, color, 0xFF);
        call_guest_cdecl(w_sprintf, 4, number, lang_string(0xC4), page + 1, PAGES);
        font_draw_text(U32(g_font), number, 0x131 - 6 * (int32_t)strlen(gstr(number)) - 2, 0xB4, color, 0xFF);
        key = (int16_t)menu_input_read(U32(g_controls), 0xFF);
        bool direct = U8(g_options_hi) & 0x10;
        if (!direct) {
            if (present) screen_present_all();
            present = false;
            frame_present();
            anim_table_new_frame(U32(g_anim_table));
        }
        if (turned) {
            ICOUNT(25);
            screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
            if (!(U8(g_options_hi) & 0x10)) menu_item_present(item);
            turned = false;
            U8(item + ITEM_FLAGS) |= 4;
            lang_string(0);
        }
        if ((key == KEY_PAGE_DOWN || key == KEY_DOWN) && page < PAGES - 1) U8(g_help_page)++, turned = true;
        if ((key == KEY_PAGE_UP || key == KEY_UP) && page > 0) U8(g_help_page)--, turned = true;
    } while (key != KEY_F1 && !skips(key));
    ICOUNT(18);
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
    screen_present_all();
    wait_key_release(U32(g_controls));
    menu_item_destroy(item);
    stack_free(0x20);
    stack_free(ITEM_SIZE);
}
