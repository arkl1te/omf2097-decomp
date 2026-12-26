/* mechlab.cpp, continued - drawing the mech lab, rewritten from the recompiled code.
 *
 * The upper part shows a pilot and the robot, or a tournament, or five rivals next to each other; it is drawn when it
 * changes and kept as the background. The panel with the menu is below (mechlab_draw_panel). lab_frame() draws what
 * is new in each frame: the texts about the selected entry, the cursor, and the pilot's name and money. */
#include <stdio.h>

#include <math.h>

#include "lab.h"
#include "mouse.h"
#include "presence.h"

enum { ROBOT_COUNT = 11 };
enum { WIDTH = 320, TOP_HEIGHT = 129 };         /* of the upper part */
enum { LABEL = 0xA5, VALUE = 0xA7, TITLE = 0x60, DETAIL = 0x61, INFO = 0x62 };         /* colours of texts */
#define NO_BACKGROUND 0xFF
#define FONT_STYLE 0x16                         /* uint16, of a font: 0x80, or 0 for these texts */

static int32_t text_length(gptr text) { return (int32_t)strlen(gstr(text)); }
static void draw_text(gptr text, int32_t x, int32_t y, uint32_t color) {
    font_draw_text(U32(g_font), text, x, y, color, NO_BACKGROUND);
}
static void draw_message(int32_t id, int32_t x, int32_t y, uint32_t color) { draw_text(lang_string(id), x, y, color); }

/* ---- one frame --------------------------------------------------------------------------------------- */

/* What the selected upgrade is, the level that is bought or sold, and the price. */
static void draw_upgrade_details(int u) {
    enum { X = 0xCF };
    uint32_t level = upgrade_level(U32(g_pilot1), u);
    bool buying = U8(g_lab_buying);
    ICOUNT(75);
    if (upgrades[u].part) {
        gptr part = upgrade_part(u);
        call_guest_cdecl(w_sprintf, 3, g_text_buffer, lang_string(upgrades[u].label), part);
        draw_text(g_text_buffer, X, 0x95, TITLE);
    } else {
        draw_message(upgrades[u].label, X, 0x95, TITLE);
    }
    draw_message(0x1EA + buying, X, 0xA5, TITLE);
    if (buying ? level >= upgrade_limit(u) : !level) {
        draw_message(buying ? 0x1DE : 0x1E0, X, 0x9D, DETAIL);
        draw_message(0x1DE, X, 0xAD, DETAIL);
    } else {
        call_guest_cdecl(w_sprintf, 3, g_text_buffer, lang_string(0x1EC), level + 1 + buying);
        draw_text(g_text_buffer, X, 0x9D, DETAIL);
        draw_text(money_format(upgrade_cost(u)), X, 0xAD, DETAIL);
    }
}

/* The robots on offer. */
static void draw_offers(void) {
    enum { X = 0xCF, Y = 0x95 };
    ICOUNT(24);
    U8(g_lab_text_row) = 9;
    if (!U32(U32(g_pilot1) + PILOT_OFFERS)) {
        U16(U32(g_font) + FONT_STYLE) = 0;
        call_guest_cdecl(w_sprintf, 2, g_text_buffer, lang_string(0x1E9));
        text_draw_wrapped(U32(g_font), X, Y, g_text_buffer, TITLE, NO_BACKGROUND, 30, 4, 4, 0);
        U16(U32(g_font) + FONT_STYLE) = 0x80;
        return;
    }
    draw_message(0x1CE, X, Y, TITLE);
    ICOUNT(32 * 12);
    for (int32_t i = 0; i < 32; i++) {
        if (!(U32(U32(g_pilot1) + PILOT_OFFERS) & 1u << i)) continue;
        ICOUNT(15);
        int32_t y = Y + I8(g_lab_text_row);
        draw_message(0x20 + i, X, y, DETAIL);
        U8(g_lab_text_row) += 6;
    }
}

/* What the selected training course is, and its price. */
static void draw_training_details(int which) {
    enum { X = 0xC6, Y = 0x9B };
    ICOUNT(60);
    gptr font = U32(g_font);
    call_guest_cdecl(w_sprintf, 2, g_text_buffer, lang_string(0x201 + which));
    U8(g_lab_text_row) = (uint8_t)text_wrapped_height(font, X, Y, g_text_buffer, LABEL, NO_BACKGROUND, 30, 10, 6, 0);
    text_draw_wrapped(font, X, Y, g_text_buffer, TITLE, NO_BACKGROUND, 30, 4, 3, 0);
    uint32_t level = ability(U32(g_pilot1), which);
    int32_t y = Y + I8(g_lab_text_row);
    draw_text(level < HIGHEST_ABILITY ? money_format(training_price(level)) : lang_string(0x1DE), X, y, DETAIL);
}

