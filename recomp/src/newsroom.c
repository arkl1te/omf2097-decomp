/* newsroom.cpp - the news after a fight, rewritten from the recompiled code: the picture of the last hit shrinks from
 * where it happened into the frame behind the speaker, who then says two things about the fight, and a third if there is a
 * new champion. The same screen announces hidden opponents. */
#include "dents.h"
#include "float.h"
#include "newsphoto.h"
#include "presence.h"
#include "vs.h"

enum { WIDTH = 320, HEIGHT = 200 };

/* ---- what is said ------------------------------------------------------------------------------------------------- */

/* A copy of `name` in g_text_buffer with each word capitalised and the rest lower case. */
gptr name_title_case(gptr name) {
    gstrcpy(g_text_buffer, name);
    int16_t len = (int16_t)strlen(gstr(name));
    ICOUNT(31 + 19 * len);
    for (int16_t i = 0; i < len; i++) {
        int8_t c = I8(g_text_buffer + i);
        if (i == 0 || U8(g_text_buffer + i - 1) == ' ') {
            if (c >= 'a' && c <= 'z') U8(g_text_buffer + i) = (uint8_t)(c - 0x20);
        } else if (c >= 'A' && c <= 'Z')
            U8(g_text_buffer + i) = (uint8_t)(c + 0x20);
    }
    return g_text_buffer;
}

/* "his", "him" or "he" (`word` 0 to 2) for a pilot. */
static gptr pronoun(gptr pilot, int32_t word) {
    ICOUNT(9);
    return lang_string(0x52 + 2 * word + (U16(pilot + PILOT_RANKING) >> 9 & 3));
}

/* An arena's name to go behind `text`: "The Desert" without its article if there is one already. */
static gptr without_article(gptr text, gptr name) {
    const char *space = strchr(gstr(name), ' '), *before = gstr(text);
    size_t length = space ? (size_t)(space - gstr(name)) + 1 : 0, written = strlen(before);
    if (!length || written < length || strncasecmp(before + written - length, gstr(name), length)) return name;
    return written == length || before[written - length - 1] == ' ' ? name + (uint32_t)length : name;
}

/* Put message `id` into g_message_buffer, for the winner or player `first` against `second`, with the names and pronouns
   for the numbers in it: ~1 and ~2 the pilots, ~3 and ~4 their robots, ~5 the arena, ~6 to ~8 "his", "him" and "he" for
   the first player's pilot, ~9 to ~11 for the second's. */
void news_text(int32_t id, gptr first, gptr second) {
    enum { ROBOTS = 0x20, ARENAS = 0x39 };
    ICOUNT(44);
    gptr text = lang_string(id), out = g_message_buffer;
    gptr robot1 = lang_string(ROBOTS + I8(first + PILOT_MODEL)), robot2 = lang_string(ROBOTS + I8(second + PILOT_MODEL));
    memset(mem + out, 0, 1200);
    U16(U32(g_font) + 0x16) = 0x80;
    gptr at = stack_alloc(4);                               /* int16 */
    U16(at) = 0;
    while ((uint32_t)(int32_t)I16(at) < (uint32_t)strlen(gstr(text))) {
        gptr c = text + (uint32_t)(int32_t)I16(at), insert = 0;
        ICOUNT(17);
        if (U8(c) == '~') {
            ICOUNT(16);
            switch ((uint16_t)tag_number(c + 1, at)) {
            case 1: insert = name_title_case(first + PILOT_NAME); break;
            case 2: insert = name_title_case(second + PILOT_NAME); break;
            case 3: insert = name_title_case(robot1); break;
            case 4: insert = name_title_case(robot2); break;
            case 5: insert = without_article(out, lang_string(ARENAS + (FIXED ? U8(g_arena) : 0))); break;
            case 6: insert = pronoun(U32(g_pilot1), 0); break;
            case 7: insert = pronoun(U32(g_pilot1), 1); break;
            case 8: insert = pronoun(U32(g_pilot1), 2); break;
            case 9: insert = pronoun(U32(g_pilot2), 0); break;
            case 10: insert = pronoun(U32(g_pilot2), 1); break;
            case 11: insert = pronoun(U32(g_pilot2), 2); break;
            }
            if (insert) {
                ICOUNT(5 * (int32_t)strlen(gstr(insert)));
                gstrcat(out, insert);
            }
        } else {
            int16_t length = (int16_t)strlen(gstr(out));
            ICOUNT(15);
            U8(out + length) = U8(c);
            U8(out + 1 + length) = 0;
        }
        U16(at)++;
    }
    stack_free(4);
    str_capitalize_sentences(out);
}

