/* tend.cpp - what is shown when a player has won a tournament, rewritten from the recompiled code: the tournament's own
 * screen (.BK) with the player's robot, and its texts, one after another. */
#include "banner.h"
#include "champion.h"
#include "endings.h"
#include "gates.h"
#include "har.h"
#include "presence.h"
#include "storm.h"

/* In the tournament's file (.TRN). */
enum {
    TRN_TEXTS = 0x04,           /* int32: where the texts are: ten for each robot in each of ten languages */
    TRN_SCREEN = 0x08,          /* char [13]: the screen file */
    TRN_ID = 0x26,              /* int32 */
};
enum { WORLD = 4 };             /* TRN_ID of the world championship, whose screen has its text at the top */
enum { LANGUAGES = 10, ROBOTS = 11, TEXTS = 10 };

static void read_at(uint32_t fd, uint32_t position, gptr to, uint32_t size) {
    ICOUNT(9);
    call_guest(w_lseek, fd, position, 0, 0);
    call_guest(w_read, fd, to, size, 0);
}

/* Read what the ending needs from the tournament's file: its number and its screen file, and the texts for the player's
   robot, in the game's language or for want of that in English. As in the original the last text read is never freed. */
static void ending_read(gptr id, gptr screen, gptr texts) {
    gptr name = U32(g_pilot1) + PILOT_TOURNAMENT_FILE;
    int32_t opened = (int16_t)call_guest_cdecl(w_sopen, 2, name, 0x200 /* binary, to read */);
    if (opened == -1) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0xA8), name);
        fatal_error(g_message_buffer, 0x32, 0x810E8 /* "tend.cpp" */);
    }
    uint32_t fd = (uint32_t)opened;
    gptr value = stack_alloc(4), text = stack_alloc(4);
    U32(text) = 0;
    ICOUNT(33);
    read_at(fd, TRN_ID, id, 4);
    read_at(fd, TRN_SCREEN, screen, 13);
    read_at(fd, TRN_TEXTS, value, 4);
    call_guest(w_lseek, fd, U32(value), 0, 0);
    for (int32_t language = 0; language < LANGUAGES; language++)
        for (int32_t model = 0; model < ROBOTS; model++) {
            ICOUNT(7);
            for (uint32_t i = 0; i < TEXTS; i++) {
                ICOUNT(23);
                read_block(text, fd);
                if (!(language == U8(g_language) && U32(text)) && language) continue;
                if (I8(U32(g_pilot1) + PILOT_MODEL) == model) str_assign(texts + 4 * i, U32(text));
            }
        }
    call_guest(w_close, fd, 0, 0, 0);
    stack_free(4);
    stack_free(4);
}

/* The robot's three colours of 16 shades each, spread to 32 shades each for the big picture of it. */
static void palette_spread(void) {
    enum { COLORS = 3, SHADES = 16 };
    ICOUNT(18 + SHADES * 55 + 45 * 40);
    robot_palette_build(U32(g_pilot1), 0);
    gmemcpy(g_palette_faded, g_robot_palette, PALETTE_SIZE);
    for (uint32_t c = 0; c < COLORS; c++) {
        gptr shades = g_robot_palette + c * 2 * SHADES * 3;
        for (uint32_t i = 0; i < SHADES; i++) gmemcpy(shades + (2 * i + 1) * 3, g_palette_faded + (c * SHADES + i) * 3, 3);
        for (uint32_t i = 2 * 3; i < 2 * SHADES * 3; i++)       /* those in between */
            if (i / 3 % 2 == 0) U8(shades + i) = (uint8_t)((U8(shades + i - 3) + U8(shades + i + 3)) / 2);
        gmemcpy(shades, shades + 3, 3);
    }
}

/* Show the end of the tournament that the first pilot has won. Space or Enter goes on to the next text, once the opening
   animation is over; the text fades out and in. */