/* The line about an entry that the original doesn't have, else 0. */
static const char *own_info(void) {
    static const char *const manage[] = {[MANAGE_RENAME] = "GIVE A PILOT ANOTHER NAME", [MANAGE_DELETE] = "DELETE A PILOT FROM DISK",
                                         [MANAGE_DONE] = "RETURN TO THE MAIN MENU"};
    if (I16(g_mechlab_screen) == SCREEN_MANAGE && ENTRY >= 1 && ENTRY <= MANAGE_ENTRIES) return manage[ENTRY];
    return FIXED && I16(g_mechlab_screen) == SCREEN_MAIN && ENTRY == DELETE ? "RENAME OR DELETE A PILOT" : 0;
}

/* Put the line about the selected entry in g_lab_info. */
static void update_info(void) {
    gptr pilot = U32(g_pilot1), value = 0;
    int32_t id = 0;
    bool paint = FIXED && I16(g_mechlab_screen) == SCREEN_PAINT;
    ICOUNT(33);
    switch (I16(g_mechlab_screen)) {
    case SCREEN_DIFFICULTY: id = 0x211 + ENTRY; break;
    case SCREEN_TRAINING: id = 0x215 + ENTRY; break;
    case SCREEN_MAIN:
        id = 0x219 + ENTRY;
        value = RIVAL(pilot, U8(pilot + PILOT_RANK) - 2);        /* who comes next; the record starts with the name */
        break;
    case SCREEN_PAINT: if (paint) break; return;
    case SCREEN_MANAGE: break;
    case SCREEN_SWATCHES: id = 0x224 + 2 * (paint_swatch_button() - 1) + U8(g_lab_buying); break;
    case SCREEN_ROBOT:
        paint = ENTRY == PAINT && paint_has_button();
        id = 0x224 + 2 * (ENTRY - 1) + U8(g_lab_buying);
        for (int u = 0; u < UPGRADES; u++)
            if (upgrades[u].entry == ENTRY && upgrades[u].part) value = upgrade_part(u);
        break;
    default: return;
    }
    if (own_info()) snprintf(gstr(g_lab_info), 84, "%s", own_info());
    else if (paint) paint_info(pilot, gstr(g_lab_info), 84);
    else if (purchase.choosing && !purchase.asking)
        snprintf(gstr(g_lab_info), 84, "LEFT AND RIGHT CHANGE HOW MANY TO %s", purchase.upgrade ? "BUY" : "TAKE");
    else call_guest_cdecl(w_sprintf, 3, g_lab_info, lang_string(id), value);
    if (I16(g_mechlab_screen) == SCREEN_SWATCHES) paint_swatch_info(gstr(g_lab_info), 84);
    U8(g_lab_info_height) = (uint8_t)text_wrapped_height(U32(g_font), 0xA0, 0x8D, g_lab_info, INFO, NO_BACKGROUND, 41, 4, 6, 0);
}

/* Move one coordinate of the cursor towards the selected entry: faster and faster, and slower again close to it. */
static void move_cursor(uint32_t axis) {
    enum { FASTEST = 8, CLOSE = 5 };
    gptr at = g_lab_cursor + 2 * axis, speed = g_lab_cursor_speed + 2 * axis;
    int16_t goal = I16(g_lab_places + (uint32_t)ENTRY * 4 + 2 * axis), v = I16(speed);
    ICOUNT(90);
    v += goal > I16(at);
    v -= I16(at) > goal;
    int32_t eased = (goal - I16(at)) / 8;
    if (v < -1 && eased > v) v++;
    if (v > 1 && eased < v) v--;
    if (v < -FASTEST) v = -FASTEST;
    if (v > FASTEST) v = FASTEST;
    U16(at) += (uint16_t)v;
    int32_t left = I16(at) - goal;
    if (left > -CLOSE && left < CLOSE) v = 0, I16(at) = goal;
    I16(speed) = v;
}

static void draw_cursor(void) {
    ICOUNT(30);
    gptr button = BUTTON(U32(g_buttons), LAB_CURSOR);
    U16(button + BTN_X) = U16(g_lab_cursor);
    U16(button + BTN_Y) = U16(g_lab_cursor + 2);
    U8(button + BTN_FLAGS) |= 1;
    if (I16(button + BTN_FRAME) <= 2) U16(button + BTN_FRAME) = 0;
    if (U16(g_lab_places + (uint32_t)ENTRY * 4) && !U16(g_lab_cursor_stays)) {
        move_cursor(0);
        move_cursor(1);
    }
    U16(g_lab_cursor_stays) = 0;
}

