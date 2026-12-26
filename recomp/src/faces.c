/* The screen for choosing an ending of the one-player game by its pilot. Not part of the original: it is that for choosing a pilot,
 * with the names on the portraits, and without the faces of those whose ending hasn't been reached. pilots.c draws it, endings.c shows
 * the endings. */
#include "endings.h"
#include "melee.h"
#include "mouse.h"
#include "presence.h"

/* Set the screen up, still dark. As in start_choosing (melee.c) and for one player. */
static void screen_open(uint32_t reached) {
    enum { FRAME_BUTTON = 5, FOR_ONE_PLAYER = 11, CENTERED = 0x80 };
    presence_scene(SCENE_MENU);
    palette_fade_out(g_screen);
    backdrop_replace(0x581, 0x80DAF /* "melee.cpp" */);
    draw_list_clear();
    memset(mem + g_robot_palette, 0, PALETTE_SIZE);
    backdrop_load(0x80DB9 /* "melee.bk" */);
    U16(BUTTON(U32(g_buttons), FRAME_BUTTON) + BTN_FRAME) = FOR_ONE_PLAYER;
    backdrop_draw_button(U32(g_buttons), FRAME_BUTTON);
    U16(U32(g_font) + 0x16) = CENTERED;
    uint8_t left = U8(g_fight_left);
    U8(g_fight_left) = 0;
    SCREEN_KIND = NEITHER;
    melee_show_screen(PILOTS);
    U8(g_fight_left) = left;
    pilots_blank(reached);
}

static int32_t portrait_at(const struct mouse *m) {
    for (int32_t i = 0; i < PORTRAITS; i++)
        if (mouse_in(m, portrait_x(i), portrait_y(i), portrait_x(i) + PORTRAIT_WIDTH - 1, portrait_y(i) + PORTRAIT_HEIGHT - 1)) return i;
    return -1;
}

/* Where a key takes the cursor. */
static int32_t moved(int32_t from, int32_t key) {
    int32_t column = from % COLUMNS, row = from - column;
    switch (key) {
    case KEY_LEFT: return row + (column + COLUMNS - 1) % COLUMNS;
    case KEY_RIGHT: return row + (column + 1) % COLUMNS;
    case KEY_UP: case KEY_DOWN: return (from + COLUMNS) % PORTRAITS;
    }
    return from;
}

/* Let the player choose one of the pilots in `reached`, a bit for each. `chosen` is the selected one, before and afterwards. False after
   Escape. */
bool ending_pilot_choose(int32_t *chosen, uint32_t reached) {
    enum { WAIT = 10, COLUMN_WIDTH = 80 /* for the sounds */ };
    if (!(reached >> *chosen & 1)) *chosen = __builtin_ctz(reached);
    screen_open(reached);
    int32_t key = 0;
    U32(g_melee_moved_at) = (uint32_t)get_ticks();
    for (bool dark = true; key != KEY_ESCAPE && !(key == KEY_ENTER && reached >> *chosen & 1); dark = false) {
        pilots_endings_draw(*chosen, reached);
        dirty_mark_rect(0, 0, 320, 200);
        frame_present();
        anim_table_new_frame(U32(g_anim_table));
        if (dark) {
            palette_fade_in(g_screen);
            wait_key_release(U32(g_controls));
        }
        struct mouse mouse = mouse_take();
        key = (int16_t)menu_input_read(U32(g_controls), 0xFF);
        int32_t now = moved(*chosen, key), pointed = !key && (mouse.moved || mouse.left) ? portrait_at(&mouse) : -1;
        if (pointed >= 0) now = pointed;
        if (pointed >= 0 && mouse.left) key = KEY_ENTER;
        if (!key && mouse.right) key = KEY_ESCAPE;
        if (now != *chosen) {
            *chosen = now;
            U32(g_melee_moved_at) = (uint32_t)get_ticks();
            screen_play_menu_sound(U32(g_buttons), now % COLUMNS * COLUMN_WIDTH, 1);
        }
        if (!key) delay_ticks(WAIT);
    }
    if (key == KEY_ENTER) screen_play_menu_sound(U32(g_buttons), *chosen % COLUMNS * COLUMN_WIDTH, 2);
    wait_key_release(U32(g_controls));
    return key == KEY_ENTER;
}