void tournament_ending_show(void) {
    presence_scene(SCENE_TOURNAMENT_ENDING);
    enum { FIRST_ROBOT = 10 /* button of the screen */, OPENING = 150 /* ticks */, SHOWN = 64, FADE = 4 };
    enum { TEXT_COLOR = 0xF8, TEXT_WIDTH = 0x2D };
    gptr saved = stack_alloc(SETTINGS_SIZE), texts = stack_alloc(4 * TEXTS), screen = stack_alloc(16), id = stack_alloc(4);
    ICOUNT(60);
    gmemcpy(saved, g_settings_speed, SETTINGS_SIZE);
    U16(g_options) |= 0x980;
    wait_key_release(U32(g_controls));
    gmemset(texts, 0, 4 * TEXTS);
    ending_read(id, screen, texts);
    bool world = U32(id) == WORLD;

    memset(mem + U32(g_back_buffer), 0, FRAME_SIZE);
    U8(g_tend_unused) = 0;
    backdrop_replace(0x55, 0x810F1 /* "tend.cpp" */);
    palette_set_level(g_screen, 0);
    gmemcpy(g_palette_faded, g_robot_palette, PALETTE_SIZE);
    uint32_t robot = FIRST_ROBOT + (uint32_t)I8(U32(g_pilot1) + PILOT_MODEL);
    ICOUNT(16 + ROBOTS * 12);
    for (uint32_t i = FIRST_ROBOT; i < FIRST_ROBOT + ROBOTS; i++)       /* the other robots don't need to be loaded */
        if (i != robot) U8(U32(g_buttons) + SCREEN_SKIPS + i) = 1;

    if (file_exists(screen)) {
        ICOUNT(60);
        backdrop_load(screen);
        U8(g_brightness) = 63;
        if (!U8(g_melee_extra)) sounds_unload();
        if (!world) palette_spread();
        U8(BUTTON(U32(g_buttons), 0) + BTN_FLAGS) |= 1;
        U8(BUTTON(U32(g_buttons), robot) + BTN_FLAGS) |= 1;
        draw_list_clear();
        gates_begin();
        if (world) champion_begin(I8(U32(g_pilot1) + PILOT_MODEL));
        storm_begin();
        banner_begin(I8(U32(g_pilot1) + PILOT_MODEL));
        lasting_chances_begin();
        U16(g_timer_ticks) = 0;
        U8(g_screen_busy) |= 1;
        ticks_since_last_frame(g_screen, 0);

        uint32_t part = 0;
        int32_t level = SHOWN;                                          /* of the text */
        bool fades_out = false, present = true, done = false;
        while (!done) {
            ICOUNT(75);
            int32_t key = (int16_t)menu_input_read(U32(g_controls), 0xFF);
            if (!world) U16(g_clip + 6) = 150;
            ending_frame_draw();
            gates_drawn();
            U16(g_clip + 6) = 200;
            gptr text = U32(texts + 4 * part);
            int32_t height = (int16_t)text_wrapped_height(U32(g_font), 0xA0, 0xAF, text, 0xCF, 0xFF, TEXT_WIDTH, 8, 7, 0);
            text_draw_wrapped(U32(g_font), 0xA0, (int16_t)(0xAF - height / 2 - (world ? 150 : 0)), text, TEXT_COLOR, 0xFF, TEXT_WIDTH, 8, 7, 0);
            gates_frame_end();
            champion_frame_end();
            storm_frame_end();
            banner_frame_end();
            frame_present();
            if (present) screen_present_all();
            anim_table_new_frame(U32(g_anim_table));
            present = false;

            int32_t frame = I16(BUTTON(U32(g_buttons), 0) + BTN_FRAME);
            if ((key == KEY_ENTER || key == ' ') && level == SHOWN && frame > OPENING) {
                fades_out = true;
                if (!U32(texts + 4 * (part + 1))) {
                    ICOUNT(13);
                    done = true;
                    gmemcpy(g_robot_palette, g_screen + SCREEN_PALETTE_WORK, PALETTE_SIZE);
                }
            }
            if (ending_quits(key)) {
                done = true;
                gmemcpy(g_robot_palette, g_screen + SCREEN_PALETTE_WORK, PALETTE_SIZE);
            }
            level += fades_out ? -FADE : FADE;
            if (level > SHOWN) level = SHOWN;
            if (level < 0) {
                level = 0;
                fades_out = false;
                present = true;
                part++;
            }
            if (frame > OPENING && !world) palette_tint(g_screen, 0, 0, 0, SHOWN - level, TEXT_COLOR, 1, 0);
        }
        lasting_chances_end();
        gates_leave();
        champion_leave();
        storm_leave();
        banner_leave();
        ICOUNT(80);
        gmemcpy(g_settings_speed, saved, SETTINGS_SIZE);
        for (uint32_t i = 0; i < TEXTS; i++)
            if (U32(texts + 4 * i)) call_guest(w_free, U32(texts + 4 * i), 0, 0, 0);
    }                                                                   /* else the settings stay changed, as in the original */
    stack_free(4);
    stack_free(16);
    stack_free(4 * TEXTS);
    stack_free(SETTINGS_SIZE);
}
