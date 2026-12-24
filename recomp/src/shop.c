/* shop.cpp - the mechanic's screen after a tournament fight, rewritten from the recompiled code: what the repair costs,
 * what the fight brought, and its statistics. It looks like the screen before the fight (vs.c), with the player's robot. */
#include "dents.h"
#include "float.h"
#include "lab.h"
#include "presence.h"
#include "vs.h"

/* ---- damage on the robot ------------------------------------------------------------------------------------------ */

/* Darken `count` pixels by those of a sprite, but only where the robot is; called while it is drawn (sprite_draw_with2). */
static void darken(gptr pixels, uint32_t count, gptr shades, bool reversed) {
    enum { ROBOT_COLORS = 48 };
    ICOUNT(14);
    for (int16_t i = 0; i < (int32_t)count; i++) {
        uint8_t color = U8(pixels + i);
        ICOUNT(10);
        if (color >= ROBOT_COLORS) continue;
        uint32_t shade = U8(shades + (reversed ? count - 1 - (uint32_t)i : (uint32_t)i)) * (color & 15u) >> 4 & 0xFF;
        ICOUNT(17);
        U8(pixels + i) = (uint8_t)((color & 0xF0) + (shade > 15 ? 15 : shade));
    }
}
void damage_shade(gptr pixels, gptr shades, uint32_t count) { darken(pixels, count, shades, false); }
void damage_shade_reversed(gptr pixels, gptr shades, uint32_t count) { darken(pixels, count, shades, true); }

/* The more damage, the more marks on the robot. */
static void damage_draw(void) {
    enum { MOST = 170, WIDTH = 160, HEIGHT = 140 };
    gptr pilot = U32(g_pilot1);
    int32_t max = I16(pilot + PILOT_HEALTH_MAX), marks = (max - I16(pilot + PILOT_HEALTH)) * MOST / max;
    for (int16_t i = 0; i < marks; i++) {
        ICOUNT(36);
        U16(g_draw_flags) = (uint16_t)random_below(3);
        int32_t y = (int32_t)random_below(HEIGHT), x = (int32_t)random_below(WIDTH);
        gptr mark = BUTTON(U32(g_buttons), VS_DAMAGE);
        uint32_t which = random_below(U8(mark + BTN_SPRITE_COUNT));
        uint32_t flags = U16(g_draw_flags);
        if (dents_mark(i, &x, &y, &which, &flags)) U16(g_draw_flags) = (uint16_t)flags;         /* those it had in the fight */
        sprite_draw_with2(mark + BTN_SPRITES + which * 0x10, x, y, 0x1E618 /* damage_shade */, 0x1E678 /* .._reversed */);
    }
    ICOUNT(14);
}

/* ---- money --------------------------------------------------------------------------------------------------------- */

/* What repairing a pilot's robot costs, by the health that the first pilot has lost and the robot's upgrades and model. */
int32_t repair_cost(gptr pilot) {
    static const uint8_t weights[UPGRADES] = {
        [ARM_SPEED] = 8, [LEG_SPEED] = 8, [ARM_POWER] = 8, [LEG_POWER] = 8, [ARMOR] = 4, [STUN_RESISTANCE] = 10,
    };
    ICOUNT(98);
    uint32_t worth = 0;
    for (int u = 0; u < UPGRADES; u++) worth += upgrade_level(pilot, u) * weights[u];
    double factor = dbl_add(dbl_from_flt(flt_mul(flt_from_uint(worth), 1 / 37.0f)), 0.77);
    factor = dbl_mul(factor, dbl_from_flt(FLT(g_repair_factors + 4 * (uint32_t)pilot_model(pilot))));
    int32_t lost = I16(U32(g_pilot1) + PILOT_HEALTH_MAX) - I16(U32(g_pilot1) + PILOT_HEALTH);
    float damage = flt_mul(flt_from_int(lost), 0.55f);
    return (int32_t)call_guest(w_float_to_uint, flt_bits(flt_mul(damage, flt_from_dbl(factor))), 0, 0, 0);
}

