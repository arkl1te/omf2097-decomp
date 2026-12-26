/* mechlab.cpp, continued - the menus of the mech lab, rewritten from the recompiled code.
 *
 * lab_run() is the lab: the main menu, and from there training, buying and selling upgrades, trading the robot, pilots'
 * files, new tournaments, and the fights (labfight.c). All menus work alike: a cursor moves to the selected entry, the
 * directions move on from there, and pressing a button plays an animation of the cursor; the entry counts once that has
 * got to frame 7. */
#include <stdio.h>

#include "endings.h"
#include "lab.h"
#include "mouse.h"

/* ---- menus --------------------------------------------------------------------------------------------- */

struct menu {
    uint16_t wait;              /* frames without moves */
    bool there;                 /* the cursor has got to the selected entry */
    int32_t key;                /* read last */
    /* the mouse: */
    bool own_mouse;             /* the menu does the rest itself: the mouse neither selects nor chooses its entries */
    struct mouse mouse;
    int16_t pointed;            /* the entry it has moved to or clicked on, 0 = none */
    bool selected;              /* that one is newly selected */
    bool clicked;               /* and chosen */
};

/* For each entry from 1 on, the one that a direction leads to, clockwise from up as the keys; 0 = none. */
typedef uint8_t menu_moves[8];
enum { FIRST_DIRECTION = KEY_UP, LAST_DIRECTION = KEY_HOME };

static const menu_moves question_moves[] = {{0, 2, 2, 2, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 1, 1, 1}};
static const menu_moves training_moves[] = {
    {0, 0, 2, 0, 0, 0, 4, 0}, {0, 0, 3, 0, 0, 0, 1, 0}, {0, 0, 0, 0, 0, 0, 2, 0}, {0, 0, 1, 0, 0, 0, 0, 0},
};
static const menu_moves difficulty_moves[] = {
    {0, 0, 2, 0, 0, 0, 0, 0}, {0, 0, 3, 0, 0, 0, 1, 0}, {0, 0, 4, 0, 0, 0, 2, 0}, {0, 0, 0, 0, 0, 0, 3, 0},
};
enum { COLOR1 = 1, COLOR2, COLOR3, /* six upgrades, see their `entry` */ TRADE = 10, DONE };
static const menu_moves robot_moves[] = {
    {3, 3, 5, 0, 10, 10, 11, 2}, {0, 3, 3, 1, 1, 11, 11, 0}, {0, 4, 4, 5, 1, 1, 2, 2}, {0, 6, 6, 5, 5, 1, 3, 3},
    {4, 6, 7, 9, 8, 0, 1, 3},    {0, 0, 0, 7, 7, 5, 4, 4},   {6, 6, 0, 0, 9, 9, 5, 4}, {5, 7, 9, 9, 0, 0, 10, 5},
    {7, 7, 0, 0, 0, 8, 8, 5},    {1, 8, 8, 0, 0, 0, 11, 11}, {0, 2, 1, 10, 0, 0, 0, 0},
};
static const menu_moves main_moves[] = {
    {10, 10, 8, 8, 0, 9, 9, 9}, {0, 0, 6, 5, 3, 8, 10, 10}, {2, 2, 4, 4, 0, 8, 8, 10}, {2, 6, 5, 7, 0, 3, 3, 2},
    {6, 6, 0, 7, 7, 4, 4, 2},   {0, 0, 0, 5, 5, 4, 2, 2},   {5, 5, 0, 0, 0, 0, 4, 4},  {10, 2, 3, 3, 0, 1, 1, 10},
    {0, 10, 1, 1, 0, 0, 0, 0},  {0, 2, 2, 8, 8, 1, 9, 9},
};
static const menu_moves manage_moves[] = {{0, 0, 0, 0, 2, 3, 3, 3}, {1, 0, 0, 0, 0, 3, 3, 3}, {0, 1, 1, 2, 0, 0, 0, 0}};

static bool to_the_right(int32_t key) { return key == KEY_PAGE_UP || key == KEY_RIGHT || key == KEY_PAGE_DOWN; }
static bool to_the_left(int32_t key) { return key == KEY_END || key == KEY_LEFT || key == KEY_HOME; }
static uint8_t buttons_pressed(void) { return U8(U32(g_player1) + HAR_PRESSED); }       /* bit 0 punch, bit 1 kick */
static gptr cursor_frame(void) { return BUTTON(U32(g_buttons), LAB_CURSOR) + BTN_FRAME; }

/* The menu before another one, to come back to. */
struct before { uint16_t screen, entry; uint8_t places[PLACES_SIZE]; };

static void menu_save(struct before *b) {
    ICOUNT(20);
    b->screen = U16(g_mechlab_screen);
    b->entry = U16(g_lab_entry);
    memcpy(b->places, mem + g_lab_places, PLACES_SIZE);
}

static void menu_restore(const struct before *b) {
    ICOUNT(20);
    U16(g_mechlab_screen) = b->screen;
    U16(g_lab_entry) = b->entry;
    memcpy(mem + g_lab_places, b->places, PLACES_SIZE);
}

/* Show the panel of a menu, with `entry` selected, and `pilot` in the upper part unless it is 0. */
static void menu_open_at(uint16_t screen, gptr places, gptr pilot, int32_t entry) {
    ICOUNT(20);
    U16(g_mechlab_screen) = screen;
    U16(g_lab_entry) = (uint16_t)entry;
    mechlab_draw_panel();
    arena_update_hazards(U32(g_buttons));
    if (pilot) lab_show_pilot(pilot);
    lab_frame(places);
    U8(g_mechlab_redraw_bottom) = 1;
    mechlab_panel_fade_in();
    U16(g_lab_details) = 1;
}

static void menu_open(uint16_t screen, gptr places, gptr pilot) { menu_open_at(screen, places, pilot, 1); }

/* Fade out the panel, unless that has been done. */
static void panel_make_dark(void) {
    U16(g_lab_details) = 0;
    if (!U8(g_lab_panel_dark)) mechlab_panel_fade_out();
    U8(g_lab_panel_dark) = 0;
}

/* ---- the mouse in menus ---- */

/* The button and the picture in it that show an entry of the present menu. */
static bool entry_picture(int32_t entry, int32_t *button, int32_t *n) {
    static const struct { uint8_t screen, button, count; } menus[] = {
        {SCREEN_MAIN, ENTRIES_MAIN, 10}, {SCREEN_ROBOT, ENTRIES_ROBOT, 11}, {SCREEN_TRAINING, ENTRIES_TRAINING, 4},
        {SCREEN_QUESTION, ENTRIES_QUESTION, 2}, {SCREEN_SCROLL, ENTRIES_SCROLL, 3}, {SCREEN_DIFFICULTY, ENTRIES_DIFFICULTY, 4},
    };
    for (size_t i = 0; i < sizeof menus / sizeof menus[0]; i++) {
        if (menus[i].screen != I16(g_mechlab_screen) || entry > menus[i].count) continue;
        *button = menus[i].button;
        *n = entry - 1;
        if (menus[i].screen == SCREEN_ROBOT && (entry == COLOR2 || entry == COLOR3)) *n = COLOR3 - (entry - 1);     /* the other way round */
        return true;
    }
    return false;
}

static bool entry_is_at(int32_t entry, const struct mouse *mouse) {
    enum { OFFER = 58, PANEL_Y = 0x90, BOTTOM = 199 };
    int32_t button, n, screen = I16(g_mechlab_screen), shift = 0, down = 0;
    if (screen == SCREEN_TRADE || screen == SCREEN_PAINT) {          /* next to each other */
        int32_t x = I16(g_lab_places + (uint32_t)entry * 4);
        return x && mouse_in(mouse, x - OFFER / 2, PANEL_Y, x + OFFER / 2 - 1, BOTTOM);
    }
    if (screen == SCREEN_ROBOT && entry == PAINT) {                  /* a copy of DONE */
        if (!paint_has_button()) return false;
        entry = DONE;
        shift = PAINT_DISTANCE;
    }
    if (screen == SCREEN_MANAGE) {                                   /* moved ones of the main menu */
        if (entry > MANAGE_ENTRIES) return false;
        button = ENTRIES_MAIN;
        n = manage_entries[entry].like - 1;
        shift = manage_entries[entry].dx;
        down = manage_entries[entry].dy;
    } else if (!entry_picture(entry, &button, &n)) {
        return false;
    }
    gptr s = LAB_SPRITE(button, n);
    int32_t x = I16(s + SPRITE_X) + shift, y = I16(s + SPRITE_Y) + down;
    return mouse_in(mouse, x, y, x + I16(s + SPRITE_WIDTH) - 1, y + I16(s + SPRITE_HEIGHT) - 1);
}

/* The entry at the mouse, 0 = none. Of those that overlap it is the one whose middle is closest. */
static int16_t entry_at(const struct mouse *mouse) {
    int32_t closest = INT32_MAX;
    int16_t found = 0;
    for (int16_t entry = 1; entry < PLACES; entry++) {
        if (!entry_is_at(entry, mouse)) continue;
        int32_t dx = mouse->x - I16(g_lab_places + (uint32_t)entry * 4), dy = mouse->y - I16(g_lab_places + (uint32_t)entry * 4 + 2);
        if (dx * dx + dy * dy >= closest) continue;
        closest = dx * dx + dy * dy;
        found = entry;
    }
    return found;
}

/* Put the cursor on the selected entry at once. */
static void cursor_jump(struct menu *m) {
    gmemcpy(g_lab_cursor, g_lab_places + (uint32_t)ENTRY * 4, 4);
    U32(g_lab_cursor_speed) = 0;
    m->there = true;
}

/* An entry has been pressed, and counts in a moment. */
static bool being_chosen(void) { return I16(cursor_frame()) >= CURSOR_PRESSED && I16(cursor_frame()) <= CURSOR_CHOOSES; }

/* Moving the mouse to an entry selects it, a click chooses it, and the right button is Escape. */
static void menu_mouse(struct menu *m) {
    m->selected = m->clicked = false;
    m->pointed = 0;
    if (m->mouse.right && !m->key) m->key = KEY_ESCAPE;
    if (lab_robot_held() || !(m->mouse.moved || m->mouse.left)) return;
    m->pointed = entry_at(&m->mouse);
    if (m->own_mouse || !m->pointed || being_chosen()) return;
    if (I16(g_mechlab_screen) == SCREEN_MAIN && !U8(g_mechlab_enabled + (uint32_t)m->pointed)) return;
    if (m->pointed != ENTRY) {
        U16(g_lab_entry) = (uint16_t)m->pointed;
        m->selected = true;
        m->there = false;
    }
    if (!m->mouse.left) return;
    cursor_jump(m);
    m->clicked = true;
}

