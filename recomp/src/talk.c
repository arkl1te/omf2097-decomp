/* com.cpp, continued - what a network game shows over the current screen: the two windows in which the players write to each
 * other (Alt-C), and the box while one waits for the other. Rewritten from the recompiled code. */
#include "har.h"
#include "structs.h"

/* A window: seven lines that were written and below them the one being typed. */
enum { LINES = 8, LINE = 39, LETTERS = LINE - 1, GLYPH = 8 };
enum { T_INSERT = 0x00 /* uint8 */, T_CURSOR = 0x01 /* uint8 */, T_LINES = 0x02 /* the typed one first, then upwards */, T_Y = 0x13C /* int32 */,
       T_TICKS = 0x140 /* uint16: g_timer_ticks when it was opened */, T_BEHIND = 0x144 /* what was on the screen there */, TALK_SIZE = 0x148 };
#define TEXT(t, line) ((t) + T_LINES + (line) * LINE)
enum { LEFT = 5, RIGHT = 0x13B, TEXT_LEFT = 8, TEXT_RIGHT = 0x138, TYPED = 0x48 /* down from T_Y */, HEIGHT = 0x53, UPWARDS = 9 };
enum { COLOR = 0xFD, OLD_COLOR = 0xFE, BLACK = 0, TRANSPARENT = 0xFF };

/* The C++ constructor of a window. */
gptr net_talk_init(gptr t) {
    ICOUNT(245);
    U8(t + T_INSERT) = 0;
    U8(t + T_CURSOR) = 0;
    memset(mem + t + T_LINES, 0, LINES * LINE);
    U32(t + T_BEHIND) = 0;
    U32(t + T_TICKS) = U16(g_timer_ticks);
    return t;
}

/* Its destructor: put back the time and what was on the screen, all of which is then drawn again. */
gptr net_talk_close(gptr t) {
    ICOUNT(958);
    U16(g_timer_ticks) = U16(t + T_TICKS);
    if (U32(t + T_BEHIND)) call_guest(w_operator_delete, saved_rect_restore(U32(t + T_BEHIND)), 0, 0, 0);
    U32(t + T_BEHIND) = 0;
    memset(mem + g_dirty_cells, 1, 0x7D1);
    return t;
}

/* Draw an empty window from `y` on, with the name of this player (`own`) or the other one. */
void net_talk_open(gptr t, int32_t y, uint32_t own) {
    enum { NAME_BAR = 7, NAME = 20 /* in g_net_sync */, SYNC_SIZE = 36, CENTER = 160 };
    ICOUNT(110);
    U32(t + T_Y) = (uint32_t)y;
    gptr behind = call_guest(w_operator_new, 0x0C, 0, 0, 0);
    if (behind) behind = saved_rect_create(behind, LEFT, (int16_t)(y - 3), RIGHT, (int16_t)(y + HEIGHT));
    U32(t + T_BEHIND) = behind;
    if (!behind) fatal_message(0xA7, 0x350, 0x80717 /* "com.cpp" */);
    y = I32(t + T_Y);
    screen_fill_rect(g_screen, LEFT, (uint32_t)(y - 3), RIGHT, (uint32_t)(y + HEIGHT), BLACK);
    screen_fill_rect(g_screen, LEFT, (uint32_t)(y - 3), RIGHT, (uint32_t)(y + NAME_BAR), COLOR);
    uint32_t side = (uint8_t)own ? U8(g_net_host) ^ 1u : U8(g_net_host);
    gptr name = U32(g_net_sync + NAME + side * SYNC_SIZE);
    font_draw_text8(U32(g_font), name, CENTER - 4 * (int32_t)strlen(gstr(name)), y - 1, BLACK, TRANSPARENT);
    screen_rect(g_screen, LEFT, (uint32_t)(y - 3), RIGHT - 1, (uint32_t)(y + HEIGHT), COLOR);
    screen_copy_rect(g_screen, LEFT, y - 3, RIGHT, y + HEIGHT + 1);
}

static void move_lines_up(gptr t) {
    ICOUNT(LINES * 16);
    for (uint32_t line = LINES - 1; line > 0; line--) gmemcpy(TEXT(t, line), TEXT(t, line - 1), LINE);
}

/* The line is full: its last word goes to the next one. */
static void wrap(gptr t) {
    ICOUNT(60);
    move_lines_up(t);
    gptr typed = TEXT(t, 0), above = TEXT(t, 1);
    uint32_t space = LETTERS - 1;
    while (space && U8(typed + space) != ' ') ICOUNT(7), space--;
    if (space) {
        gstrcpy(typed, above + space + 1);
        U8(above + space) = 0;
    } else {
        gmemset(typed, 0, LINE);
    }
    U8(t + T_CURSOR) = (uint8_t)strlen(gstr(typed));
}

/* Do what `key` does in a window, and draw what has changed; 0 only draws it. As in the original Backspace leaves the letter
   in the line until the next key, behind the cursor. */