/* What beating the second pilot brings: more for a rich one, and the more the higher the player is in the ranking and the
   less the player's own robot is worth. `worth` is that of the robot, without what the cheapest one costs. */
static int32_t prize_money(int32_t worth) {
    enum { RANKS = 34 };
    gptr player = U32(g_pilot1), rival = U32(g_pilot2);
    uint32_t rank = U8(player + PILOT_RANK);
    ICOUNT(75);
    double place = dbl_from_int((int32_t)rank - 1);
    double tenth = dbl_add(dbl_mul(place, 0.1), 1.0);
    double factor = dbl_mul(dbl_from_flt(flt_from_dbl(tenth)), tenth);
    factor = dbl_mul(factor, dbl_add(dbl_mul(place, 0.2), 1.0));
    if (pilot_beaten(player)) return 0;

    double prize = dbl_from_int((I32(rival + PILOT_ROBOT_WORTH) + I32(rival + PILOT_MONEY)) / 45 + I32(rival + PILOT_PRIZE));
    int32_t money = dbl_to_int(dbl_add(prize, dbl_mul(dbl_div(dbl_from_int(worth), factor), 1.0 / 30)));
    float bonus = (int32_t)rank - 1 < RANKS ? flt_mul(flt_from_int(I16(g_rank_bonuses + 2 * rank)), FLT(player + PILOT_BONUS))
                                            : flt_mul(FLT(player + PILOT_BONUS), 5.0f);
    money = flt_to_int(flt_add(flt_from_int(money), bonus));
    money = dbl_to_int(dbl_mul(dbl_from_int(money), 0.7));
    return flt_to_int(flt_mul(flt_from_int(money), FLT(U32(g_pilot1) + PILOT_PRIZES)));
}

static void say(int32_t id) {
    ICOUNT(9);
    call_guest_cdecl(w_sprintf, 2, g_message_buffer, lang_string(id));
}

/* Take the bill. Whoever can't pay loses an upgrade, or without one gets away with it once; the second time in a row (`owed`
   already) the pilot is out of the tournament. */
static void pay(int32_t amount, bool owed) {
    gptr pilot = U32(g_pilot1);
    ICOUNT(13);
    I32(pilot + PILOT_MONEY) += amount;
    if (I32(pilot + PILOT_MONEY) >= 0) return;
    bool upgraded = false;
    for (int u = 0; u < UPGRADES; u++) ICOUNT(2), upgraded |= upgrade_level(pilot, u) != 0;
    if (upgraded) {
        ICOUNT(14);
        gptr sold = pilot_sell_upgrade(pilot);
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0x25E), sold);
        if (I32(U32(g_pilot1) + PILOT_MONEY) < 0) U32(U32(g_pilot1) + PILOT_MONEY) = 0;
    } else if (owed) {
        say(0x25D);
        U32(U32(g_pilot1) + PILOT_MONEY) = 0;
        U8(U32(g_pilot1) + PILOT_RANK) = 0;
        memset(mem + U32(g_pilot1) + PILOT_TOURNAMENT_FILE, 0, 13);
        memset(mem + U32(g_pilot1) + PILOT_TOURNAMENT_NAME, 0, 31);
    } else {
        say(0x25C);
    }
}

/* What the mechanic says about the fight, in g_message_buffer. True if in a good mood. */
static bool comment(void) {
    enum { GAVE_UP = 0x24D, LOST = 0x24E /* .. 5 */, BADLY = 0x253 /* .. 3 each */, NOT_BAD = 0x256, WELL = 0x259, ENHANCEMENT = 0x24C };
    gptr pilot = U32(g_pilot1);
    int32_t health = (int16_t)(I16(pilot + PILOT_HEALTH) * 100 / I16(pilot + PILOT_HEALTH_MAX));
    bool happy = false;
    ICOUNT(24);
    if (health < 0 || !pilot_beaten(U32(g_pilot2))) {
        if (!pilot_beaten(pilot)) {
            say(GAVE_UP);
            U32(g_points) = 0;
        } else {
            say(LOST + (int32_t)random_below(5));
        }
    } else {
        happy = health >= 70;
        say((health < 30 ? BADLY : health < 70 ? NOT_BAD : WELL) + (int32_t)random_below(3));
    }
    if (U8(U32(g_pilot1) + PILOT_SECRETS) & 1) {
        say(ENHANCEMENT);
        happy = true;
    }
    return happy;
}

