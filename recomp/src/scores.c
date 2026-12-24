/* scores.cpp - the high score lists, rewritten from the recompiled code.
 *
 * g_scores holds the lists of 20 entries of 0x18 bytes (score first), 0x1E0 bytes per list;
 * the current list is the high word of g_scores_page. */
#include "guest.h"
#include "presence.h"
#include "shared.h"

#define SCORE_ENTRY(page, i) (g_scores + (uint32_t)(page) * 0x1E0 + (uint32_t)(i) * 0x18)

enum { LETTERS = 15 };                                  /* of a name */
#define LAST_NAME 0x8E5A0u                              /* the name typed last, in SETUP.CFG, where the original has nothing */

/* Type the name of an entry. Not in the original: the name typed last is already there, highlighted as in a text field on a web
   page. The entry stays blank until the end, as the list is drawn behind the line, and after Escape, so that it is dropped. A
   blank name isn't remembered. */
static void name_type(gptr font, int32_t entry) {
    gptr name = SCORE_ENTRY(I16(g_scores_page + 2), entry) + 4, typed = FIXED ? LAST_NAME : name;
    char before[LETTERS + 1] = "";
    if (FIXED) {
        U8(typed + LETTERS) = 0;
        memcpy(before, mem + typed, sizeof before);
    }
    uint32_t key = text_input_as(FIXED, font, typed, 0x14, 0x1E + 8 * entry, LETTERS, 0xED, 0xFF,
                                 0x1E5D0 /* scores_frame_draw, to draw what is behind */);
    if (!FIXED) return;
    if (key != KEY_ESCAPE) gstrcpy(name, typed);
    if (str_is_blank(typed)) memcpy(mem + typed, before, sizeof before);
}

/* Sort the current list by score, highest first, following entry `pos` through the swaps
   (as far as the original manages: moving it down is undone by the next check). */
int32_t scores_sort(int32_t pos) {
    ICOUNT(17);
    int changed;
    do {
        changed = 0;
        ICOUNT(5 + 19 * 13);
        for (int16_t i = 0; i < 19; i++) {
            int32_t page = I16(g_scores_page + 2);
            gptr a = SCORE_ENTRY(page, i), b = SCORE_ENTRY(page, i + 1);
            if (I32(a) >= I32(b)) continue;
            if ((uint16_t)i == (uint16_t)pos) pos++;
            if (i + 1 == (int16_t)pos) pos--;
            uint8_t tmp[0x18];
            ICOUNT(49);
            memcpy(tmp, mem + a, 0x18);
            memcpy(mem + a, mem + b, 0x18);
            memcpy(mem + b, tmp, 0x18);
            changed = 1;
        }
    } while (changed);
    return pos;
}

/* Clear the high score entries (4 lists of 20, 0x18 bytes each, name at +4) whose name is blank. */
void scores_clear_blank(void) {
    ICOUNT(1000);
    for (uint32_t e = g_scores; e < g_scores + 4 * 0x1E0; e += 0x18)
        if (str_is_blank(e + 4)) memset(mem + e, 0, 0x18);
}

/* Enter a pilot's winnings (+0x28) in the high score list of the current difficulty, if they are
   high enough, and show the list with the new entry, whose name is typed there. An entry holds the
   score, the name (+4), and in +0x14 the robot (bits 0..5) and the pilot's picture (bits 6..11). */
void scores_enter(gptr pilot) {
    enum { LAST = 19 };
    ICOUNT(57);
    int32_t page = (U16(g_options2) >> 1) & 3, score = I32(pilot + 0x28);
    U16(g_scores_page + 2) = (uint16_t)page;
    if (score <= I32(SCORE_ENTRY(page, LAST))) return;
    int32_t pos = LAST;
    while (pos > 0 && score > I32(SCORE_ENTRY(page, pos - 1))) pos--, ICOUNT(16);
    for (int32_t i = LAST; i > pos; i--) ICOUNT(15), gmemcpy(SCORE_ENTRY(page, i), SCORE_ENTRY(page, i - 1), 0x18);
    ICOUNT(30);
    gptr entry = SCORE_ENTRY(page, pos);
    memset(mem + entry, 0, 0x18);
    U32(entry) = (uint32_t)score;
    U16(entry + 0x14) = (uint16_t)((U8(pilot + 0x1B) & 0x3F) | (U8(pilot + 0x98) & 0x3F) << 6);
    scores_show(pos);
}

/* Draw the current list over the screen, with its title in g_message_buffer: "SCOREBOARD - ONE
   ROUND" or "- BEST OF 3" and so on. */