/* Read the players' input (0xFF: letters too). Returns the key to move with, 0 while moves wait: for four frames once
   the cursor has got to an entry, and for five after a button. */
static int32_t menu_read(struct menu *m, uint32_t players) {
    ICOUNT(30);
    gptr place = g_lab_places + (uint32_t)ENTRY * 4;
    bool there = U16(g_lab_cursor) == U16(place) && U16(g_lab_cursor + 2) == U16(place + 2);
    if (there && !m->there) m->wait = 4;
    m->there = there;
    m->mouse = mouse_take();
    m->key = (int16_t)menu_input_read(U32(g_controls), players);
    menu_mouse(m);
    if (!m->wait) return m->key;
    m->wait--;
    return 0;
}

static bool menu_escape(const struct menu *m) {
    if (m->key != KEY_ESCAPE) return false;
    U16(g_lab_escaped) = 0xFFFF;
    return true;
}

static void menu_move(const struct menu *m, const menu_moves *moves, int32_t key) {
    ICOUNT(24);
    if (!m->there || key < FIRST_DIRECTION || key > LAST_DIRECTION) return;
    uint8_t to = moves[ENTRY - 1][key - FIRST_DIRECTION];
    if (to) U16(g_lab_entry) = to;
}

/* True once the selected entry has been chosen. */
static bool menu_chosen(struct menu *m) {
    ICOUNT(8);
    if (buttons_pressed() & 1 || m->clicked) {
        U16(cursor_frame()) = CURSOR_PRESSED;
        m->wait = 5;
    }
    return I16(cursor_frame()) == CURSOR_CHOOSES;
}

/* Show the next frame. `last` is where the menu remembers the entry whose text is shown. */
static void menu_frame(gptr last) {
    ICOUNT(12);
    if (U16(last) != U16(g_lab_entry)) {
        U16(last) = U16(g_lab_entry);
        U8(g_mechlab_redraw_info) = 1;
    }
    U16(BUTTON(U32(g_buttons), PANELS) + BTN_FRAME) = U16(g_lab_escaped);
    lab_frame(0);
    mechlab_present();
}

/* Ask a question (g_message_buffer) in the panel. Returns 1 for the left answer, which is selected first, 0 for the
   right one and -1 for Escape. */
int32_t mechlab_ask(void) {
    enum { YES = 1, NO = 2 };
    struct before before;
    struct menu m = {0};
    int32_t result = 0;
    ICOUNT(40);
    menu_save(&before);
    panel_make_dark();
    menu_open(SCREEN_QUESTION, g_lab_places_question, 0);
    for (bool done = false; !done;) {
        mechlab_update_enabled();
        int32_t key = menu_read(&m, 0xFE);
        if (menu_escape(&m)) done = true, result = -1;
        menu_move(&m, question_moves, key);
        if (menu_chosen(&m)) {
            ICOUNT(20);
            if (ENTRY == YES || ENTRY == NO) {
                result = ENTRY == YES;
                mechlab_press_button(ENTRIES_QUESTION, result ? 0 : 1);
                done = true;
            }
            U8(g_mechlab_redraw_info) = 1;
        }
        menu_frame(g_lab_last_question);
    }
    mechlab_panel_fade_out();
    menu_restore(&before);
    mechlab_draw_panel();
    return result;
}

/* Put a question in g_message_buffer and ask it: message `id` with up to three texts or numbers. */
static bool ask(int32_t id, uint32_t a, uint32_t b, uint32_t c) {
    call_guest_cdecl(w_sprintf, 5, g_message_buffer, lang_string(id), a, b, c);
    return (int16_t)mechlab_ask() == 1;
}

/* Message `id` in a box, until a key is pressed. */
static void message_box(int32_t id, int32_t y0, int32_t y1) {
    ICOUNT(8);
    text_box_show(lang_string(id), 0x28, y0, 0x118, y1);
}

/* ---- choosing out of many: a tournament, a photo, a pilot -------------------------------------------- */

/* The mouse there: a click on an arrow or the wheel scrolls, for which `key` becomes the one that does so, and a click on
   SELECT chooses. One on a pilot of the simulator selects that one: then this returns its number, else -1. */
static int32_t scroll_mouse(struct menu *m, int32_t number, int32_t *key) {
    enum { SELECT = 1, LEFT = 2, RIGHT = 3 };
    if (ENTRY == SELECT && m->there && being_chosen()) return -1;
    bool arrow = m->mouse.left && (m->pointed == LEFT || m->pointed == RIGHT);
    if (m->mouse.wheel || arrow) {
        bool right = arrow ? m->pointed == RIGHT : m->mouse.wheel < 0;
        U16(g_lab_entry) = SELECT;
        *key = right ? KEY_RIGHT : KEY_LEFT;
        return -1;
    }
    if (m->mouse.left && m->pointed == SELECT) {
        U16(g_lab_entry) = SELECT;
        cursor_jump(m);
        m->clicked = true;
    }
    return m->mouse.left && !m->pointed && U8(g_mechlab_busy + 1) ? lab_opponent_at(number, m->mouse.x, m->mouse.y) : -1;
}

/* SELECT, and two arrows that scroll through the choices. `callback` is a guest function that shows a choice and keeps
   its number (int16, whose address it gets) in range. The question is in g_message_buffer. Returns the number, or -1
   after Escape. */
int16_t lab_scroll(uint32_t callback) {
    enum { SELECT = 1, LEFT = 2, RIGHT = 3, TEXT_SIZE = 400 };
    struct before before;
    struct menu m = {.own_mouse = true};
    bool done = false, scrolled = false, escaped = false;
    ICOUNT(90);
    gptr number = stack_alloc(4), text = stack_alloc(TEXT_SIZE);
    U16(number) = U16(g_lab_scroll_start);
    gmemcpy(text, g_message_buffer, TEXT_SIZE);
    U8(text + TEXT_SIZE - 2) = 0;
    menu_save(&before);
    panel_make_dark();
    menu_open(SCREEN_SCROLL, g_lab_places_scroll, 0);
    if (callback) call_guest_at(callback, number, callback, 0, 1);
    while (!done) {
        ICOUNT(40);
        mechlab_update_enabled();
        int32_t key = menu_read(&m, 0xFE);
        if (!(uint16_t)m.key) scrolled = false;             /* one step for each press */
        if (buttons_pressed() & 2) m.key = KEY_ESCAPE;
        if (menu_escape(&m)) done = escaped = true;
        if (U8(g_mechlab_busy + 1)) palette_pulse(g_screen, 0xF8);
        int32_t read = key, card = scroll_mouse(&m, I16(number), &key);
        bool by_mouse = key != read;
        if (by_mouse) scrolled = false;
        if (card >= 0 && card != I16(number)) {
            U16(number) = (uint16_t)card;
            U8(g_mechlab_redraw_info) = 1;
            if (callback) call_guest_at(callback, number, callback, 0, callback);
            gstrcpy(g_message_buffer, text);
            mechlab_update_enabled();
            mechlab_draw_panel();
        }
        if (ENTRY == SELECT && !scrolled && (to_the_right(key) || to_the_left(key))) {
            ICOUNT(24);
            U16(g_lab_entry) = to_the_right(key) ? RIGHT : LEFT;
            U16(number) += to_the_right(key) ? 1 : 0xFFFF;
            U8(g_mechlab_redraw_info) = 1;
            if (callback) call_guest_at(callback, number, callback, 0, callback);
            m.wait = 5;
            m.there = false;
            scrolled = true;
            U16(cursor_frame()) = CURSOR_PRESSED;
            gstrcpy(g_message_buffer, text);
            mechlab_update_enabled();
            mechlab_draw_panel();
            if (by_mouse) cursor_jump(&m);
        }
        if ((ENTRY == RIGHT || ENTRY == LEFT) && m.there) {
            ICOUNT(8);
            mechlab_press_button(ENTRIES_SCROLL, (uint32_t)(ENTRY - 1));
            U16(g_lab_entry) = SELECT;
        }
        if (menu_chosen(&m)) {
            ICOUNT(20);
            if (ENTRY == SELECT && m.there && U8(g_mechlab_enabled + SELECT)) {
                done = true;
                mechlab_press_button(ENTRIES_SCROLL, (uint32_t)(ENTRY - 1));
                U8(g_mechlab_redraw_info) = 1;
                U16(g_lab_label_frames) = 6;
            }
            bool tournament = U8(g_mechlab_busy);
            if (!U8(g_melee_extra) && ENTRY == SELECT && m.there && tournament && I16(number) > 0 && !U8(g_mechlab_enabled + SELECT)) {
                ICOUNT(29);
                gptr behind = stack_alloc(12);
                saved_rect_create(behind, 0x28, 0x1C, 0x118, 0x74);
                screen_fill_rect(g_screen, 0x28, 0x1C, 0x118, 0x74, 0);
                message_box(0x95, 0x1C, 0x74);
                screen_copy_rect(g_screen, 0, 0, 0x140, 0x80);
                saved_rect_restore(behind);
                stack_free(12);
            }
        }
        menu_frame(g_lab_last_scroll);
    }
    U8(g_lab_cant_select) = 0;
    if (!U8(g_lab_panel_stays) || m.key == KEY_ESCAPE) mechlab_panel_fade_out();
    U8(g_lab_panel_stays) = 0;
    menu_restore(&before);
    U16(g_lab_scroll_start) = 0;
    int16_t result = escaped ? -1 : I16(number);
    stack_free(TEXT_SIZE);
    stack_free(4);
    return result;
}

#define DIR_NAME 0x1E                                   /* of the file, in what readdir returns: always opendir's record */

/* Keep the number at `index` from 0 to `count` - 1, going round. */
static void wrap(gptr index, gptr count) {
    ICOUNT(9);
    if (I16(index) < 0) U16(index) = (uint16_t)(U16(count) - 1);
    if (I16(count) <= I16(index)) U16(index) = 0;
}

/* The names of the tournaments' files. The game's own list has room for ten; the ones after that are in memory
   allocated when an eleventh is found. */
enum { OWN_NAMES = 10, MOST_TOURNAMENTS = 1000, FILE_NAME = 9 };
static gptr more_names;

gptr tournament_name(int32_t i) {
    return i < OWN_NAMES ? g_tournament_names + (uint32_t)i * FILE_NAME : more_names + (uint32_t)(i - OWN_NAMES) * FILE_NAME;
}

/* Make room for name `i`. False if there are too many. */
static bool tournament_name_fits(int32_t i) {
    if (i == OWN_NAMES && !more_names) more_names = mem_alloc((MOST_TOURNAMENTS - OWN_NAMES) * FILE_NAME);
    return i < OWN_NAMES || (more_names && i < MOST_TOURNAMENTS);
}