/* The name of a robot, with a + for each level of its enhancement that `pilot` has. */
static gptr robot_name(gptr pilot, int32_t model) {
    gptr name = lang_string(0x20 + model);
    uint32_t levels = FIXED && model >= 0 && model < ROBOT_COUNT ? U8(pilot + PILOT_ENHANCED + (uint32_t)model) : 0;
    if (!levels) return name;
    gstrcpy(g_text_buffer, name);
    strncat(gstr(g_text_buffer), "+++" /* there are three */, levels);
    return g_text_buffer;
}

/* The robot's name and special moves. */
static void draw_robot_texts(gptr pilot, int32_t model) {
    text_draw_wrapped(U32(g_font), 0x10A, 0x14, lang_string(0x1ED + model), VALUE, NO_BACKGROUND, 15, 12, 6, 0);
    text_draw_wrapped(U32(g_font), 0x10A, 3, robot_name(pilot, model), VALUE, NO_BACKGROUND, 15, 12, 6, 0);
}

/* The pilot's name, tournament, money, robot and photo, over the robot that moves. */
static void draw_pilot_texts(void) {
    ICOUNT(94);
    draw_text(U32(g_lab_pilot) + PILOT_NAME, 0x0C, 0x38, VALUE);
    draw_text(U32(g_lab_pilot) + PILOT_TOURNAMENT_NAME, 0x0C, 0x56, VALUE);
    draw_message(0x241, 0x0C, 0x50, LABEL);
    U8(g_lab_text_row) = (uint8_t)(text_length(lang_string(0x241)) + 1);
    int32_t x = 0x0C + I8(g_lab_text_row) * 6;
    draw_text(money_format(I32(U32(g_lab_pilot) + PILOT_MONEY)), x, 0x50, VALUE);
    draw_robot_texts(U32(g_lab_pilot), U8(g_mechlab_button));
    if (U32(g_lab_photo) && U32(U32(g_lab_photo))) sprite_draw(U32(U32(g_lab_photo)), 0x0C, 6);
}

/* How many levels are chosen, and what they cost together. */
static void draw_purchase_details(void) {
    enum { X = 0xCF, Y = 0x9B, LINE = 6 };
    snprintf(gstr(g_text_buffer), 32, purchase.upgrade ? "LEVELS:" : "COURSES:");
    draw_text(g_text_buffer, X, Y, TITLE);
    snprintf(gstr(g_text_buffer), 32, "%d OF %d", purchase.count, purchase.most);
    draw_text(g_text_buffer, X, Y + LINE, DETAIL);
    snprintf(gstr(g_text_buffer), 32, "TOTAL COST:");
    draw_text(g_text_buffer, X, Y + 3 * LINE, TITLE);
    draw_text(money_format(purchase_price(U32(g_pilot1), purchase.count)), X, Y + 4 * LINE, DETAIL);
}

/* The texts about the selected entry. */
static void draw_details(void) {
    int16_t entry = ENTRY;
    ICOUNT(50);
    bool choosing = purchase.choosing && !purchase.asking;
    if (I16(g_mechlab_screen) == SCREEN_ROBOT && U16(g_lab_details) && !choosing) {
        for (int u = 0; u < UPGRADES; u++)
            if (upgrades[u].entry == entry) draw_upgrade_details(u);
        if (entry == 10 || I16(g_lab_list_offers) == 10) draw_offers();
        if (entry == PAINT && paint_has_button()) paint_draw_details(U32(g_pilot1));
    }
    U16(U32(g_font) + FONT_STYLE) = 0;
    if (choosing && U16(g_lab_details)) draw_purchase_details();
    else if (I16(g_mechlab_screen) == SCREEN_TRAINING && U16(g_lab_details) && entry >= 1 && entry <= ABILITIES)
        draw_training_details(entry - 1);
    U16(U32(g_font) + FONT_STYLE) = 0x80;
    if (U8(g_mechlab_redraw_info)) update_info();
    int32_t y = 0x8D - (I8(g_lab_info_height) >> 1) - 3;
    text_draw_wrapped(U32(g_font), 0xA0, y, g_lab_info, INFO, NO_BACKGROUND, 41, 4, 6, 0);
}

/* ---- turning the robot with the mouse ------------------------------------------------------------------ */

/* The robot turns by itself, a frame of its animation in each frame of the lab. While it is dragged it follows the mouse, and
   when it is let go it keeps the speed it had, which slowly becomes the usual one again. */
static struct {
    bool held, spins;
    double frame, speed;                                 /* of the animation, and frames of it per frame of the lab */
    float x;                                             /* the mouse, in the last frame */
} turning;

bool lab_robot_held(void) { return turning.held; }
bool lab_robot_spins(void) { return turning.held || turning.spins; }