/* The two reports about a fight: `second` 0 or 1. There are g_news_variants pairs for each result. */
static void report(gptr winner, gptr loser, int32_t second) {
    ICOUNT(18);
    news_text(0x58 + U8(g_news_result) * 2 * U8(g_news_variants) + U8(g_news_variant) * 2 + second, winner, loser);
}

/* How the first pilot did, for the reports: 0 to 3 won, 4 to 7 lost, higher the closer it was. */
static uint32_t how_close(gptr winner) {
    int32_t health = I16(winner + PILOT_HEALTH) * 100 / I16(winner + PILOT_HEALTH_MAX);
    ICOUNT(24);
    return health < 20 ? 3 : health < 50 ? 2 : health < 75 ? 1 : 0;
}

/* ---- the screen --------------------------------------------------------------------------------------------------- */

/* Draw the next frame of the speaker, with the text of g_message_buffer in a box at the bottom. */
void news_frame_draw(void) {
    ICOUNT(68);
    U8(g_screen_busy) |= 1;
    uint32_t step = ticks_since_last_frame(g_screen, 10);
    U16(g_news_time) += (uint16_t)step;
    scene_draw(U16(g_news_time), step);
    U8(g_screen_busy) &= 0xFE;
    gptr font = U32(g_font);
    int32_t height = (int16_t)text_wrapped_height(font, 0xA0, 0xAA, g_message_buffer, 0xCF, 0xFF, 0x20, 9, 9, 0);
    draw_bevel_box(0x14, 0x83, 0x12C, 0xBA);
    text_draw_wrapped8(font, 0xA0, (int16_t)(0xA0 - height / 2), g_message_buffer, 0xCF, 0xFF, 0x20, 9, 0);
}

/* Ask whether to continue after a lost fight. */
int32_t news_continue_box(void) {
    ICOUNT(18);
    return yes_no_box(0x50, 0x4B, 0xF0, 0x7D, lang_string(0xD6), 1, 1, NEWS_CALLBACK);
}

/* The speaker announces the hidden opponent, who is the second pilot. */
static void announce_challenger(gptr player, gptr challenger) {
    ICOUNT(34);
    palette_fade_out(g_screen);
    backdrop_replace(0xC8, 0x80EC0 /* "newsroom.cpp" */);
    backdrop_load(0x80ECD /* "newsroom.bk" */);
    gptr screen = U32(g_buttons);
    backdrop_draw_sprite(screen, 0, 0, BUTTON(screen, 4) + BTN_SPRITES);
    news_text(0x4E, player, challenger);
    news_frame_draw();
    screen_present_all();
    U16(g_news_present) = 1;
    palette_fade_in(g_screen);
}

/* ---- the picture of the last hit --------------------------------------------------------------------------------------- */

#define GREYS 0xD0              /* 16 greys (0xD0..), and 128 from 0x60 on */
#define FINE_GREYS 0x60

/* Turn the last frame of the fight grey, all but the colours of robots in the picture, which begins at `left`, `top`. With
   `fine` the inside gets all its greys, else as few as the rest. */