/* Sort the tournaments by their fees. */
void tournaments_sort(int32_t count_arg) {
    enum { FEE = 0x1E, OTHER = 0x04, PATH = 0x24, SIZE = 0x38 };
    static uint32_t fees[MOST_TOURNAMENTS];
    int16_t count = (int16_t)count_arg;
    gptr read = stack_alloc(SIZE), other = read + OTHER, path = read + PATH;
    ICOUNT(35);
    for (int16_t i = 0; i < count; i++) {
        ICOUNT(75);
        gstrcpy(path, TOURNAMENT_NAME(i));
        gstrcpy(path + (uint32_t)strlen(gstr(path)), 0x80D5C /* ".trn" */);
        uint32_t fd = (uint32_t)(int16_t)call_guest_cdecl(w_sopen, 2, path, 0x200);
        if (fd == 0xFFFFFFFF) {
            call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0xA8), path);
            fatal_error(g_message_buffer, 0x10CB, 0x80D61 /* "mechlab.cpp" */);
        }
        call_guest(w_lseek, fd, FEE, 0, 0);
        U32(read) = 0;
        call_guest(w_read, fd, read, 4, 0);
        call_guest(w_close, fd, 0, 0, 0);
        fees[i] = U32(read);
    }
    for (bool swapped = true; swapped;) {
        swapped = false;
        for (int32_t i = 0; i < count - 1; i++) {
            ICOUNT(12);
            if (fees[i] <= fees[i + 1]) continue;
            ICOUNT(110);
            uint32_t t = fees[i];
            fees[i] = fees[i + 1];
            fees[i + 1] = t;
            gstrcpy(other, TOURNAMENT_NAME(i));
            gstrcpy(TOURNAMENT_NAME(i), TOURNAMENT_NAME(i + 1));
            gstrcpy(TOURNAMENT_NAME(i + 1), other);
            swapped = true;
        }
    }
    stack_free(SIZE);
}

/* The callback for tournaments. The first call lists the files. The shareware version has only
   the first tournament. */
void choose_tournament(gptr index) {
    ICOUNT(40);
    if (!U16(g_tournament_files)) {
        uint32_t dir = call_guest(w_opendir, 0x80D6D /* "*.trn" */, 0, 0, 0);
        if (call_guest(w_readdir, dir, 0, 0, 0)) {
            do {
                if (!tournament_name_fits(I16(g_tournament_files))) break;
                gptr name = TOURNAMENT_NAME(I16(g_tournament_files));
                ICOUNT(120);
                gmemcpy(name, dir + DIR_NAME, 9);
                for (uint32_t i = 0; i < 9; i++)
                    if (U8(name + i) == '.') U8(name + i) = 0;
                U16(g_tournament_files)++;
            } while (call_guest(w_readdir, dir, 0, 0, 0));
            call_guest(w_closedir, dir, 0, 0, 0);
        } else {
            call_guest(w_closedir, dir, 0, 0, 0);
            fatal_message(0x9C, 0x110C, 0x80D73 /* "mechlab.cpp" */);
        }
        tournaments_sort(I16(g_tournament_files));
    }
    wrap(index, g_tournament_files);
    lab_show_tournament(I16(index));
    U8(g_lab_cant_select) = !U8(g_melee_extra) && I16(index) > 0;
}

/* The callback for the photo of a new pilot, whose record is the second one. `step` is for photo_draw. As in the
   original it goes forward from a photo that can't be chosen, also when the player scrolls back. */
void choose_photo(gptr index, uint32_t unused1, uint32_t unused2, uint32_t step) {
    (void)unused1, (void)unused2;
    ICOUNT(60);
    if (I16(g_new_pilot_photo) != I16(index)) step = 1;
    wrap(index, g_photos);
    sprite_delete(U32(g_pilot2) + PILOT_PHOTO);
    lab_show_pilot(U32(g_pilot2));
    U16(index) = (uint16_t)photo_draw(0x0C, 6, I16(index), (uint8_t)step);
    gmemcpy(U32(g_pilot2) + PILOT_PHOTO + 4, U32(g_photo) + 4, 0x90);
    robot_palette_build(U32(g_pilot2), 0);
    U8(g_lab_colors_new) = 1;
    frame_save(U32(g_buttons));
    U16(g_new_pilot_photo) = U16(index);
}

/* The callback for the pilots saved in files. */
void choose_saved_pilot(gptr index) {
    ICOUNT(28);
    wrap(index, g_saved_pilots);
    U8(g_pilot_keep_photos) = 1;
    pilot_load(U32(g_pilot2), saved_pilot_name(I16(index)));
    lab_show_pilot(U32(g_pilot2));
    U16(0x90AA2) = U16(index);                              /* not used */
}

/* The callback for opponents in the simulator: the pilots of the tournament, then the saved ones. */
void choose_opponent(gptr index) {
    ICOUNT(25);
    if (I16(index) < 0) U16(index) = 0;
    if (I16(index) >= I16(U32(g_pilot1) + PILOT_RANKED) + 1 + I16(g_saved_pilots))
        U16(index) = (uint16_t)(U16(U32(g_pilot1) + PILOT_RANKED) + U16(g_saved_pilots));
    lab_show_opponents(I16(index));
}

/* The file of a saved pilot in the list. */
gptr saved_pilot_name(int16_t number) { return U32(g_saved_pilot_names) + (uint32_t)(number * SAVED_NAME_SIZE); }

/* For renaming, the list has the first player's pilot too. */
static struct { bool wanted; uint16_t number; } own_file;

/* Count the pilots saved in files besides the first player's, and put their names in the list if there is one.
   Returns 1 if there is only the first player's. */
int16_t list_saved_pilots(void) {
    ICOUNT(50);
    U16(g_saved_pilots) = 0;
    gstrcpy(g_message_buffer, g_data_path);
    gstrcpy(g_message_buffer + (uint32_t)strlen(gstr(g_message_buffer)), 0x80D91 /* "*.chr" */);
    int16_t own = 0;
    uint32_t dir = call_guest(w_opendir, g_message_buffer, 0, 0, 0);
    while (call_guest(w_readdir, dir, 0, 0, 0)) {
        gptr name = dir + DIR_NAME;
        ICOUNT(30);
        str_upper(name);
        if (!call_guest(w_strcmp, name, pilot_filename(U32(g_pilot1), U32(g_pilot1) + PILOT_NAME), 0, 0)) {
            own = 1;
            own_file.number = U16(g_saved_pilots);
            if (!own_file.wanted) continue;
        }
        if (U32(g_saved_pilot_names)) gmemcpy(saved_pilot_name(I16(g_saved_pilots)), name, SAVED_NAME_SIZE);
        U16(g_saved_pilots)++;
    }
    call_guest(w_closedir, dir, 0, 0, 0);
    return U16(g_saved_pilots) ? 0 : own;
}

/* Make the list and fill it; `line` and `file` are for the error. */
void saved_pilots_open(int32_t line, gptr file) {
    ICOUNT(12);
    U32(g_saved_pilot_names) = mem_alloc((uint32_t)(I16(g_saved_pilots) * SAVED_NAME_SIZE));
    if (!U32(g_saved_pilot_names)) fatal_message(0xA7, line, file);
    list_saved_pilots();
}

void saved_pilots_close(void) {
    ICOUNT(8);
    if (U32(g_saved_pilot_names)) call_guest(w_free, U32(g_saved_pilot_names), 0, 0, 0);
    U32(g_saved_pilot_names) = 0;
}

/* ---- the robot ------------------------------------------------------------------------------------------- */

static int32_t robot_price(int32_t model) { return I32(g_robot_prices + (uint32_t)model * 4); }

/* The model of robot `entry` on offer. */
static int32_t offered_model(gptr pilot, int32_t entry) {
    int32_t model = 0;
    ICOUNT(32 * 14);
    for (int32_t i = 0; i < 32 && entry >= 1; i++)
        if (U32(pilot + PILOT_OFFERS) & 1u << i) model = i, entry--;
    return model;
}

/* Trade the robot for `model`: ask, and take it with the difference in money. The upgrades stay with the old one. */
static void trade_for(gptr pilot, int32_t model) {
    int32_t worth = I32(pilot + PILOT_ROBOT_WORTH), price = robot_price(model);
    bool yes;
    ICOUNT(35);
    if (worth > price) {
        gptr money = money_format(worth - price), other = lang_string(0x20 + model);
        yes = ask(0x207, lang_string(0x20 + pilot_model(pilot)), other, money);
    } else if (worth < price) {
        gptr other = lang_string(0x20 + model), money = money_format(price - worth);
        yes = ask(0x208, lang_string(0x20 + pilot_model(pilot)), money, other);
    } else {                                             /* never with the game's prices; the names are the wrong way round */
        gptr own = lang_string(0x20 + pilot_model(pilot));
        yes = ask(0x209, lang_string(0x20 + model), own, 0);
    }
    if (yes) {
        ICOUNT(60);
        model = offered_model(pilot, ENTRY);
        U8(pilot + PILOT_MODEL) = (uint8_t)model;
        U32(pilot + PILOT_OFFERS) ^= 1u << model;
        U8(g_lab_offers)--;
        U16(g_lab_entry) = 0;
        U32(pilot + PILOT_MONEY) += U32(pilot + PILOT_ROBOT_WORTH) - (uint32_t)robot_price(pilot_model(pilot));
        U16(pilot + PILOT_UPGRADES) &= 0x8000;
        U16(pilot + PILOT_UPGRADES + 2) &= 0x8000;
        robot_load_limits(pilot_model(pilot));
    }
    lab_show_pilot(pilot);
    pilot_update_prices(pilot);
    pilot_drop_unaffordable(pilot);
}