/* Is the robot at this place? That is, in the smallest box around all pictures of its animation. */
static bool robot_is_at(gptr button, float x, float y) {
    int32_t x0 = WIDTH, y0 = TOP_HEIGHT, x1 = 0, y1 = 0;
    for (uint32_t i = 0; i < U8(button + BTN_SPRITE_COUNT); i++) {
        gptr s = button + BTN_SPRITES + i * 0x10;
        int32_t left = I16(s + SPRITE_X), top = I16(s + SPRITE_Y), right = left + I16(s + SPRITE_WIDTH), bottom = top + I16(s + SPRITE_HEIGHT);
        if (left < x0) x0 = left;
        if (top < y0) y0 = top;
        if (right > x1) x1 = right;
        if (bottom > y1) y1 = bottom;
    }
    return x >= (float)x0 && x < (float)x1 && y >= (float)y0 && y < (float)y1;
}

/* After the animations have moved on: put the robot's where the mouse wants it. */
static void robot_turn(void) {
    const double USUAL = 1, FASTEST = 12, FRAMES_PER_PIXEL = -0.5 /* its front goes from right to left */;
    const double SETTLES = 0.0092 /* per frame, of the difference: about 1.5 s until two thirds are gone */, NEWEST = 0.35;
    gptr button = BUTTON(U32(g_buttons), ROBOTS + U8(g_mechlab_button));
    if (!FIXED) return;
    static float last_press_x, last_press_y;             /* so that a button held since somewhere else doesn't count */
    static bool was_held;
    bool pressed = mouse_state.held && (!was_held || mouse_state.press_x != last_press_x || mouse_state.press_y != last_press_y);
    was_held = mouse_state.held;
    last_press_x = mouse_state.press_x;
    last_press_y = mouse_state.press_y;
    if (!(U8(button + BTN_FLAGS) & 1)) {                 /* something else is shown */
        turning.held = turning.spins = false;
        return;
    }
    if (pressed && U8(g_net_mode) != 1 && robot_is_at(button, mouse_state.press_x, mouse_state.press_y)) {
        if (!turning.spins) turning.speed = 0;
        if (!lab_robot_spins()) turning.frame = I16(button + BTN_FRAME);
        turning.held = true;
        turning.x = mouse_state.press_x;
    }
    if (!lab_robot_spins()) return;

    if (turning.held) {
        double moved = (double)(mouse_state.x - turning.x) * FRAMES_PER_PIXEL;
        turning.x = mouse_state.x;
        turning.frame += moved;
        turning.speed += (moved - turning.speed) * NEWEST;       /* the mean of the last few frames */
        if (turning.speed > FASTEST) turning.speed = FASTEST;
        if (turning.speed < -FASTEST) turning.speed = -FASTEST;
        turning.held = mouse_state.held;
        turning.spins = true;
        host_mouse_wanted();
    } else {
        turning.speed += (USUAL - turning.speed) * SETTLES;
        turning.frame += turning.speed;
        if (fabs(turning.speed - USUAL) < 0.03) turning.spins = false;
    }
    double turn = I16(button + BTN_START_FRAME);         /* frames of a whole turn */
    turning.frame -= floor(turning.frame / turn) * turn;
    int32_t frame = (int32_t)turning.frame;
    U16(button + BTN_FRAME) = (uint16_t)(frame < (int32_t)turn ? frame : 0);
}

/* Draw the lab. With `places`, only take over where the cursor goes for each entry of a new menu. A frame lasts
   until the timer has got to the next even tick. */
void lab_frame(gptr places) {
    presence_scene(SCENE_LAB);
    ICOUNT(40);
    gptr table = U32(g_anim_table);
    anim_table_new_frame(table);
    if (!U16(g_lab_cursor + 2)) U16(g_lab_cursor + 2) = U16(g_lab_cursor) = 0xA0;
    if (places) {
        gmemcpy(g_lab_places, places, PLACES_SIZE);
        screen_collect_drawings(U32(g_buttons), table);
    } else {
        anim_table_new_frame(table);
        screen_collect_drawings(U32(g_buttons), table);
        if (U16(g_lab_label_frames)) {
            draw_list_draw(table, 0x3C0F0 /* mechlab_draw_labels */);
            U16(g_lab_label_frames)--;
        } else {
            draw_list_draw(table, 0);
        }
        draw_details();
        arena_update_hazards(U32(g_buttons));
        robot_turn();
        draw_cursor();
    }
    if (places || !(U8(g_mechlab_busy) || U8(g_mechlab_busy + 1))) {
        if (!places && !U8(g_mechlab_busy + 2)) draw_pilot_texts();
        if (U8(g_lab_colors_new)) {
            set_palette_range(g_screen, 0, 0x30, g_robot_palette);
            U8(g_lab_colors_new) = 0;
        }
    }
    if (!U32(g_timer_installed)) return;
    while (U16(g_lab_frame_time) >> 1 == U16(g_timer_ticks) >> 1) {
        ICOUNT(8);
        IRQ_POLL_AT(0x3EEA0u);
    }
    U16(g_lab_frame_time) = U16(g_timer_ticks);
}