static void turn_grey(int16_t left, int16_t top, bool fine) {
    enum { ROBOT_COLORS = 96 };
    ICOUNT(WIDTH * (6 + HEIGHT * 25));
    for (int32_t x = 0; x < WIDTH; x++)
        for (int32_t y = 0; y < HEIGHT; y++) {
            gptr p = U32(g_frame_buffer) + (uint32_t)(y * WIDTH + x);
            bool inside = x >= left && x < left + PHOTO_WIDTH && y >= top && y < top + PHOTO_HEIGHT;
            uint32_t grey = U8(g_shade_table + U8(p));
            if (!inside) U8(p) = (uint8_t)((grey >> 2) + GREYS);
            else if (U8(p) >= ROBOT_COLORS) U8(p) = (uint8_t)(fine ? (grey >> 1) + FINE_GREYS : (grey >> 2) + GREYS);
        }
}

/* The picture in the frame buffer's corner, from the buffer that is shown. */
static void cut_out(int16_t left, int16_t top) {
    ICOUNT(23 * PHOTO_WIDTH * PHOTO_HEIGHT);
    for (int32_t y = 0; y < PHOTO_HEIGHT; y++)
        gmemcpy(U32(g_frame_buffer) + (uint32_t)(y * WIDTH), U32(g_back_buffer) + (uint32_t)((y + top) * WIDTH + left), PHOTO_WIDTH);
}

/* Put a picture with rows of `pitch` bytes behind the speaker, in the buffer `to`. */
static void photo_place(gptr to, gptr from, uint32_t pitch) {
    for (uint32_t y = 0; y < PHOTO_HEIGHT; y++) gmemcpy(to + (y + PHOTO_Y) * WIDTH + PHOTO_X, from + y * pitch, PHOTO_WIDTH);
}

/* Fade the upper half of the palette out or in. */
static void fade_background(bool in) {
    ICOUNT(280);
    for (int32_t level = in ? 0 : 63; in ? level < 64 : level > 0; level += in ? 3 : -3) {
        wait_retrace();
        palette_set_brightness(g_screen, (uint32_t)level, 0x80, 0x80);
    }
}

/* n * step as a whole number, as the original rounds it. */
static int32_t moved(int32_t n, float step) { return (int16_t)flt_to_int(flt_mul(flt_from_int(n), step)); }

static int32_t flt_cmp(float a, float b) { return (int32_t)call_guest(w_float_cmp, flt_bits(a), flt_bits(b), 0, 0); }

/* Move the picture in 19 steps from `left`, `top` to its place, and black out the strips it leaves behind. */
static void slide_into_place(int16_t left, int16_t top, float dx, float dy) {
    enum { STEPS = 20 };
    for (int16_t step = 1; step < STEPS; step++) {
        while (!(io_in8(0x3DA) & 8)) IRQ_POLL();
        ICOUNT(75);
        gptr row0 = U32(g_back_buffer) + (uint32_t)(int32_t)left;
        gptr from = U32(g_frame_buffer);
        gptr to = row0 + (uint32_t)moved(step, dx);
        to += (uint32_t)((moved(step, dy) + top) * WIDTH);
        gptr strip;
        int16_t strip_width;
        if (flt_cmp(dx, 0) <= 0) {                                  /* to the left: right of the picture */
            strip = row0 + (uint32_t)moved(step, dx) + PHOTO_WIDTH;
            strip_width = (int16_t)flt_to_int(flt_add(flt_mul(dx, -1.0f), 1.0f));
        } else {
            strip_width = (int16_t)flt_to_int(flt_add(dx, 1.0f));
            strip = row0 + (uint32_t)moved(step - 1, dx);
        }
        strip += (uint32_t)((moved(step - 1, dy) + top) * WIDTH);
        ICOUNT(29 * PHOTO_HEIGHT);
        for (uint32_t y = 0; y < PHOTO_HEIGHT; y++) {
            gmemcpy(to + y * WIDTH, from + y * WIDTH, PHOTO_WIDTH);
            gmemset(strip + y * WIDTH, 0, (uint32_t)(int32_t)strip_width);
        }
        /* below it, if it goes up; the original also blacks out as much where the picture will be */
        for (int16_t y = 0; ; y++) {
            float height = flt_add(flt_mul(dy, -1.0f), 1.0f);
            ICOUNT(14);
            if (flt_cmp(flt_from_int(y), height) >= 0) break;
            ICOUNT(50);
            gptr row = U32(g_back_buffer) + (uint32_t)((top + y + PHOTO_HEIGHT + moved(step, dy)) * WIDTH + left);
            gmemset(row + (uint32_t)moved(step - 1, dx), 0, PHOTO_WIDTH + 1);
            gmemset(row + (uint32_t)(moved(step, dx) + PHOTO_X), 0, PHOTO_WIDTH + 1);
        }
        news_photo_moved(left + moved(step, dx), top + moved(step, dy));
    }
}