/* The menu with the robots on offer. The shareware version has only the first four. */
void lab_trade(void) {
    enum { FREE_MODELS = 4, WIDTH = 0x3A };
    struct before before;
    struct menu m = {0};
    gptr pilot = U32(g_pilot1), places = stack_alloc(PLACES_SIZE);
    ICOUNT(110 + 32 * 9);
    menu_save(&before);
    U16(g_lab_details) = 0;
    mechlab_panel_fade_out();
    U8(g_lab_offers) = (uint8_t)__builtin_popcount(U32(pilot + PILOT_OFFERS));
    gmemset(places, 0, PLACES_SIZE);
    for (int32_t i = 0; i < U8(g_lab_offers) && i < PLACES - 1; i++) {
        gptr place = places + (uint32_t)(i + 1) * 4;
        U16(place) = (uint16_t)(0xA0 - U8(g_lab_offers) * (WIDTH / 2) + i * WIDTH + WIDTH / 2);
        U16(place + 2) = 0xAA;
    }
    menu_open(SCREEN_TRADE, places, 0);
    lab_show_pilot(U32(g_pilot1));

    bool done = false, traded = false;
    while (!done) {
        ICOUNT(45);
        int32_t key = menu_read(&m, 0xFE);
        if (m.key == KEY_ESCAPE || buttons_pressed() & 2) done = true;
        if (m.selected) lab_show_pilot(U32(g_pilot1));
        if (m.there && to_the_right(key) && ENTRY < U8(g_lab_offers)) {
            U16(g_lab_entry)++;
            lab_show_pilot(U32(g_pilot1));
        }
        if (m.there && to_the_left(key) && ENTRY > 1) {
            U16(g_lab_entry)--;
            lab_show_pilot(U32(g_pilot1));
        }
        if (menu_chosen(&m)) {
            int32_t model = offered_model(U32(g_pilot1), ENTRY);
            if (!U8(g_melee_extra) && model >= FREE_MODELS) {
                message_box(0x94, 0x2C, 0x74);
                lab_frame(0);
                anim_table_new_frame(U32(g_anim_table));
                screen_present_all();
            } else {
                trade_for(U32(g_pilot1), model);
            }
            traded = true;
            break;
        }
        menu_frame(g_lab_last_trade);
    }
    if (!traded) mechlab_panel_fade_out();
    ICOUNT(34);
    robot_load_limits(pilot_model(U32(g_pilot1)));
    U8(U32(g_player1) + HAR_PRESSED) &= 0xFC;
    menu_restore(&before);
    mechlab_draw_panel();
    stack_free(PLACES_SIZE);
}

/* The robot stands still, seen from the front, unless the mouse has turned it. */
static void robot_stand(void) {
    if (lab_robot_spins()) return;
    gptr frame = BUTTON(U32(g_buttons), ROBOTS + pilot_model(U32(g_pilot1))) + BTN_FRAME;
    if (I16(frame) < 3) U16(frame) = 1;
}

/* Show the colours for sale (paint.c), with offer `*entry` selected, until one is chosen and the question about it answered, or
   until the player leaves, which returns false. The panel is dark before and afterwards. The robot shows the selected ones. */
static bool paint_visit(gptr pilot, int32_t *entry) {
    struct menu m = {0};
    gptr places = stack_alloc(PLACES_SIZE);
    int count = paint_offers(pilot);
    if (*entry > count) *entry = count;
    gmemset(places, 0, PLACES_SIZE);
    for (int i = 0; i < count; i++) {
        U16(places + (uint32_t)(i + 1) * 4) = (uint16_t)paint_offer_x(i, count);
        U16(places + (uint32_t)(i + 1) * 4 + 2) = 0xC0;                   /* below the faces */
    }
    lab_show_pilot(pilot);                               /* with the money that is left */
    paint_preview(pilot, *entry - 1);
    paint_menu_begin(pilot);
    U8(g_mechlab_redraw_info) = 1;
    menu_open_at(SCREEN_PAINT, places, 0, *entry);
    paint_fade_photos(0);
    stack_free(PLACES_SIZE);
    U16(g_lab_last_trade) = 0;                           /* the line about the selected one is new */

    bool asked = false;
    while (!asked) {
        int32_t key = menu_read(&m, 0xFE);
        *entry = ENTRY;
        if (m.key == KEY_ESCAPE || buttons_pressed() & 2) break;
        if (m.there && to_the_right(key) && *entry < count) ++*entry;
        if (m.there && to_the_left(key) && *entry > 1) --*entry;
        if (*entry != ENTRY || m.selected) {
            U16(g_lab_entry) = (uint16_t)*entry;
            paint_preview(pilot, *entry - 1);
            mechlab_draw_panel();
        }
        palette_pulse(g_screen, PAINT_SELECTED);
        robot_stand();
        if (menu_chosen(&m) && paint_can_pay(pilot, *entry - 1)) {
            asked = true;
            char price[32];
            snprintf(price, sizeof price, "%s", gstr(money_format(paint_price(pilot, *entry - 1))));
            snprintf(gstr(g_message_buffer), 200, "BUY LEVEL %i OF THE COLORS OF %s FOR %s?", paint_offer_level(pilot, *entry - 1),
                     paint_offer_name(pilot, *entry - 1), price);
            if ((int16_t)mechlab_ask() == 1) paint_buy(pilot, *entry - 1);
        } else {
            menu_frame(g_lab_last_trade);
        }
    }
    if (!asked) mechlab_panel_fade_out();
    paint_menu_end();
    U8(U32(g_player1) + HAR_PRESSED) &= 0xFC;
    return asked;
}

/* The shop for colours. After each answer it is there again, as long as something is on offer. */
static void lab_paint(void) {
    struct before before;
    gptr pilot = U32(g_pilot1);
    int32_t entry = 1;
    menu_save(&before);
    U16(g_lab_details) = 0;
    mechlab_panel_fade_out();
    while (paint_offers(pilot) && paint_visit(pilot, &entry)) U16(g_lab_details) = 0;
    menu_restore(&before);
    lab_show_pilot(pilot);                               /* in its own colours again */
}

/* ---- several levels at once -------------------------------------------------------------------------------- */

struct purchase purchase;

int purchase_level(gptr pilot) {
    return (int)(purchase.upgrade ? upgrade_level(pilot, purchase.which) : ability(pilot, purchase.which));
}

/* What the next `count` levels cost together. */
int32_t purchase_price(gptr pilot, int count) {
    uint32_t level = (uint32_t)purchase_level(pilot);
    int32_t price = 0;
    for (uint32_t i = 0; i < (uint32_t)count; i++)
        price += purchase.upgrade ? upgrade_price(pilot, purchase.which, level + 1 + i) : training_price(level + i);
    return price;
}

/* As many levels as the pilot can pay for and as there are. */
static int purchase_most(gptr pilot) {
    int left = (purchase.upgrade ? (int)upgrade_limit(purchase.which) : HIGHEST_ABILITY) - purchase_level(pilot), n = 0;
    while (n < left && purchase_price(pilot, n + 1) <= I32(pilot + PILOT_MONEY)) n++;
    return n;
}

/* Make the colour of the chosen ones yellow, `level` of 63 bright. palette_pulse would only know the lab's own colour. */
static void yellow_set(int level) {
    gptr yellow = stack_alloc(4);
    U8(yellow) = U8(yellow + 1) = (uint8_t)level;
    U8(yellow + 2) = 0;
    set_palette_range(g_screen, PURCHASE_COLOR, 1, yellow);
    stack_free(4);
}

/* Down to half as bright and back again, as fast as palette_pulse. */
static void yellow_pulse(void) {
    int phase = get_ticks() & 0x7F;
    yellow_set(63 - (phase < 64 ? phase : 127 - phase) / 2);
}

/* Put the question whether to buy one more level of an upgrade, or with g_lab_buying off to sell the last one, in
   g_message_buffer. */
static void upgrade_question(int u) {
    static const uint16_t question[UPGRADES] = {        /* to sell; to buy it is the next one */
        [ARM_SPEED] = 0x20A, [ARM_POWER] = 0x20C, [LEG_SPEED] = 0x20A, [LEG_POWER] = 0x20C,
        [ARMOR] = 0x210, [STUN_RESISTANCE] = 0x20E,
    };
    gptr price = money_format(upgrade_cost(u)), part = upgrades[u].part ? upgrade_part(u) : 0;
    uint32_t level = upgrade_level(U32(g_pilot1), u) + 1 + U8(g_lab_buying);
    int32_t id = question[u] + U8(g_lab_buying);
    gptr format = lang_string(id);
    if (part) call_guest_cdecl(w_sprintf, 5, g_message_buffer, format, level, part, price);
    else call_guest_cdecl(w_sprintf, 4, g_message_buffer, format, level, price);
}

/* The original's question for one level, and our own for more. */
static bool purchase_confirm(gptr pilot) {
    char cost[32], part[24] = "";
    int u = purchase.which;
    snprintf(cost, sizeof cost, "%s", gstr(money_format(purchase_price(pilot, purchase.count))));
    if (purchase.upgrade && purchase.count == 1) {
        upgrade_question(u);
    } else if (purchase.upgrade) {
        static const char *const names[UPGRADES] = {
            [ARM_SPEED] = " SPEED", [ARM_POWER] = " POWER", [LEG_SPEED] = " SPEED", [LEG_POWER] = " POWER",
            [ARMOR] = "ARMOR PLATING", [STUN_RESISTANCE] = "STUN RESISTANCE",
        };
        if (upgrades[u].part) snprintf(part, sizeof part, "%s", gstr(upgrade_part(u)));
        snprintf(gstr(g_message_buffer), 200, "BUY %d %s%s LEVELS FOR %s?", purchase.count, part, names[u], cost);
    } else if (purchase.count == 1) {
        gptr price = money_format(purchase_price(pilot, 1));
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0x204 + u), price);
    } else {
        snprintf(part, sizeof part, "%s", gstr(lang_string(0x243 + u)));
        snprintf(gstr(g_message_buffer), 200, "TAKE %d %s COURSES FOR %s?", purchase.count, part, cost);
    }
    yellow_set(63);                                      /* it doesn't pulse meanwhile */
    purchase.asking = true;
    U8(g_mechlab_redraw_info) = 1;
    bool yes = (int16_t)mechlab_ask() == 1;
    purchase.asking = false;
    return yes;
}

/* Ask, and pay for the levels. True if that is done. */
static bool purchase_ask(gptr pilot) {
    bool yes = purchase_confirm(pilot);
    if (yes) {
        uint32_t level = (uint32_t)(purchase_level(pilot) + purchase.count);
        I32(pilot + PILOT_MONEY) -= purchase_price(pilot, purchase.count);
        if (purchase.upgrade) upgrade_set(pilot, purchase.which, level);
        else ability_set(pilot, purchase.which, level);
    }
    purchase.choosing = !yes && purchase.most > 1;
    pilot_update_prices(pilot);
    lab_show_pilot(pilot);
    mechlab_draw_panel();
    U8(g_mechlab_redraw_info) = 1;
    mechlab_panel_fade_in();
    return yes;
}

/* The mouse there: the wheel, or a click on the gauge, changes the number, which is returned. A click on the entry that is
   chosen buys them, and one on another entry goes back to the menu, for which `leave` is set. */
static int purchase_mouse(struct menu *m, gptr pilot, bool *leave) {
    enum { AROUND = 4 };
    int count = purchase.count + m->mouse.wheel;
    if (!m->mouse.left || being_chosen()) return count;
    if (m->pointed == ENTRY) {
        cursor_jump(m);
        m->clicked = true;
    } else if (m->pointed) {
        *leave = true;
    }
    struct gauge g = purchase_gauge();
    if (!mouse_in(&m->mouse, g.x, g.y - AROUND, g.x + g.cells * g.cell - 1, g.y + 2 + AROUND)) return count;
    count = (m->mouse.x - g.x) / g.cell - purchase_level(pilot);
    return count < 1 ? 1 : count > purchase.most ? purchase.most : count;
}