void mechlab_draw(void) { lab_frame(0); }
void lab_draw_typing(void) { lab_frame(0); }             /* a copy, behind the name that is typed */

/* The pixels of a menu entry that can't be chosen: up to three shades towards the background. */
void disabled_shade(gptr pixels, uint32_t unused, uint32_t count) {
    (void)unused;
    ICOUNT(9 + 12 * (int32_t)count);
    for (int16_t i = 0; i < (int32_t)count; i++) {
        uint8_t v = U8(pixels + (uint32_t)(int32_t)i);
        if (v >= 84 && v <= 94) U8(pixels + (uint32_t)(int32_t)i) = v + 3 > 95 ? 95 : (uint8_t)(v + 3);
    }
}

/* ---- the upper part: a pilot ------------------------------------------------------------------------- */

/* Where the text behind a label at x starts. */
static int32_t after_label(int32_t x, int32_t label) {
    ICOUNT(15);
    return x + (text_length(lang_string(label)) + 1) * 6;
}

/* A label with a number behind it, for which `buffer` is used. */
static void draw_number(int32_t x, int32_t y, int32_t label, uint32_t number, gptr buffer) {
    ICOUNT(8);
    draw_message(label, x, y, LABEL);
    x = after_label(x, label);
    call_guest(w_ltoa, number, buffer, 10, 0);
    draw_text(buffer, x, y, VALUE);
}

/* Where the names and gauges of the upgrades are, and these below them. */
enum { GAUGE_BELOW = 6 };
static const struct { uint8_t upgrade, x, y; uint16_t label; } gauges[UPGRADES] = {
    {ARM_POWER, 0x7D, 0x60, 0x247}, {LEG_POWER, 0x7D, 0x6B, 0x249}, {ARMOR, 0x7D, 0x76, 0x24A},
    {ARM_SPEED, 0xE4, 0x60, 0x246}, {LEG_SPEED, 0xE4, 0x6B, 0x248}, {STUN_RESISTANCE, 0xE4, 0x76, 0x24B},
};

/* The gauge of what is being bought. */
struct gauge purchase_gauge(void) {
    if (!purchase.upgrade) return (struct gauge){0x0C, 0x66 + 11 * purchase.which, 3, 25};
    int k = 0;
    while (gauges[k].upgrade != purchase.which) k++;
    return (struct gauge){gauges[k].x, gauges[k].y + GAUGE_BELOW, 8, (int32_t)upgrade_limit(purchase.which) + 1};
}

/* Highlight it: a frame, and on it the levels that are bought. */
static void draw_purchase(gptr pilot) {
    enum { HEIGHT = 3 };
    struct gauge g = purchase_gauge();
    uint32_t left = (uint32_t)g.x, top = (uint32_t)g.y, right = left + (uint32_t)(g.cells * g.cell), bottom = top + HEIGHT;
    uint32_t cell = (uint32_t)g.cell, first = left + (uint32_t)(purchase_level(pilot) + 1) * cell;
    screen_fill_rect(g_screen, left - 1, top - 1, right + 1, top, PURCHASE_COLOR);
    screen_fill_rect(g_screen, left - 1, bottom, right + 1, bottom + 1, PURCHASE_COLOR);
    screen_fill_rect(g_screen, left - 1, top, left, bottom, PURCHASE_COLOR);
    screen_fill_rect(g_screen, right, top, right + 1, bottom, PURCHASE_COLOR);
    for (uint32_t i = 0; i < (uint32_t)purchase.count; i++)          /* with a gap between them, to count them */
        screen_fill_rect(g_screen, first + i * cell, top, first + (i + 1) * cell - 1, bottom, PURCHASE_COLOR);
}

/* The gauges of the abilities and of the upgrades with these levels. The name of what is being bought is brighter. */
static void draw_gauges(gptr pilot, const uint32_t levels[UPGRADES]) {
    ICOUNT(170);
    for (int a = 0; a < ABILITIES; a++) {
        bool bought = purchase.choosing && !purchase.upgrade && purchase.which == a;
        draw_message(0x243 + a, 0x0C, 0x60 + 11 * a, bought ? VALUE : LABEL);
        gauge_draw_small(0x0C, 0x66 + 11 * a, (int32_t)ability(pilot, a), 25);
    }
    for (int k = 0; k < UPGRADES; k++) {
        int u = gauges[k].upgrade;
        uint32_t color = purchase.choosing && purchase.upgrade && purchase.which == u ? VALUE : LABEL;
        if (upgrades[u].part) {
            gptr part = upgrade_part(u);
            call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(gauges[k].label), part);
            draw_text(g_message_buffer, gauges[k].x, gauges[k].y, color);
        } else {
            draw_message(gauges[k].label, gauges[k].x, gauges[k].y, color);
        }
        gauge_draw(gauges[k].x, gauges[k].y + GAUGE_BELOW, (int32_t)levels[u] + 1, (int32_t)upgrade_limit(u));
    }
    if (purchase.choosing) draw_purchase(pilot);
}