void scores_draw(void) {
    enum { FIRST_ROBOT = 0x20, FIRST_PILOT = 0x15, TOP = 0x1E, COLOR = 0xEF };
    ICOUNT(120);
    gptr title = g_message_buffer, font = U32(g_font);
    int32_t page = I16(g_scores_page + 2);
    gstrcpy(title, lang_string(0xC3));
    gptr end = title + (uint32_t)strlen(gstr(title));
    gstrcpy(end, 0x80F60 /* " " */);
    end++;
    if (page) call_guest_cdecl(w_sprintf, 4, end, lang_string(0x126), page + 1, page * 2 + 1);
    else gstrcpy(end, lang_string(0xEB));
    uint32_t length = (uint32_t)strlen(gstr(title)) - 1;    /* without the 'a' that ends menu entries */
    U8(title + length) = 0;
    font_draw_text8(font, title, 0xA0 - 4 * (int32_t)length, 2, 0xFF, 0xFF);

    for (int32_t i = 0; i < 20; i++) {
        gptr entry = SCORE_ENTRY(page, i);
        ICOUNT(10);
        if (!U32(entry)) continue;
        ICOUNT(72);
        int32_t y = TOP + 8 * i;
        uint32_t who = U16(entry + 0x14);
        font_draw_text(font, entry + 4, 0x14, y, COLOR, 0xFF);
        font_draw_text(font, lang_string((int32_t)(who & 0x3F) + FIRST_ROBOT), 0x80, y, COLOR, 0xFF);
        font_draw_text(font, lang_string((int32_t)(who >> 6 & 0x3F) + FIRST_PILOT), 0xB6, y, COLOR, 0xFF);
        number_format(title, I32(entry));
        font_draw_text(font, title, 0x12E - 6 * (int32_t)strlen(gstr(title)), y, COLOR, 0xFF);
    }
}

/* Draw the next frame of the high score screen. */
void scores_frame_draw(void) {
    ICOUNT(36);
    U8(g_screen_busy) |= 1;
    uint32_t step = (uint16_t)ticks_since_last_frame(g_screen, 10);
    scene_draw(step, step);
    font_draw_text(U32(g_font), lang_string(0xC5), 0x14, 0x14, 0xFD, 0xFF);
    scores_draw();
    U8(g_screen_busy) &= 0xFE;
}

/* Show the high scores until Enter, Space or Escape; the arrow keys turn the pages and Alt+R clears
   all lists. With `entry` 0..19 a name is typed into that entry of the current page first. */
void scores_show(int32_t entry_arg) {
    presence_scene(SCENE_SCORES);
    enum { PAGES = 4, SC_R = 19, SC_ALT = 56 };
    int16_t entry = (int16_t)entry_arg;
    gptr font = U32(g_font), typing = g_scores_page;        /* byte: a name is being typed */
    ICOUNT(140);
    U8(font) = 0xE0;
    U8(font + 1) = 0xEC;
    U16(g_scores_page + 2) = (U16(g_options2) >> 1) & 3;
    palette_fade_out(g_screen);
    U8(typing) = 0;
    backdrop_replace(0x95, 0x80F62 /* "scores.cpp" */);
    if (entry == -1) scores_clear_blank();
    else U8(typing) = 1;
    gmemcpy(g_palette_faded, g_robot_palette, PALETTE_SIZE);
    backdrop_load(0x80F6D /* "main.bk" */);
    draw_list_clear();
    scores_frame_draw();
    scores_frame_draw();
    palette_compute_brightness(g_screen, 30, 0, 0xE0);
    gmemcpy(g_robot_palette, g_palette_faded, PALETTE_SIZE);
    screen_present_all();
    palette_fade_in(g_screen);
    ticks_since_last_frame(g_screen, 0);

    int32_t wait = 5;                                       /* frames before a key can end it */
    bool redraw = true, done = false;
    while (!done) {
        ICOUNT(45);
        int32_t key = (int16_t)menu_input_read(U32(g_controls), 0xFF);
        if (!U8(typing)) {
            int32_t page = I16(g_scores_page + 2);
            if (key == KEY_DOWN || key == KEY_PAGE_DOWN || key == KEY_RIGHT) {
                U16(g_scores_page + 2) = (uint16_t)(page + 1 > PAGES - 1 ? PAGES - 1 : page + 1);
                redraw = true;
            }
            if (key == KEY_UP || key == KEY_PAGE_UP || key == KEY_LEFT) {
                U16(g_scores_page + 2) = (uint16_t)(page < 1 ? 0 : page - 1);
                redraw = true;
            }
        }
        if (U8(g_key_down + SC_R) && U8(g_key_down + SC_ALT)) {
            ICOUNT(8);
            memset(mem + g_scores, 0, 4 * 0x1E0);
            scores_frame_draw();
            redraw = true;
            key = 0;
        }
        if (U8(typing)) {
            ICOUNT(26);
            name_type(font, entry);
            scores_clear_blank();
            scores_sort(20);
            scores_frame_draw();
            redraw = true;
            U8(typing) = 0;
        } else if (!wait) {
            scores_frame_draw();
            if (key == KEY_ENTER || key == ' ' || key == KEY_ESCAPE) done = true;
        }
        frame_present();
        anim_table_new_frame(U32(g_anim_table));
        if (redraw) screen_present_all();
        redraw = false;
        if (wait) wait--;
    }
}