/* Choose how many levels to buy with left and right. Returns once they are paid for, or after Escape or kick; NO goes back to
   choosing. */
static void purchase_choose(gptr pilot, gptr last) {
    struct menu m = {.there = true, .own_mouse = true};
    bool leave = false;
    U8(g_mechlab_redraw_info) = 1;
    menu_frame(last);                                    /* past the press that led here */
    while (!leave || buttons_pressed() & 2) {            /* a kick that is still held would leave the menu too */
        int32_t key = menu_read(&m, 0xFE);
        int count = purchase_mouse(&m, pilot, &leave) + (to_the_right(key) ? 1 : to_the_left(key) ? -1 : 0);
        if (m.key == KEY_ESCAPE || buttons_pressed() & 2) leave = true;
        if (!leave && count != purchase.count && count >= 1 && count <= purchase.most) {
            purchase.count = count;
            lab_show_pilot(pilot);
            U8(g_mechlab_redraw_info) = 1;
        }
        if (!leave && menu_chosen(&m)) leave = purchase_ask(pilot);
        yellow_pulse();
        menu_frame(last);
    }
    U8(U32(g_player1) + HAR_PRESSED) &= 0xFC;
}

/* Buy levels of an upgrade or of an ability, for the selected entry of its menu. If there is only one to buy, it is asked for
   at once. */
static void buy_levels(bool upgrade, int which) {
    gptr pilot = U32(g_pilot1);
    mechlab_press_button(upgrade ? ENTRIES_ROBOT : ENTRIES_TRAINING, (uint32_t)(ENTRY - 1));
    purchase = (struct purchase){.choosing = true, .upgrade = upgrade, .which = which, .count = 1};
    purchase.most = purchase_most(pilot);
    yellow_pulse();
    if (purchase.most > 1) {
        lab_show_pilot(pilot);
        purchase_choose(pilot, upgrade ? g_lab_last_robot : g_lab_last_training);
    } else {
        purchase.asking = true;                          /* so the texts beside the menu stay as they are */
        lab_show_pilot(pilot);
        purchase_ask(pilot);
    }
    purchase.choosing = false;
    set_palette_range(g_screen, PURCHASE_COLOR, 1, g_robot_palette + 3 * PURCHASE_COLOR);
}

/* ---- colours, buying and selling --------------------------------------------------------------------------- */

/* The menu with the colours that a part of the robot can have (paint.c). The robot shows the selected one. Escape and kick
   go back to the one it had. */
static void lab_swatches(uint32_t which) {
    enum { FIRST_WAIT = 10, NEXT_WAIT = 3, BELOW = 0xC0 };        /* frames before a held key goes on */
    struct before before;
    struct menu m = {.own_mouse = true};
    gptr pilot = U32(g_pilot1), places = stack_alloc(PLACES_SIZE);
    menu_save(&before);
    U16(g_lab_details) = 0;
    mechlab_panel_fade_out();
    paint_swatches_begin(pilot, which);
    gmemset(places, 0, PLACES_SIZE);
    U16(places + 4) = (uint16_t)paint_swatch_x();        /* the cursor's only place, which moves */
    U16(places + 4 + 2) = BELOW;
    U8(g_mechlab_redraw_info) = 1;
    menu_open(SCREEN_SWATCHES, places, 0);
    yellow_pulse();
    paint_show_swatches(pilot, true);

    int32_t held = 0;
    int wait = 0;
    bool chosen = false;
    for (;;) {
        menu_read(&m, 0xFE);
        if (m.key == KEY_ESCAPE || buttons_pressed() & 2) break;
        int32_t key = 0;
        if (m.key != held) key = held = m.key, wait = FIRST_WAIT;
        else if (held && !--wait) key = held, wait = NEXT_WAIT;
        if (!being_chosen()) {
            int at = m.mouse.moved || m.mouse.left ? paint_swatch_at(m.mouse.x, m.mouse.y) : -1;
            bool other = paint_swatches_move(pilot, to_the_right(key) - to_the_left(key), (key == KEY_DOWN) - (key == KEY_UP));
            other |= paint_swatches_scroll(pilot, -m.mouse.wheel) | paint_swatches_select(pilot, at);
            if (other) U8(g_mechlab_redraw_info) = 1;
            U16(g_lab_places + 4) = (uint16_t)paint_swatch_x();
            if (m.mouse.left && at >= 0) {
                cursor_jump(&m);
                m.clicked = true;
            }
        }
        robot_stand();
        if ((chosen = menu_chosen(&m))) break;
        yellow_pulse();
        menu_frame(g_lab_last_trade);
    }
    paint_show_swatches(pilot, false);
    menu_frame(g_lab_last_trade);
    paint_swatches_end(pilot, chosen);
    set_palette_range(g_screen, PAINT_SELECTED, 1, g_robot_palette + 3 * PAINT_SELECTED);
    mechlab_panel_fade_out();
    U8(U32(g_player1) + HAR_PRESSED) &= 0xFC;
    menu_restore(&before);
    lab_show_pilot(pilot);
    stack_free(PLACES_SIZE);
}

/* Move to PAINT, at the right end of the BUY menu, or back. True if that is where `key` leads. */
static bool paint_move(const struct menu *m, int32_t key) {
    enum { ARMS = 6, LEGS = 7, STUN = 9 };               /* the entries next to it */
    if (!m->there) return false;
    if (ENTRY == PAINT) {
        if (to_the_left(key)) U16(g_lab_entry) = key == KEY_HOME ? ARMS : key == KEY_END ? STUN : LEGS;
        return true;
    }
    if (key != KEY_RIGHT || (ENTRY != ARMS && ENTRY != LEGS && ENTRY != STUN)) return false;
    U16(g_lab_entry) = PAINT;
    return true;
}

/* The word DONE, down the side of a menu, and what it needs to know about the robot. */
static void show_done(uint16_t screen, gptr pilot) {
    ICOUNT(30);
    U16(g_mechlab_screen) = screen;
    gptr text = lang_string(0x1DB);
    text_draw_wrapped(U32(g_font), 0x1D, I16(g_lab_quit_y), text, 0x46, 0xFF, 12, 8, 6, 0);
    robot_load_limits(pilot_model(U32(g_pilot1)));
    pilot_update_prices(pilot);
}

/* Buy the next level of an upgrade, or sell the last one. */
static void change_upgrade(gptr pilot, int u) {
    if (FIXED && U8(g_lab_buying)) {
        buy_levels(true, u);
        return;
    }
    ICOUNT(37);
    mechlab_press_button(ENTRIES_ROBOT, (uint32_t)(ENTRY - 1));
    upgrade_question(u);
    if (u == ARM_SPEED || u == LEG_SPEED) {              /* with the texts beside the menu, unlike mechlab_ask */
        mechlab_panel_fade_out();
        U8(g_lab_panel_dark) = 1;
    }
    if ((int16_t)mechlab_ask() == 1) {
        int32_t change = U8(g_lab_buying) ? 1 : -1;
        gptr p = U32(g_pilot1);
        ICOUNT(23);
        I32(p + PILOT_MONEY) -= change * upgrade_cost(u);
        upgrade_set(p, u, upgrade_level(p, u) + (uint32_t)change);
        lab_show_pilot(p);
    }
    pilot_update_prices(pilot);
    mechlab_draw_panel();
    mechlab_panel_fade_in();
}

/* The menu for the robot's colours and for buying or selling (g_lab_buying) upgrades. */
void lab_upgrades(gptr pilot) {
    enum { COLORS = 17 };                                /* the last one is that of the photo */
    struct menu m = {0};
    ICOUNT(60);
    U16(g_lab_details) = 0;
    mechlab_panel_fade_out();
    show_done(SCREEN_ROBOT, pilot);
    menu_open(SCREEN_ROBOT, g_lab_places_robot, 0);
    if (paint_has_button()) {
        gptr place = g_lab_places + PAINT * 4, beside = g_lab_places + DONE * 4;
        U16(place) = U16(beside) + PAINT_DISTANCE;
        U16(place + 2) = U16(beside + 2);
    }
    for (bool done = false; !done;) {
        ICOUNT(60);
        mechlab_update_enabled();
        int32_t key = menu_read(&m, 0xFE);
        if (menu_escape(&m)) done = true;
        if (!paint_has_button() || !paint_move(&m, key)) menu_move(&m, robot_moves, key);
        if (ENTRY >= COLOR1 && ENTRY <= COLOR3) robot_stand();
        if (menu_chosen(&m)) {
            int16_t entry = ENTRY;
            ICOUNT(70);
            if (entry >= COLOR1 && entry <= COLOR3) {
                uint32_t which = (uint32_t)(entry - COLOR1 + 2) % 3;
                gptr color = U32(g_pilot1) + PILOT_COLORS + which;
                if (!FIXED && ++U8(color) >= COLORS) U8(color) = 0;
                mechlab_press_button(ENTRIES_ROBOT, 2 - which);
                if (FIXED) {
                    lab_swatches(which);
                    mechlab_draw_panel();
                    mechlab_panel_fade_in();
                }
            }
            for (int u = 0; u < UPGRADES; u++)
                if (upgrades[u].entry == entry && U8(g_mechlab_enabled + (uint32_t)entry)) change_upgrade(pilot, u);
            if (entry == TRADE && U8(g_mechlab_enabled + TRADE)) {
                mechlab_press_button(ENTRIES_ROBOT, TRADE - 1);
                lab_trade();
                pilot_update_prices(pilot);
                mechlab_draw_panel();
                mechlab_panel_fade_in();
            }
            if (entry == PAINT && paint_has_button() && U8(g_mechlab_enabled + PAINT)) {
                lab_paint();
                pilot_update_prices(pilot);
                mechlab_draw_panel();
                mechlab_panel_fade_in();
            }
            if (entry == DONE) {
                mechlab_press_button(ENTRIES_ROBOT, DONE - 1);
                done = true;
            }
            pilot_drop_unaffordable(U32(g_pilot1));
            lab_show_pilot(pilot);
            U8(g_mechlab_redraw_info) = 1;
        }
        menu_frame(g_lab_last_robot);
    }
    mechlab_panel_fade_out();
}

/* ---- training ---------------------------------------------------------------------------------------------- */

/* Pay for the next level of an ability. */
static void train(int which) {
    gptr pilot = U32(g_pilot1);
    if (FIXED) {
        buy_levels(false, which);
        return;
    }
    ICOUNT(23);
    mechlab_press_button(ENTRIES_TRAINING, (uint32_t)which);
    if (ask(0x204 + which, money_format(training_price(ability(pilot, which))), 0, 0)) {
        ICOUNT(24);
        I32(pilot + PILOT_MONEY) -= training_price(ability(pilot, which));
        ability_set(pilot, which, ability(pilot, which) + 1);
        mechlab_draw_panel();
    }
    mechlab_panel_fade_in();
}