/* Show a pilot in the upper part, and in the TRADE menu the selected robot, without upgrades. */
void lab_show_pilot(gptr pilot) {
    ICOUNT(115);
    int32_t model = pilot_model(pilot);
    uint32_t levels[UPGRADES];
    for (int u = 0; u < UPGRADES; u++) levels[u] = upgrade_level(pilot, u);
    U8(g_mechlab_busy + 2) = !U8(pilot + PILOT_NAME);
    U32(g_lab_pilot) = pilot;
    robot_load_limits(model);
    if (I16(g_mechlab_screen) == SCREEN_TRADE && U16(g_lab_details)) {
        memset(levels, 0, sizeof levels);
        uint16_t left = U16(g_lab_entry);
        ICOUNT(10 + 32 * 10);
        for (int32_t i = 0; i < 32; i++)
            if (U32(pilot + PILOT_OFFERS) & 1u << i && !--left) {
                model = i;
                break;
            }
    }
    robot_load_limits(model);
    frame_restore(U32(g_buttons));
    sprite_draw(LAB_SPRITE(BACKGROUNDS, 1), 0, 0);
    sprite_draw(LAB_SPRITE(BACKGROUNDS, 2), 0, 0);
    lab_select_robot(model, (uint16_t)model);
    if (!U8(g_mechlab_busy + 2)) {
        ICOUNT(319);
        gptr number = stack_alloc(12);
        draw_robot_texts(pilot, model);
        pilot_update_prices(pilot);
        draw_text(pilot + PILOT_NAME, 0x0C, 0x38, VALUE);
        if (U8(pilot + PILOT_RANK)) {
            draw_number(0x0C, 0x3E, 0x23E, U8(pilot + PILOT_RANK), number);
        } else {
            draw_message(0x23E, 0x0C, 0x3E, LABEL);
            int32_t x = after_label(0x0C, 0x23E);
            draw_message(0x23C, x, 0x3E, VALUE);
        }
        draw_number(0x0C, 0x44, 0x23F, U16(pilot + PILOT_WINS), number);
        draw_number(0x0C, 0x4A, 0x240, U16(pilot + PILOT_LOSSES), number);
        draw_message(0x241, 0x0C, 0x50, LABEL);
        int32_t x = after_label(0x0C, 0x241);
        draw_text(money_format(I32(pilot + PILOT_MONEY)), x, 0x50, VALUE);       /* this needs a message too: not before */
        draw_text(pilot + PILOT_TOURNAMENT_NAME, 0x0C, 0x56, VALUE);
        draw_gauges(pilot, levels);
        if (U32(pilot + PILOT_PHOTO)) sprite_draw(U32(pilot + PILOT_PHOTO), 0x0C, 6);
        U32(g_lab_photo) = pilot + PILOT_PHOTO;
        if (U8(pilot + PILOT_NUMBER) > 11) U8(pilot + PILOT_NUMBER) = 0;
        stack_free(12);
    }
    lab_select_robot(model, (uint16_t)model);
    frame_save(U32(g_buttons));
    U8(g_mechlab_redraw_top) = 1;
    gmemcpy(g_color_gradients, g_pilot_palettes + (uint32_t)pilot_model(pilot) * PALETTE_SIZE, PALETTE_SIZE);
    robot_palette_build(pilot, 0);
    U8(g_lab_colors_new) = 1;
}

/* ---- the upper part: the rivals next to the one selected ---------------------------------------------- */

/* The simulator shows so many pilots next to each other, of the ranking and then of those saved in files. */
enum { SHOWN = 5, CARD_WIDTH = 62, CARDS_X = 5, CARDS_Y = 3, CARDS_END = 0x47 };

/* The first one of them. */
static int16_t first_shown(int16_t selected) {
    int16_t first = (int16_t)(selected - 2);
    if (first < 0) first = 0;
    while (first > I16(U32(g_pilot1) + PILOT_RANKED) - 4 + I16(g_saved_pilots)) first--;
    return first;
}

/* The one at a place on the screen, while `selected` is selected; -1 = none. */
int32_t lab_opponent_at(int32_t selected, int32_t x, int32_t y) {
    if (x < CARDS_X || x >= CARDS_X + SHOWN * CARD_WIDTH || y < CARDS_Y || y >= CARDS_END) return -1;
    int32_t place = first_shown((int16_t)selected) + (x - CARDS_X) / CARD_WIDTH;
    return place >= 0 && place <= I16(U32(g_pilot1) + PILOT_RANKED) + I16(g_saved_pilots) ? place : -1;
}