/* ---- the report ------------------------------------------------------------------------------------------------------- */

enum { LABEL = 0xA3, VALUE = 0xA7 };                    /* colours */

/* A line: its name at `x`, and the value behind it. */
static void label_draw(int32_t id, int32_t x, int32_t y) { font_draw_text(U32(g_font), lang_string(id), x, y, LABEL, 0xFF); }
static int32_t after_label(int32_t id, int32_t x) { return x + 6 + 6 * (int32_t)strlen(gstr(lang_string(id))); }

static void money_line(int32_t id, int32_t amount, int32_t y) {
    enum { LEFT = 0x9C };
    ICOUNT(42);
    label_draw(id, LEFT, y);
    int32_t x = after_label(id, LEFT);
    font_draw_text(U32(g_font), money_format(amount), x, y, VALUE, 0xFF);
}

static void heading(int32_t id, int32_t y, int32_t line_height) {
    enum { MIDDLE = 0xF0 };
    ICOUNT(42);
    int32_t height = (int16_t)text_wrapped_height(U32(g_font), 0x9C, y, lang_string(id), VALUE, 0xFF, 0x23, 8, (uint32_t)line_height, 0);
    text_draw_wrapped(U32(g_font), MIDDLE, (int16_t)(0x0D - height / 2 + (y - 0x10)), lang_string(id), VALUE, 0xFF, 0x23, 8, (uint32_t)line_height, 0);
}

/* How a pilot has fought: hits, average damage, attacks that failed, and hits in percent of all attacks. `first` is the
   first of their names. */
static void statistics(gptr pilot, int32_t first, int32_t y) {
    enum { LEFT = 0xB4, LINE = 7 };
    for (int32_t line = 0; line < 4; line++, y += LINE) {
        uint32_t hits = U16(pilot + PILOT_HITS) & 0x1FF, attacks = U16(pilot + PILOT_ATTACKS) & 0xFFF;
        ICOUNT(50);
        label_draw(first + line, LEFT, y);
        if (line == 0) call_guest_cdecl(w_sprintf, 3, g_message_buffer, 0x80FB7 /* "%i" */, hits);
        if (line == 1) {
            double average = 0;
            if (hits) {
                ICOUNT(16);
                float damage = flt_mul(flt_from_uint(U16(pilot + PILOT_DAMAGE_DONE) & 0xFFF), 0.55f);
                average = dbl_from_flt(flt_div(damage, flt_from_uint(hits)));
            }
            uint64_t bits = dbl_bits(average);
            call_guest_cdecl(w_sprintf, 4, g_message_buffer, 0x80FBA /* "%2.1f" */, (uint32_t)bits, (uint32_t)(bits >> 32));
        }
        if (line == 2) call_guest_cdecl(w_sprintf, 3, g_message_buffer, 0x80FC6 /* "%i" */, attacks - hits);
        if (line == 3) call_guest_cdecl(w_sprintf, 3, g_message_buffer, 0x80FC9 /* "%i%%" */, attacks ? hits * 100 / attacks : 0);
        int32_t x = after_label(first + line, LEFT);
        font_draw_text(U32(g_font), g_message_buffer, x, y, VALUE, 0xFF);
    }
}

/* The mechanic at work: one worker of each kind on the walkways. As in the original the second one's place is only different
   from the number of the first one's object, not from its place. */