static void lab_training(void) {
    enum { LEAVE = 4 };
    struct menu m = {0};
    gptr pilot = U32(g_pilot1);
    ICOUNT(54);
    mechlab_press_button(ENTRIES_MAIN, TRAINING - 1);
    U16(g_lab_details) = 0;
    mechlab_panel_fade_out();
    show_done(SCREEN_TRAINING, pilot);
    menu_open(SCREEN_TRAINING, g_lab_places_training, pilot);
    for (bool done = false; !done;) {
        ICOUNT(40);
        mechlab_update_enabled();
        int32_t key = menu_read(&m, 0xFE);
        if (menu_escape(&m)) done = true;
        menu_move(&m, training_moves, key);
        if (menu_chosen(&m)) {
            int16_t entry = ENTRY;
            ICOUNT(25);
            if (entry >= 1 && entry <= ABILITIES && U8(g_mechlab_enabled + (uint32_t)entry)) train(entry - 1);
            if (entry == LEAVE) {
                mechlab_press_button(ENTRIES_TRAINING, LEAVE - 1);
                done = true;
            }
            pilot_update_prices(pilot);
            pilot_drop_unaffordable(U32(g_pilot1));
            lab_show_pilot(pilot);
            U8(g_mechlab_redraw_info) = 1;
        }
        menu_frame(g_lab_last_training);
        if (buttons_pressed() & 2) done = true;
    }
    mechlab_panel_fade_out();
}

/* ---- a new tournament ---------------------------------------------------------------------------------------- */

/* What a pilot loses who can't pay for a tournament and has to work as a mechanic: until the money is back at 0, at
   200 at a time, each ability and upgrade may go down a level, the more likely the higher it is. */
static void work_as_mechanic(gptr pilot) {
    enum { WAGES = 200 };
    static const uint8_t abilities[ABILITIES] = {AGILITY, POWER, ENDURANCE};
    static const struct { uint8_t upgrade, out_of; } order[UPGRADES] = {
        {ARM_SPEED, 50}, {LEG_SPEED, 50}, {ARM_POWER, 50}, {LEG_POWER, 50}, {STUN_RESISTANCE, 65}, {ARMOR, 50},
    };
    bool weaker = false, damaged = false;
    while (I32(pilot + PILOT_MONEY) < 0) {
        ICOUNT(40);
        for (int k = 0; k < ABILITIES; k++) {
            uint32_t level = ability(pilot, abilities[k]);
            if (!level || random_below(50) >= level) continue;
            ability_set(pilot, abilities[k], level - 1);
            weaker = true;
        }
        for (int k = 0; k < UPGRADES; k++) {
            uint32_t level = upgrade_level(pilot, order[k].upgrade);
            if (!level || random_below(order[k].out_of) >= level) continue;
            upgrade_set(pilot, order[k].upgrade, level - 1);
            damaged = true;
        }
        I32(pilot + PILOT_MONEY) += WAGES;
    }
    if (weaker && damaged) message_box(0x1E1, 0x0C, 0x6E);
    else if (damaged) message_box(0x1E3, 0x28, 0x5A);
    else if (weaker) message_box(0x1E2, 0x28, 0x5A);
    U32(pilot + PILOT_MONEY) = 0;
}

/* Is the pilot sure to leave the present tournament for the one shown? As in the original, one with debts isn't told
   about the work. */
static bool leave_tournament(gptr pilot) {
    gptr own = pilot + PILOT_TOURNAMENT_NAME, other = U32(g_pilot2) + PILOT_TOURNAMENT_NAME;
    ICOUNT(30);
    str_upper(other);
    str_upper(own);
    U8(g_lab_panel_dark) = 1;
    if (U32(g_tournament_fee) > U32(pilot + PILOT_MONEY)) return ask(0x1E4, other, 0, 0);
    bool same = !call_guest(w_strcmp, own, other, 0, 0);
    return ask(same ? 0x1E6 : 0x1E5, own, other, 0);
}

/* Choose a tournament, and enter it unless this is for a new pilot, whom the caller has yet to make. Returns 0, or -1
   if none was chosen. */
int16_t lab_new_tournament(gptr pilot, uint32_t new_pilot_arg) {
    bool new_pilot = (uint16_t)new_pilot_arg;
    ICOUNT(60);
    call_guest_cdecl(w_sprintf, 2, g_message_buffer, lang_string(0x1E7));
    int16_t chosen = lab_scroll(0x45F10 /* choose_tournament */);
    if (chosen != -1 && !new_pilot && U8(pilot + PILOT_RANK) != 1) {
        if (!leave_tournament(pilot)) chosen = -1;
    } else {
        if (chosen != -1) U8(g_pilot_missing) = 0;
        mechlab_draw_panel();
    }
    mechlab_panel_fade_in();
    lab_wipe_out();
    U8(g_mechlab_busy) = 0;
    set_palette_range(g_screen, 0x80, 0x28, g_robot_palette + 0x80 * 3);
    if (chosen != -1) {
        gptr shown = U32(g_pilot2), file = shown + PILOT_TOURNAMENT_FILE;
        ICOUNT(25);
        gstrcpy(file, TOURNAMENT_NAME(chosen));
        gstrcpy(file + (uint32_t)strlen(gstr(file)), 0x80D8C /* ".trn" */);
        if (!new_pilot) {
            ICOUNT(60);
            I32(pilot + PILOT_MONEY) -= I32(g_tournament_fee);
            if (I32(pilot + PILOT_MONEY) < 0) work_as_mechanic(pilot);
            gmemcpy(pilot + PILOT_PHOTO_FILE, U32(g_pilot2) + PILOT_PHOTO_FILE, 13);
            gmemcpy(pilot + PILOT_TOURNAMENT_FILE, U32(g_pilot2) + PILOT_TOURNAMENT_FILE, 13);
            gmemcpy(pilot + PILOT_TOURNAMENT_NAME, U32(g_pilot2) + PILOT_TOURNAMENT_NAME, 31);
            tournament_enter(pilot);
            photo_draw(0, 0, -1, 0);
            gstrcpy(g_photo_file, U32(g_pilot2) + PILOT_PHOTO_FILE);
        }
    }
    lab_show_pilot(U32(g_pilot1));
    lab_wipe_in();
    lab_show_pilot(U32(g_pilot1));
    return chosen == -1 ? -1 : 0;
}

/* ---- pilots' files ----------------------------------------------------------------------------------------------- */

/* Choose one of the saved pilots, with message `question` in the panel. Returns its number, or -1. */
static int16_t choose_from_files(int32_t question) {
    call_guest_cdecl(w_sprintf, 2, g_message_buffer, lang_string(question));
    return lab_scroll(0x4733C /* choose_saved_pilot */);
}

static void delete_pilot(void) {
    enum { SIZE = 0x1AC };
    ICOUNT(60);
    gptr shown = stack_alloc(SIZE);
    if (!FIXED) mechlab_press_button(ENTRIES_MAIN, DELETE - 1);
    robot_reset(shown);
    wait_key_release(U32(g_controls));
    if (U8(U32(g_pilot1) + PILOT_NAME)) pilot_save(U32(g_pilot1));
    list_saved_pilots();
    if (!U16(g_saved_pilots)) {
        message_box(0xA0, 0x3C, 0x64);
    } else {
        saved_pilots_open(0x1385, 0x80CB8 /* "mechlab.cpp" */);
        int16_t chosen = choose_from_files(0xE3);
        if (chosen == -1) {
            mechlab_draw_panel();
            mechlab_panel_fade_in();
        } else {
            U8(g_pilot_keep_photos) = 1;
            pilot_load(shown, saved_pilot_name(chosen));
            robot_free(shown);
            U8(g_lab_panel_dark) = 1;
            bool yes = ask(0xDF, shown + PILOT_NAME, 0, 0);
            mechlab_panel_fade_in();
            if (yes) {
                ICOUNT(40);
                gstrcpy(g_message_buffer, g_data_path);
                gstrcpy(g_message_buffer + (uint32_t)strlen(gstr(g_message_buffer)), saved_pilot_name(chosen));
                call_guest(w_remove, g_message_buffer, 0, 0, 0);
            }
        }
    }
    saved_pilots_close();
    lab_show_pilot(U32(g_pilot1));
    robot_clear(shown);
    stack_free(SIZE);
    U16(g_lab_last_main) = 0;
}

static void load_pilot(void) {
    ICOUNT(50);
    mechlab_press_button(ENTRIES_MAIN, LOAD - 1);
    wait_key_release(U32(g_controls));
    if (U32(U32(g_pilot1) + PILOT_RIVALS)) pilot_save(U32(g_pilot1));
    if (list_saved_pilots()) {
        message_box(0x9F, 0x3C, 0x50);
    } else if (!U16(g_saved_pilots)) {
        message_box(0x9E, 0x3C, 0x50);
    } else {
        saved_pilots_open(0x1359, 0x80CC4 /* "mechlab.cpp" */);
        int16_t chosen = choose_from_files(0xE2);
        if (chosen != -1) U8(g_pilot_missing) = 0;
        mechlab_draw_panel();
        mechlab_panel_fade_in();
        if (chosen != -1) pilot_load(U32(g_pilot1), saved_pilot_name(chosen));
    }
    saved_pilots_close();
    lab_show_pilot(U32(g_pilot1));
    U16(g_lab_last_main) = 0;
    mechlab_draw_panel();
}

/* ---- a new pilot --------------------------------------------------------------------------------------------------- */

#define NAME_SIZE 17

/* Photos come from the players' file, or from that of the first pilot's tournament. */
static void photos_of_players(gptr file) {
    gstrcpy(g_photo_file, file);
    photo_draw(0, 0, -1, 0);
}
void photos_of_rivals(gptr pilot) {
    gmemcpy(g_photo_file, pilot + PILOT_PHOTO_FILE, 14);
    photo_draw(0, 0, -1, 0);
}