/* Show five pilots of the ranking around place `selected`, the player's own and those saved in files among them (after
   the rivals), and the details of the selected one. */
void lab_show_opponents(int32_t selected_arg) {
    enum { FRAME = 0xF8 };
    int16_t selected = (int16_t)selected_arg, first = first_shown(selected);
    gptr pilot = U32(g_pilot1), robot = g_lab_robot, card = stack_alloc(RIVAL_SIZE);
    ICOUNT(80);
    U8(g_lab_cant_select) = 0;
    int32_t own_place = U8(pilot + PILOT_RANK) - 1;
    bool after_own = own_place < first;                          /* the places from there on are one lower in the record */
    gmemset(U32(g_frame_buffer), 0, WIDTH * TOP_HEIGHT);
    int32_t x = (selected - first) * CARD_WIDTH + CARDS_X;
    screen_fill_rect(g_screen, (uint32_t)x, CARDS_Y, (uint32_t)(x + CARD_WIDTH), CARDS_END, FRAME);

    for (int16_t i = first; i < first + SHOWN; i++) {
        int32_t column = (int16_t)(i - first);
        gptr shown = card, owner = 0;                            /* the player's pilot, not a rival */
        ICOUNT(35);
        if (i == U8(U32(g_pilot1) + PILOT_RANK) - 1) {
            owner = U32(g_pilot1);
            rival_from_pilot(card, owner);
            pilot_card_draw(card, column, 1);
            after_own = true;
            if (i == selected) U8(g_lab_cant_select) = 1;
        } else if (i > I16(U32(g_pilot1) + PILOT_RANKED)) {
            robot_free(U32(g_pilot2));
            uint32_t file = (uint32_t)(i - I16(U32(g_pilot1) + PILOT_RANKED) - 1);
            U8(g_pilot_keep_photos) = 1;
            pilot_load(U32(g_pilot2), U32(g_saved_pilot_names) + file * SAVED_NAME_SIZE);
            U8(U32(g_pilot2) + PILOT_RANK) = 0;
            owner = U32(g_pilot2);
            rival_from_pilot(card, owner);
            pilot_card_draw(card, column, 2);
            robot_free(U32(g_pilot2));
        } else {
            shown = RIVAL(U32(g_pilot1), i - after_own);
            pilot_card_draw(shown, column, 0);
        }
        if (i != selected) continue;
        pilot_from_rival(shown, robot);
        if (FIXED && owner) gmemcpy(robot + PILOT_ENHANCED, owner + PILOT_ENHANCED, ROBOT_COUNT);
        else if (FIXED) gmemset(robot + PILOT_ENHANCED, 0, ROBOT_COUNT);
    }

    ICOUNT(200);
    U8(g_mechlab_busy + 1) = 1;
    lab_select_robot(0, 0);
    robot_load_limits(pilot_model(robot));
    draw_message(0x23D, 0x0C, 0x4A, LABEL);
    x = after_label(0x0C, 0x23F);                                /* as wide as another label */
    draw_text(robot + PILOT_NAME, x, 0x4A, VALUE);
    draw_message(0x242, 0x0C, 0x50, LABEL);
    x = after_label(0x0C, 0x23F);
    draw_text(robot_name(robot, pilot_model(robot)), x, 0x50, VALUE);
    draw_number(0xA0, 0x4A, 0x23F, U16(robot + PILOT_WINS), g_text_buffer);
    draw_number(0xA0, 0x50, 0x240, U16(robot + PILOT_LOSSES), g_text_buffer);
    uint32_t levels[UPGRADES];
    for (int u = 0; u < UPGRADES; u++) levels[u] = upgrade_level(robot, u);
    draw_gauges(robot, levels);
    backdrop_save_rect(U32(g_buttons), 0, 0, WIDTH, TOP_HEIGHT);
    screen_copy_rect(g_screen, 0, 0, WIDTH, TOP_HEIGHT);
    stack_free(RIVAL_SIZE);
}

/* ---- the upper part: a tournament ---------------------------------------------------------------------- */

static gptr row_of(uint32_t buffer, int32_t y) { return U32(buffer) + (uint32_t)(y * WIDTH); }

/* Clear the upper part in eight frames, one of every eight rows more in each. */
void lab_wipe_out(void) {
    ICOUNT(8 * 15);
    for (int32_t frame = 0; frame < 8; frame++) {
        lab_frame(0);
        for (int32_t y = 0; y < TOP_HEIGHT; y++) {
            ICOUNT(17);
            if (y % 8 > frame) continue;
            ICOUNT(23);
            gmemset(row_of(g_frame_buffer, y), 0, WIDTH);
            gmemcpy(row_of(g_back_buffer, y), row_of(g_frame_buffer, y), WIDTH);
        }
        mechlab_present();
    }
}