static void add_mechanics(void) {
    enum { NEAR_EDGE = 0x28, LOW = 140 };
    ICOUNT(50);
    int32_t y = walkway_y((int16_t)random_below(3));
    int32_t first = vs_add_worker(VS_WELDER, vs_random_dark_x(0x50, y), y, 0x0B, false), number = first;
    while ((int16_t)number == (uint8_t)first) ICOUNT(9), number = (int32_t)random_below(3);
    y = walkway_y((int16_t)number);
    vs_random_dark_x(0x50, y);
    vs_add_worker(VS_SCIENTIST, NEAR_EDGE, y > LOW ? 0x76 : y, 0x0A, false);
}

/* Show the mechanic after a tournament fight: pay for the repair, and note what the fight brought. */
void shop_run(void) {
    presence_scene(SCENE_SHOP);
    ICOUNT(61);
    lang_string(0xC9);
    U16(g_vs_unused) = 0;
    bool owed = I32(U32(g_pilot1) + PILOT_MONEY) < 0;
    int32_t worth = I32(U32(g_pilot1) + PILOT_ROBOT_WORTH) - I32(g_robot_prices) * 85 / 100 - 500;
    palette_fade_out(g_screen);
    vs_load(0x6C, 0x80FA8 /* "shop.cpp" */, 0x80FB1 /* "vs.bk" */);
    screen_collect_drawings(U32(g_buttons), U32(g_anim_table));
    draw_list_draw(U32(g_anim_table), 0);
    robot_picture_draw(U32(g_pilot1), 0);

    bool happy = comment();
    gptr mechanic = BUTTON(U32(g_buttons), VS_MECHANIC);
    U8(mechanic + BTN_FLAGS) |= 1;
    U16(mechanic + BTN_Y) += 150;
    U8(U32(mechanic + BTN_SCRIPT) + 2) += happy;                        /* its sprite: the letter in the script */

    int32_t repair = repair_cost(U32(g_pilot1));
    pilot_update_prices(U32(g_pilot2));
    int32_t winnings = prize_money(worth), bonuses = I32(g_points) / 1000;
    U32(g_points) = 0;
    if (!pilot_beaten(U32(g_pilot2))) winnings = 0;
    pay(winnings + bonuses - repair, owed);

    ICOUNT(33);
    U16(U32(g_font) + 0x16) = 0x80;
    int32_t height = (int16_t)text_wrapped_height(U32(g_font), 0xA0, 0xAF, g_message_buffer, 0xCF, 0xFF, 0x23, 8, 6, 0);
    text_draw_wrapped(U32(g_font), 0xC3, (int16_t)(0xAF - height / 2), g_message_buffer, 0xCF, 0xFF, 0x23, 8, 6, 0);
    damage_draw();
    heading(0x25F /* financial report */, 0x0D, 6);
    money_line(0x262, winnings, 0x13);
    money_line(0x263, bonuses, 0x1A);
    money_line(0x261, repair, 0x23);
    money_line(0x260 /* profit */, winnings + bonuses - repair, 0x2C);
    heading(0x264 /* fight statistics */, 0x47, 8);
    statistics(U32(g_pilot1), 0x265, 0x50);
    ICOUNT(20);
    text_draw_wrapped(U32(g_font), 0xF0, 0x6D, lang_string(0x26A) /* opponent */, VALUE, 0xFF, 0x23, 8, 8, 0);
    statistics(U32(g_pilot2), 0x26B, 0x75);
    frame_save(U32(g_buttons));
    screen_present_all();
    robot_palette_build(U32(g_pilot1), 0);
    vs_add_gantry(0x0F, false);
    add_mechanics();

    struct vs_wait w;
    for (vs_start(&w); !w.done;) {
        vs_next_frame(&w);
        int32_t key = vs_demo_key(&w, (int16_t)menu_input_read(U32(g_controls), 0xFF));
        ICOUNT(18);
        if (!FIXED && (key == KEY_LEFT || key == KEY_UP)) vs_change_arena(&w, -1);       /* though it isn't shown */
        if (!FIXED && (key == KEY_RIGHT || key == KEY_DOWN)) vs_change_arena(&w, 1);
        vs_handle_key(&w, key);
    }
}