/* Type a name of up to 16 letters into the buffer `name`. False after Escape. `rename`: there is a name already, highlighted. */
static bool type_name(gptr name, bool rename) {
    enum { LETTERS = 16, CLICK_OUTSIDE = 0xC8 /* of the mouse, see text_input */ };
    U8(U32(g_font)) = 0xD1;
    U8(U32(g_font) + 1) = 0xE0;
    for (;;) {
        ICOUNT(40);
        sprite_draw(LAB_SPRITE(PANELS, PANEL_TYPING), 0, 0);
        text_draw_wrapped(U32(g_font), 0xA1, 0x2C, lang_string(0xC1), 0x46, 0xFF, 16, 2, 6, 0);
        frame_save(U32(g_buttons));
        uint32_t key = text_input_as(rename, U32(g_font), name, 0x71, 0x3E, LETTERS, 0xA7, 0xFF, 0x45340 /* lab_draw_typing */);
        if (key == KEY_ESCAPE) return false;
        if (key != KEY_ENTER && key != CLICK_OUTSIDE) continue;
        ICOUNT(30);
        lab_show_pilot(U32(g_pilot2));
        screen_copy_rect(g_screen, 0, 0, 0x140, 0x81);
        str_trim_right(name);
        str_upper(name);
        if (U8(name)) return true;
    }
}

/* If there is a file for a pilot of this name, ask whether to write over it. `old` is a record to load it into. */
static bool may_write_over(gptr name, gptr old) {
    ICOUNT(50);
    gstrcpy(g_text_buffer, g_data_path);
    gstrcpy(g_text_buffer + (uint32_t)strlen(gstr(g_text_buffer)), pilot_filename(U32(g_pilot2), name));
    if (!file_exists(g_text_buffer)) return true;
    ICOUNT(30);
    lab_show_pilot(U32(g_pilot2));
    lab_frame(0);
    mechlab_present();
    uint8_t missing = U8(g_pilot_missing);
    pilot_load_named(old, name);
    robot_free(old);
    U8(g_pilot_missing) = missing;
    if (!ask(0xDE, old + PILOT_NAME, 0, 0)) {
        mechlab_panel_fade_in();
        return false;
    }
    photos_of_players(0x80CDC /* "players.pic" */);
    U8(g_lab_panel_dark) = 1;
    return true;
}

/* Choose the photo of the pilot called `name`. */
static bool choose_face(gptr name) {
    ICOUNT(70);
    call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0xE1), FIXED ? name : U32(g_pilot2) + PILOT_NAME);
    gmemset(U32(g_pilot2) + PILOT_COLORS, 0x10, 3);      /* the colours that come with the photo */
    gmemcpy(U32(g_pilot2) + PILOT_NAME, name, NAME_SIZE);
    int16_t photo = lab_scroll(0x45760 /* choose_photo */);
    if (photo == -1) {
        mechlab_draw_panel();
        mechlab_panel_fade_in();
        return false;
    }
    gptr number = U32(g_pilot2) + PILOT_PHOTO_NUMBER;
    U16(number) = (uint16_t)((U16(number) & 0xFC00) | (photo & 0x3FF));
    return true;
}

/* Choose the difficulty of the tournaments. Returns 0 to 3, or -1. */
static int32_t choose_difficulty(gptr pilot) {
    struct before before;
    struct menu m = {0};
    ICOUNT(60);
    menu_save(&before);
    gstrcpy(g_message_buffer, lang_string(0x1E8));
    U16(g_lab_details) = 0;
    menu_open(SCREEN_DIFFICULTY, g_lab_places_difficulty, 0);
    for (;;) {
        ICOUNT(40);
        int32_t key = menu_read(&m, 0xFE);
        if (m.key == KEY_ESCAPE) {
            U16(g_lab_entry) = 0;
            break;
        }
        menu_move(&m, difficulty_moves, key);
        if (menu_chosen(&m)) {
            if (U8(g_mechlab_enabled + (uint32_t)ENTRY)) {
                mechlab_press_button(ENTRIES_DIFFICULTY, (uint32_t)(ENTRY - 1));
                break;
            }
            lab_show_pilot(pilot);
            U8(g_mechlab_redraw_info) = 1;
        }
        menu_frame(g_lab_last_difficulty);
    }
    mechlab_panel_fade_out();
    int32_t chosen = ENTRY - 1;
    menu_restore(&before);
    mechlab_draw_panel();
    if (chosen == -1) mechlab_panel_fade_in();
    return chosen;
}

/* Make a new pilot in the second record: name, photo, difficulty and tournament. Then it takes the first pilot's place. */
static bool make_pilot(gptr old) {
    enum { MONEY = 2000 };
    gptr pilot = U32(g_pilot1), name = stack_alloc(NAME_SIZE);
    int32_t difficulty = -1;
    ICOUNT(60);
    robot_free(U32(g_pilot2));
    gmemset(U32(g_pilot2), 0, 0x1AC);
    gmemset(name, 0, NAME_SIZE);
    I32(U32(g_pilot2) + PILOT_MONEY) = MONEY;
    U32(U32(g_pilot2) + PILOT_WEAR) = 0x3F800000;        /* 1.0 */
    lab_show_pilot(U32(g_pilot2));
    if (type_name(name, false) && may_write_over(name, old) && choose_face(name)) difficulty = choose_difficulty(pilot);
    stack_free(NAME_SIZE);
    if (difficulty == -1) return false;
    U8(g_lab_new_pilot) = 1;
    U8(g_lab_panel_dark) = 1;
    if (lab_new_tournament(pilot, 1) == -1) return false;
    ICOUNT(60);
    gptr money = U32(g_pilot2) + PILOT_MONEY;
    I32(money) -= I32(g_tournament_fee);
    if (I32(money) < 0) I32(money) = 0;
    if (!U8(g_pilot_missing)) pilot_save(U32(g_pilot1));
    robot_free(U32(g_pilot1));
    robot_free(U32(g_pilot2));
    pilot = U32(g_pilot1);
    gmemcpy(pilot, U32(g_pilot2), 0x1AC);
    U16(pilot + PILOT_DIFFICULTY) = (uint16_t)((U16(pilot + PILOT_DIFFICULTY) & 0xC7FF) | (difficulty & 7) << 11);
    pilot_load_photo(pilot + PILOT_PHOTO);
    tournament_enter(U32(g_pilot1));
    if (FIXED) paint_start(pilot);
    mechlab_draw_panel();
    return true;
}

static void new_pilot(void) {
    enum { SIZE = 0x1AC };
    ICOUNT(50);
    gptr old = stack_alloc(SIZE);
    mechlab_press_button(ENTRIES_MAIN, NEW - 1);
    robot_reset(old);
    wait_key_release(U32(g_controls));
    photos_of_players(0x80CD0 /* "players.pic" */);
    make_pilot(old);
    U8(g_lab_new_pilot) = 0;
    lab_show_pilot(U32(g_pilot1));
    photos_of_rivals(U32(g_pilot1));
    robot_clear(old);
    U16(g_lab_last_main) = 0;
    mechlab_draw_panel();
    stack_free(SIZE);
}

/* ---- another name for a pilot, and the menu for that and for deleting one ----------------------------------------------- */

#define PATH_SIZE 0xA0                                  /* the game's folder and a file */

static void path_of(gptr path, gptr file) {
    gstrcpy(path, g_data_path);
    gstrcpy(path + (uint32_t)strlen(gstr(path)), file);
}

static int32_t file_open(gptr path, uint32_t how) { return (int16_t)call_guest_cdecl(w_sopen, 2, path, how); }
enum { READ = 0x200, READ_AND_WRITE = 0x202 };          /* binary */

static int32_t file_size(gptr path) {
    int32_t fd = file_open(path, READ);
    if (fd == -1) return -1;
    int32_t size = (int32_t)call_guest(w_filelength, (uint32_t)fd, 0, 0, 0);
    call_guest(w_close, (uint32_t)fd, 0, 0, 0);
    return size;
}

/* Change the name in a pilot's file. The rest stays as it is. */
static bool file_set_name(gptr path, gptr name) {
    enum { RECORD = 0x1AC };
    int32_t fd = file_open(path, READ_AND_WRITE);
    if (fd == -1) return false;
    gptr record = stack_alloc(RECORD);
    bool done = call_guest(w_read, (uint32_t)fd, record, RECORD, 0) == RECORD;
    if (done) {
        str_descramble(record, RECORD);
        gmemset(record + PILOT_NAME, 0, NAME_SIZE);
        gstrcpy(record + PILOT_NAME, name);
        str_scramble(record, RECORD);
        call_guest(w_lseek, (uint32_t)fd, 0, 0, 0);
        done = call_guest(w_write, (uint32_t)fd, record, RECORD, 0) == RECORD;
    }
    call_guest(w_close, (uint32_t)fd, 0, 0, 0);
    stack_free(RECORD);
    return done;
}

/* Call the pilot in `file` `name`, for which its file becomes `new_file`. The old one goes once the new one is complete. */
static bool file_rename(gptr file, gptr new_file, gptr name) {
    gptr from = stack_alloc(PATH_SIZE), to = stack_alloc(PATH_SIZE);
    path_of(from, file);
    path_of(to, new_file);
    bool same = !strcmp(gstr(file), gstr(new_file)), done;
    if (same) {
        done = file_set_name(from, name);
    } else {
        file_copy(from, to);
        done = file_size(to) == file_size(from) && file_set_name(to, name);
        call_guest(w_remove, done ? from : to, 0, 0, 0);
    }
    stack_free(PATH_SIZE);
    stack_free(PATH_SIZE);
    return done;
}

/* Is there a file `new_file` of another pilot? Then say whose it is. */
static bool file_is_taken(gptr file, gptr new_file) {
    gptr path = stack_alloc(PATH_SIZE), shown = U32(g_pilot2);
    path_of(path, new_file);
    bool taken = strcmp(gstr(file), gstr(new_file)) && file_exists(path);
    stack_free(PATH_SIZE);
    if (!taken) return false;
    U8(g_pilot_keep_photos) = 1;
    pilot_load(shown, new_file);
    char other[NAME_SIZE + 1];
    snprintf(other, sizeof other, "%s", gstr(shown + PILOT_NAME));
    snprintf(gstr(g_message_buffer), 200,
             "ANOTHER PILOT BY THE NAME OF %s HAS THE SAME FILENAME.  PLEASE ENTER ANOTHER NAME.\n\nPRESS ANY KEY TO CONTINUE", other);
    U8(shown + PILOT_NAME) = 0;
    text_box_show(g_message_buffer, 0x28, 0x34, 0x118, 0x6C);
    return true;
}