void net_talk_key(gptr t, int32_t key) {
    const gptr font = U32(g_font), typed = TEXT(t, 0);
    bool moved = false;
    ICOUNT(120);
    if (key >= ' ' && key <= 0x7F) {
        if (U8(t + T_INSERT)) {
            for (uint32_t i = LETTERS; i > U8(t + T_CURSOR); i--) ICOUNT(8), U8(typed + i) = U8(typed + i - 1);
            U8(typed + LETTERS) = 0;
        }
        U8(typed + U8(t + T_CURSOR)) = (uint8_t)key;
        U8(t + T_CURSOR)++;
        if (U8(t + T_CURSOR) >= LETTERS) wrap(t), moved = true;
    }
    if ((key == KEY_BACKSPACE || key == KEY_LEFT) && U8(t + T_CURSOR)) {
        for (uint32_t i = U8(t + T_CURSOR); i < LETTERS; i++) ICOUNT(6), U8(typed + i) = U8(typed + i + 1);
        U8(typed + U8(t + T_CURSOR)) = ' ';
        U8(t + T_CURSOR)--;
    }
    if (key == KEY_ENTER) {
        move_lines_up(t);
        U8(t + T_CURSOR) = 0;
        gmemset(typed, 0, LINE);
        moved = true;
    }
    if (U8(t + T_CURSOR) > LETTERS) U8(t + T_CURSOR) = LETTERS;

    str_pad(font, typed, LETTERS);
    int32_t y = I32(t + T_Y) + TYPED;
    font_draw_text8(font, typed, TEXT_LEFT, y, COLOR, BLACK);
    uint32_t x = TEXT_LEFT + U8(t + T_CURSOR) * GLYPH;
    screen_fill_rect(g_screen, x, (uint32_t)y, x + GLYPH, (uint32_t)(y + GLYPH), COLOR);
    screen_copy_rect(g_screen, TEXT_LEFT, y - 1, TEXT_RIGHT, y + GLYPH);
    if (!moved) return;
    for (uint32_t line = 1; line < LINES; line++) {
        ICOUNT(15);
        str_pad(font, TEXT(t, line), LETTERS);
        font_draw_text8(font, TEXT(t, line), TEXT_LEFT, y - UPWARDS * (int32_t)line, OLD_COLOR, BLACK);
    }
    screen_copy_rect(g_screen, TEXT_LEFT, y - TYPED - 1, TEXT_RIGHT, y + 2 * GLYPH);
}

static void set_color(uint32_t index, uint8_t green) {
    gptr rgb = stack_alloc(4);
    U8(rgb) = U8(rgb + 2) = 0;
    U8(rgb + 1) = green;
    set_palette_range(g_screen, index, 1, rgb);
    stack_free(4);
}

/* The players write to each other until one of them presses Escape. Both see every key at once: the other one's come with the
   messages, see netmsg_process. */
void net_talk(void) {
    enum { OWN_Y = 6, OTHER_Y = 0x6A, PAUSED = 2, KEY = 4, PLAYER = 8 /* in g_controls */ };
    gptr other = stack_alloc(TALK_SIZE), own = stack_alloc(TALK_SIZE);
    const gptr controls = U32(g_controls);
    ICOUNT(100);
    net_talk_init(own);
    net_talk_init(other);
    U8(g_bios_single_key) = 1;
    U8(g_replay_flags) |= PAUSED;
    set_color(COLOR, 0x3F);
    set_color(OLD_COLOR, 0x19);
    set_color(BLACK, 0);
    net_talk_open(own, OWN_Y, 1);
    net_talk_open(other, OTHER_Y, 0);
    net_talk_key(own, 0);
    net_talk_key(other, 0);
    uint32_t key;
    do {
        ICOUNT(26);
        U8(controls + PLAYER) = 0xFF;
        U32(controls + KEY) = 0;
        menu_input_poll(controls);
        net_end_frame();
        if (U32(controls + KEY)) net_talk_key(U8(controls + PLAYER) == U32(g_local_player) ? own : other, I32(controls + KEY));
        menu_cheats(controls);
        key = U32(controls + KEY);
        IRQ_POLL_AT(0x2DA9Du);
    } while (key != KEY_ESCAPE);
    palette_set_all(g_screen, g_robot_palette);
    menu_input_read(controls, 0);
    U8(g_bios_single_key) = 0;
    U8(g_replay_flags) &= (uint8_t)~PAUSED;
    net_talk_close(other);
    net_talk_close(own);
    stack_free(2 * TALK_SIZE);
}

/* Show `text` in a box that is `x0` to `x1` wide and at least `y0` to `y1` high, grown upwards and downwards if need be. */
void net_wait_box(gptr text, int32_t x0_arg, int32_t y0_arg, int32_t x1_arg, int32_t y1_arg) {
    enum { MARGIN = 7, LINE_HEIGHT = 10, MOST_LINES = 20, FONT_FLAGS = 0x16, FLAG_WAIT = 0x80 };
    const int32_t x0 = (int16_t)x0_arg, x1 = (int16_t)x1_arg, center = x0 + (x1 - x0) / 2;
    const uint32_t letters = (uint8_t)((x1 - x0) / GLYPH);
    const gptr font = U32(g_font);
    int16_t top = (int16_t)y0_arg, bottom = (int16_t)y1_arg;
    ICOUNT(130);
    int32_t height = (int16_t)text_wrapped_height(font, center, top + 4, text, COLOR, BLACK, letters, MOST_LINES, LINE_HEIGHT, 0);
    while (height + MARGIN > bottom - top) ICOUNT(10), top--, bottom++;
    int32_t end = (int16_t)(height + top + MARGIN);
    draw_bevel_box(x0, top, x1, end);
    U16(font + FONT_FLAGS) |= FLAG_WAIT;
    text_draw_wrapped8(font, (int16_t)center, (int16_t)(top + 5), text, COLOR, BLACK, letters, LINE_HEIGHT, 0);
    screen_copy_rect(g_screen, x0, top, x1 + 1, end + 1);
}