/* The reverse, for the pilot that is shown again. */
void lab_wipe_in(void) {
    ICOUNT(8 * 15);
    for (int32_t frame = 0; frame < 8; frame++) {
        lab_frame(0);
        for (int32_t y = 0; y < TOP_HEIGHT; y++) {
            ICOUNT(15);
            if (y % 8 <= frame) continue;
            ICOUNT(10);
            gmemset(row_of(g_frame_buffer, y), 0, WIDTH);
        }
        anim_table_new_frame(U32(g_anim_table));
        screen_present_all();
    }
}

/* Show tournament `number` of g_tournament_names: read its fee, and its photo file and name into the second pilot's
   record, and draw its picture and text. Both picture and texts come in up to ten languages; the first one stands in
   for those that are missing. */
void lab_show_tournament(int32_t number) {
    enum { LANGUAGES = 10, SPRITE = 0x10, COLORS = 40, FIRST_COLOR = 0x80, FEE = 0x1E, POSITIONS = 0x12C };
    gptr frame = stack_alloc(0x6C), picture = frame, other = frame + SPRITE, first = frame + 2 * SPRITE;
    gptr text = frame + 0x30, name = frame + 0x34, value = frame + 0x38, path = frame + 0x3C;
    ICOUNT(260);
    U32(text) = U32(name) = 0;
    sprite_init(picture);
    sprite_init(other);
    sprite_init(first);
    lab_wipe_out();
    U8(g_mechlab_busy) = 1;
    lab_select_robot(0, 0);

    gstrcpy(path, TOURNAMENT_NAME((int16_t)number));
    gstrcpy(path + (uint32_t)strlen(gstr(path)), 0x80D4B /* ".trn" */);
    uint32_t fd = (uint32_t)(int16_t)call_guest_cdecl(w_sopen, 2, path, 0x200);
    if (fd == 0xFFFFFFFF) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0xA8), path);
        fatal_error(g_message_buffer, 0x106D, 0x80D50 /* "mechlab.cpp" */);
    }
    call_guest(w_lseek, fd, FEE, 0, 0);
    call_guest(w_read, fd, g_tournament_fee, 4, 0);
    call_guest(w_lseek, fd, 0, 0, 0);
    call_guest(w_read, fd, value, 2, 0);                         /* how many rivals; the picture is behind them */
    call_guest(w_lseek, fd, POSITIONS + U16(value) * 4u, 0, 0);
    call_guest(w_read, fd, value, 4, 0);
    call_guest(w_lseek, fd, U32(value), 0, 0);
    for (int32_t i = 0; i < LANGUAGES; i++) record_read(i == 0 ? first : i == U8(g_language) ? picture : other, (int32_t)fd);
    if (!U16(picture + 4)) {
        gmemcpy(picture, first, SPRITE);
        U32(first) = 0;
    }
    call_guest(w_read, fd, g_color_gradients + FIRST_COLOR * 3, COLORS * 3, 0);
    set_palette_range(g_screen, FIRST_COLOR, COLORS, g_color_gradients + FIRST_COLOR * 3);
    read_block(text, fd);
    gstrcpy(U32(g_pilot2) + PILOT_PHOTO_FILE, U32(text));
    for (int32_t i = 0; i < LANGUAGES; i++) {
        ICOUNT(24);
        read_block(name, fd);
        if ((i == U8(g_language) && U8(U32(name))) || i == 0) gstrcpy(U32(g_pilot2) + PILOT_TOURNAMENT_NAME, U32(name));
        read_block(name, fd);
        if ((i == U8(g_language) && U8(U32(name))) || i == 0) str_assign(text, U32(name));
    }
    gmemset(U32(g_frame_buffer), 0, WIDTH * TOP_HEIGHT);
    sprite_draw(picture, 0, 0);
    text_draw_lines(U32(g_font), U32(text), 0, 0, LABEL, NO_BACKGROUND, WIDTH, TOP_HEIGHT);
    backdrop_save_rect(U32(g_buttons), 0, 0, WIDTH, TOP_HEIGHT);
    ICOUNT(8 * 12);
    for (int32_t step = 0; step < 8; step++) {
        lab_frame(0);
        for (int32_t y = 0; y < TOP_HEIGHT; y++) {
            ICOUNT(17);
            if (y % 8 > step) continue;
            ICOUNT(18);
            gmemcpy(row_of(g_back_buffer, y), row_of(g_frame_buffer, y), WIDTH);
        }
        mechlab_present();
    }
    if (U32(text)) call_guest(w_free, U32(text), 0, 0, 0);
    if (U32(name)) call_guest(w_free, U32(name), 0, 0, 0);
    call_guest(w_close, fd, 0, 0, 0);
    sprite_free(first);
    sprite_free(other);
    sprite_free(picture);
    stack_free(0x6C);
}