/* Let the player type another name for the second pilot, which has been loaded from `file`. */
static void rename_shown(gptr file) {
    enum { SETUP_CFG = 0x80B6F };
    gptr pilot = U32(g_pilot1), shown = U32(g_pilot2), name = stack_alloc(NAME_SIZE), new_file = stack_alloc(SAVED_NAME_SIZE);
    char old[NAME_SIZE + 1];
    snprintf(old, sizeof old, "%s", gstr(shown + PILOT_NAME));
    memcpy(mem + name, old, NAME_SIZE);
    U8(name + NAME_SIZE - 1) = 0;
    bool present = !strcmp(gstr(file), gstr(pilot_filename(pilot, pilot + PILOT_NAME)));
    U8(shown + PILOT_NAME) = 0;                          /* nothing is shown where the name is typed */
    for (;;) {
        lab_show_pilot(shown);
        if (!type_name(name, true) || !strcmp(gstr(name), old)) break;
        gmemcpy(new_file, pilot_filename(shown, name), SAVED_NAME_SIZE);
        if (file_is_taken(file, new_file)) continue;
        if (!file_rename(file, new_file, name)) {
            call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0x9D), new_file);
            text_box_show(g_message_buffer, 0x28, 0x3C, 0x118, 0x64);
        } else if (present) {
            gstrcpy(pilot + PILOT_NAME, name);
            gstrcpy(g_last_pilot, name);
            settings_save(SETUP_CFG);                    /* or this pilot wouldn't be found if the game didn't end properly */
        }
        break;
    }
    stack_free(SAVED_NAME_SIZE);
    stack_free(NAME_SIZE);
}

/* Choose a pilot, the present one first, and give it another name. */
static void rename_pilot(void) {
    gptr pilot = U32(g_pilot1), file = stack_alloc(SAVED_NAME_SIZE);
    wait_key_release(U32(g_controls));
    if (U8(pilot + PILOT_NAME)) pilot_save(pilot);
    own_file.wanted = true;
    own_file.number = 0;
    list_saved_pilots();
    if (!U16(g_saved_pilots)) {
        message_box(0x9E, 0x3C, 0x64);
    } else {
        saved_pilots_open(0x1385, 0x80CB8 /* "mechlab.cpp" */);
        U16(g_lab_scroll_start) = own_file.number;
        snprintf(gstr(g_message_buffer), 200, "SELECT PILOT TO RENAME");
        int16_t chosen = lab_scroll(0x4733C /* choose_saved_pilot */);
        mechlab_draw_panel();
        mechlab_panel_fade_in();
        if (chosen != -1) {
            gmemcpy(file, saved_pilot_name(chosen), SAVED_NAME_SIZE);
            rename_shown(file);
            wait_key_release(U32(g_controls));
        }
    }
    own_file.wanted = false;
    saved_pilots_close();
    lab_show_pilot(pilot);
    stack_free(SAVED_NAME_SIZE);
}

/* The animation of a pressed button belongs to the main menu's place for it: move it along. */
static void manage_press(int16_t entry) {
    gptr button = BUTTON(U32(g_buttons), ENTRIES_MAIN);
    U16(button + BTN_X) = (uint16_t)manage_entries[entry].dx;
    U16(button + BTN_Y) = (uint16_t)manage_entries[entry].dy;
    mechlab_press_button(ENTRIES_MAIN, manage_entries[entry].like - 1u);
}

/* The menu behind MANAGE. */
static void manage_pilots(void) {
    struct menu m = {0};
    gptr places = stack_alloc(PLACES_SIZE), button = BUTTON(U32(g_buttons), ENTRIES_MAIN);
    uint16_t x = U16(button + BTN_X), y = U16(button + BTN_Y);
    mechlab_press_button(ENTRIES_MAIN, DELETE - 1);
    U16(g_lab_details) = 0;
    mechlab_panel_fade_out();
    gmemset(places, 0, PLACES_SIZE);
    for (uint32_t i = 1; i <= MANAGE_ENTRIES; i++) {
        gptr like = g_lab_places_main + manage_entries[i].like * 4u;
        U16(places + i * 4) = (uint16_t)(I16(like) + manage_entries[i].dx);
        U16(places + i * 4 + 2) = (uint16_t)(I16(like + 2) + manage_entries[i].dy);
    }
    menu_open(SCREEN_MANAGE, places, 0);
    stack_free(PLACES_SIZE);
    U8(g_mechlab_redraw_info) = 1;
    U16(g_lab_last_main) = 0;
    for (bool done = false; !done;) {
        mechlab_update_enabled();
        int32_t key = menu_read(&m, 0xFE);
        if (menu_escape(&m) || buttons_pressed() & 2) done = true;
        menu_move(&m, manage_moves, key);
        if (menu_chosen(&m)) {
            int16_t entry = ENTRY;
            manage_press(entry);
            if (entry == MANAGE_RENAME) rename_pilot();
            if (entry == MANAGE_DELETE) delete_pilot();
            if (entry == MANAGE_DONE) done = true;
            U8(g_mechlab_redraw_info) = 1;
        }
        menu_frame(g_lab_last_main);
    }
    mechlab_panel_fade_out();
    U16(button + BTN_X) = x;
    U16(button + BTN_Y) = y;
}

/* ---- the lab ------------------------------------------------------------------------------------------------------------ */

/* Load the pilot used last and set up the lab. */
static void lab_open(void) {
    loading_begin();
    ICOUNT(60);
    gmemset(U32(g_pilot1), 0, 0x1AC);
    pilot_load_named(U32(g_pilot1), g_last_pilot);
    palette_fade_out(g_screen);
    U32(g_robots_with_file) = U32(g_robots_sold) = 0;
    for (uint32_t i = 0; i < 32; i++) {
        gptr file = U32(g_robot_files + i * 4);
        ICOUNT(18);
        if (!file) break;
        if (file_exists(file)) U32(g_robots_with_file) |= 1u << i;
        if (i < 11) U32(g_robots_sold) |= 1u << i;
    }
    U8(g_match_kind) = 1;
    net_send_event(3, 1);
    U16(g_lab_entry) = ARENA;
    mechlab_start();
    gptr text = lang_string(0x1DC);                      /* QUIT, down the side; it ends at the bottom */
    U16(g_lab_quit_y) = (uint16_t)(0xAD - text_wrapped_height(U32(g_font), 0x1D, I16(g_lab_quit_y), text, 0x46, 0xFF, 12, 8, 3, 0));
    loading_end();
}

/* Show the main menu. `again`: the lab is on the screen; `shown`: with its colours, else the panel fades in. */
static void main_open(bool again, bool shown) {
    ICOUNT(45);
    if (!U8(g_mechlab_enabled + (uint32_t)ENTRY)) U16(g_lab_entry) = SIMULATOR;
    if (U8(g_pilot_missing)) U16(g_lab_entry) = NEW;
    U16(g_mechlab_screen) = SCREEN_MAIN;
    mechlab_draw_panel();
    robot_palette_build(U32(g_pilot1), 0);
    U8(g_lab_colors_new) = 0;
    lab_frame(g_lab_places_main);
    if (!again) {
        lab_frame(0);
        screen_present_all();
        palette_fade_in(g_screen);
    } else {
        U8(g_mechlab_redraw_info) = 1;
        if (!shown) mechlab_panel_fade_in();
    }
    pilot_apply_colors(U32(g_pilot1), 0);
}

/* Move on past entries that can't be chosen, unless there is none in ten steps. */
static void main_move(const struct menu *m, int32_t key) {
    enum { STEPS = 10 };
    uint16_t before = U16(g_lab_entry);
    int32_t n = 0;
    do {
        ICOUNT(12);
        menu_move(m, main_moves, key);
        n++;
    } while (!U8(g_mechlab_enabled + (uint32_t)ENTRY) && n < STEPS);
    if (n >= STEPS) U16(g_lab_entry) = before;
}

enum choice { STAY, REOPEN, REOPEN_SHOWN, LEAVE };

/* Do what has been chosen in the main menu. */
static enum choice main_choose(void) {
    uint16_t entry = U16(g_lab_entry);
    ICOUNT(20);
    switch (entry) {
    case TRAINING:
        lab_training();
        U16(g_lab_entry) = entry;
        U16(g_lab_last_main) = 0;
        return REOPEN;
    case BUY:
    case SELL:
        mechlab_press_button(ENTRIES_MAIN, entry - 1u);
        U8(g_lab_buying) = entry == BUY;
        lab_upgrades(U32(g_pilot1));
        U16(g_lab_entry) = entry;
        U16(g_lab_last_main) = 0;
        pilot_save(U32(g_pilot1));
        return REOPEN;
    case NEW_TOURNAMENT:
        mechlab_press_button(ENTRIES_MAIN, entry - 1u);
        lab_new_tournament(U32(g_pilot1), 0);
        pilot_save(U32(g_pilot1));
        mechlab_draw_panel();
        U16(g_lab_last_main) = 0;
        return STAY;
    case DELETE:
        if (!FIXED) {
            delete_pilot();
            return STAY;
        }
        manage_pilots();
        U16(g_lab_entry) = entry;
        U16(g_lab_last_main) = 0;
        return REOPEN;
    case LOAD: load_pilot(); return STAY;
    case NEW: new_pilot(); return STAY;
    case SIMULATOR: lab_simulator(); return REOPEN_SHOWN;
    case ARENA: lab_tournament_fight(); return STAY;
    case QUIT: mechlab_press_button(ENTRIES_MAIN, entry - 1u); return LEAVE;
    }
    return STAY;
}

/* The mech lab, until the player leaves it. E shows the end of a won tournament again. */
void lab_run(void) {
    enum { HELP_PAGE = 4 };
    struct menu m = {0};
    enum choice choice = STAY;
    bool done = false;
    ICOUNT(40);
    U32(g_lab_photo) = 0;
    lab_open();
    main_open(false, false);
    while (!done) {
        ICOUNT(60);
        U32(g_fight_over) = 10;
        mechlab_update_enabled();
        if (!U8(g_mechlab_enabled + (uint32_t)ENTRY)) U16(g_lab_entry) = LOAD;
        int32_t key = menu_read(&m, 0xFF);
        if ((m.key == 'e' || m.key == 'E') && U8(U32(g_pilot1) + PILOT_RANK) == 1) {
            pilot_save(U32(g_pilot1));
            endings_unlock_tournament(U32(g_pilot1));
            tournament_ending_show();
            lab_open();
            main_open(false, false);
            continue;
        }
        if (menu_escape(&m)) done = true;
        if (m.key == KEY_F1) {
            help_show(0x1E610 /* mechlab_draw */, HELP_PAGE);
            lab_frame(0);
            screen_present_all();
        }
        main_move(&m, key);
        if (menu_chosen(&m)) {
            choice = main_choose();
            if (choice == LEAVE) break;
            if (choice != STAY) {
                main_open(true, choice == REOPEN_SHOWN);
                continue;
            }
        }
        ICOUNT(12);
        if (U16(g_lab_last_main) != U16(g_lab_entry)) {
            U16(g_lab_last_main) = U16(g_lab_entry);
            U8(g_mechlab_redraw_info) = 1;
        }
        lab_frame(0);
        mechlab_present();
    }
    photo_draw(0, 0, -1, 0);
    pilot_save(U32(g_pilot1));
    robot_free(U32(g_pilot1));
    robot_free(U32(g_pilot2));
    U8(g_match_kind) = 0;
    net_send_event(3, 0);
}