/* Show the last hit in the fight of `first` and bring its picture to the newsroom. What was the palette of the robots
   until then is copied to `robots`, with the greys of the picture. */
static void show_last_hit(gptr first, uint8_t *robots) {
    ICOUNT(700);
    draw_list_clear();
    dents_put(mem + U32(g_frame_buffer));
    frame_save(U32(g_buttons));
    gmemcpy(g_palette_faded, g_robot_palette, PALETTE_SIZE);
    int16_t left = (int16_t)(U16(first + PILOT_LAST_X) - PHOTO_WIDTH / 2), top = (int16_t)(U16(first + PILOT_LAST_Y) - PHOTO_HEIGHT);
    if (pilot_beaten(first)) top += 60;
    if (top + PHOTO_HEIGHT >= HEIGHT) top = HEIGHT - PHOTO_HEIGHT - 1;
    if (left + PHOTO_WIDTH >= WIDTH) left = WIDTH - PHOTO_WIDTH - 1;
    if (left < 0) left = 0;
    screen_present_all();
    float dx = flt_mul(flt_from_int(PHOTO_X - left), 0.05f), dy = flt_mul(flt_from_int(PHOTO_Y - top), 0.05f);

    for (uint32_t i = 0; i < 32; i++) gmemset(g_robot_palette + (FINE_GREYS + i) * 3, i * 2, 3);
    frame_save(U32(g_buttons));
    turn_grey(left, top, false);
    news_photo_all_grey(left, top);
    gmemcpy(U32(g_back_buffer), U32(g_frame_buffer), FRAME_SIZE);
    palette_set_all(g_screen, g_robot_palette);
    memcpy(robots, mem + g_robot_palette, 0x80 * 3);
    frame_restore(U32(g_buttons));
    turn_grey(left, top, true);
    news_photo_all_grey(left, top);
    gmemcpy(U32(g_back_buffer), U32(g_frame_buffer), FRAME_SIZE);
    cut_out(left, top);
    fade_background(false);
    palette_set_brightness(g_screen, 0, 0x80, 0x80);

    backdrop_load(0x80EE6 /* "newsroom.bk" */);
    gmemcpy(g_screen + SCREEN_PALETTE_KEPT, g_robot_palette + 0x80 * 3, PALETTE_SIZE);
    gmemcpy(g_robot_palette, g_palette_faded, PALETTE_SIZE);
    slide_into_place(left, top, dx, dy);
    gmemcpy(g_palette_faded, g_robot_palette, PALETTE_SIZE);
    gmemcpy(g_robot_palette + 0x80 * 3, g_screen + SCREEN_PALETTE_KEPT, 0x80 * 3);

    ICOUNT(20 * WIDTH * HEIGHT);
    memset(mem + U32(g_back_buffer), 0, FRAME_SIZE);
    photo_place(U32(g_back_buffer), U32(g_frame_buffer), WIDTH);
    news_photo_moved(PHOTO_X, PHOTO_Y);
    frame_restore(U32(g_buttons));
    photo_place(U32(g_frame_buffer), U32(g_back_buffer) + PHOTO_Y * WIDTH + PHOTO_X, WIDTH);
    frame_save(U32(g_buttons));
    gmemcpy(U32(g_back_buffer), U32(g_frame_buffer), FRAME_SIZE);
    fade_background(true);
}

/* Read a key for the speaker to go on. In a demo it is Enter after some seconds. */
static int32_t next_key(uint32_t *start) {
    enum { SHOWN_FOR = 500 };
    ICOUNT(20);
    int32_t key = (int16_t)menu_input_read(U32(g_controls), 0xFF);
    if (U8(g_demo)) {
        if ((uint32_t)get_ticks() > *start + SHOWN_FOR) {
            key = KEY_ENTER;
            *start = (uint32_t)get_ticks();
        } else if ((uint32_t)get_ticks() < *start) {
            *start = 0;
        }
    } else if ((uint32_t)get_ticks() > *start + 2 * SHOWN_FOR) {
        *start = (uint32_t)get_ticks();
    }
    return key;
}

/* Show the news about a fight: `first`, the first player's pilot, against `second`. If `first` is a hidden opponent,
   the news are about this pilot's challenge to the player instead. */
void news_show(gptr first, gptr second) {
    bool challenge = U8(first + PILOT_SECRETS) & 2, champion = false;
    presence_scene(challenge ? SCENE_CHALLENGE : SCENE_NEWS);
    uint8_t robots[0x80 * 3];
    ICOUNT(60);
    U32(g_news_unused) = 0;
    if (challenge) {
        first = U32(g_pilot1);
        second = U32(g_pilot2);
        announce_challenger(first, second);
    } else {
        U8(g_news_variants) = (uint8_t)call_guest(w_atol, lang_string(0x51), 0, 0, 0);
        U8(g_news_variant) = (uint8_t)random_below(U8(g_news_variants));
        U16(g_news_present) = 1;
        bool lost = pilot_beaten(first);
        U8(g_news_result) = (uint8_t)(lost ? 4 + how_close(second) : how_close(first));
        if (!lost && U8(second + PILOT_RANK) == 1) champion = true;
        backdrop_replace(0xF9, 0x80ED9 /* "newsroom.cpp" */);
        show_last_hit(first, robots);
    }

    report(first, second, 0);
    if (challenge) news_text(0x4E, first, second);
    uint32_t start = (uint32_t)get_ticks();
    ticks_since_last_frame(g_screen, 0);
    bios_keys_drop();
    wait_key_release(U32(g_controls));
    for (int page = 0;;) {
        ICOUNT(24);
        news_frame_draw();
        if (U16(g_news_present)) screen_present_all(), U16(g_news_present)--;
        else frame_present();
        anim_table_new_frame(U32(g_anim_table));
        int32_t key = next_key(&start);
        if (key == KEY_ESCAPE) {
            if (U8(g_demo)) U8(g_demo) = 0, U8(g_fight_left) = 1;
            break;
        }
        if (!goes_on(key)) continue;
        page++;
        wait_key_release(U32(g_controls));
        if (page == 1) {
            report(first, second, 1);
            if (challenge) {
                news_text(0x4F, first, second);
            } else {                                        /* the picture taken in the fight, see fight_photo_take */
                ICOUNT(24 * PHOTO_HEIGHT);
                frame_restore(U32(g_buttons));
                photo_place(U32(g_frame_buffer), U32(g_scores_buffer), PHOTO_WIDTH);
                frame_save(U32(g_buttons));
                news_photo_show();
            }
            U16(g_news_present) = 1;
        } else if (page == 2 && champion) {
            ICOUNT(18);
            news_text(0x50, first, second);
            frame_restore(U32(g_buttons));
            sprite_draw(BUTTON(U32(g_buttons), 4) + BTN_SPRITES + 0x10, 0, 0);
            frame_save(U32(g_buttons));
            U16(g_news_present) = 1;
        } else {
            wait_key_release(U32(g_controls));
            break;
        }
        wait_key_release(U32(g_controls));
    }
    news_photo_leave();
    if (!challenge) memcpy(mem + g_robot_palette, robots, sizeof robots);
}
