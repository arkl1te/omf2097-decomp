/* mechlab.cpp, continued - the rivals in a tournament, rewritten from the recompiled code.
 *
 * A pilot's record holds a short record of each rival (RIVAL, lab.h); the rest stays in the tournament's file, .TRN.
 * That file starts with how many there are (16 bits); their positions follow from 0x12C on and their records from
 * 0x44C on. While the player fights, the rivals fight each other for their ranks, earn money and spend it as the
 * player does. */
#include "float.h"
#include "lab.h"

extern int selftest_active;

#define FILE_PRIZES 0x16        /* places in the file: float, see PILOT_PRIZES */
#define FILE_USUAL_WORTH 0x22   /* int32: what somebody who enters it usually has, in money */
#define FILE_POSITIONS 0x12C    /* uint32 per rival */
#define FILE_RIVALS 0x44C

/* ---- a rival's record -------------------------------------------------------------------------------- */

/* Fill a pilot's record from that of a rival: name, levels, colours, money and two flags. */
void pilot_from_rival(gptr rival, gptr pilot) {
    ICOUNT(151 + 5 * strlen(gstr(rival)));
    gstrcpy(pilot + PILOT_NAME, rival);
    U16(pilot + PILOT_SECRETS) = (uint16_t)((U16(pilot + PILOT_SECRETS) & 0xFFFD) | (U8(rival + RIVAL_FLAGS) >> 2 & 1) << 1);
    U16(pilot + PILOT_PHOTO_NUMBER) = (uint16_t)((U16(pilot + PILOT_PHOTO_NUMBER) & 0xFC00) | U8(rival + RIVAL_PHOTO));
    U16(pilot + PILOT_UPGRADES) = (U16(pilot + PILOT_UPGRADES) & 0x8000) | (U16(rival + RIVAL_UPGRADES) & 0x7FFF);
    U16(pilot + PILOT_UPGRADES + 2) = (U16(pilot + PILOT_UPGRADES + 2) & 0x8000) | (U16(rival + RIVAL_UPGRADES + 2) & 0x7FFF);
    U8(pilot + PILOT_ENDURANCE) = (U8(pilot + PILOT_ENDURANCE) & 0x80) | (U8(rival + RIVAL_ENDURANCE) & 0x7F);
    U16(pilot + PILOT_ABILITIES) = (U16(pilot + PILOT_ABILITIES) & 0xC000) | (U16(rival + RIVAL_ABILITIES) & 0x3FFF);
    U16(pilot + PILOT_SKILL) = U16(rival + RIVAL_SKILL);
    U16(pilot + PILOT_BLOCKS) = U16(rival + RIVAL_BLOCKS);
    U32(pilot + PILOT_MONEY) = U32(rival + RIVAL_MONEY);
    U16(pilot + PILOT_RANK) = U16(rival + RIVAL_RANK);          /* and the robot */
    U16(pilot + PILOT_WINS) = U16(rival + RIVAL_WINS);
    U16(pilot + PILOT_LOSSES) = U16(rival + RIVAL_LOSSES);
    gmemcpy(pilot + PILOT_COLORS, rival + RIVAL_COLORS, 3);
    U16(pilot + PILOT_RANKING) = (uint16_t)((U16(pilot + PILOT_RANKING) & 0xFEFF) | (U8(rival + RIVAL_FLAGS) >> 1 & 1) << 8);
    U32(pilot + PILOT_PRIZE) = U32(rival + RIVAL_PRIZE);
}

/* The reverse. A robot model of -1 means that the rival buys one: a random one out of those on offer, of the first
   three in the shareware version, that the money is enough for. */
void rival_from_pilot(gptr rival, gptr pilot) {
    ICOUNT(160 + 5 * strlen(gstr(pilot + PILOT_NAME)));
    gstrcpy(rival, pilot + PILOT_NAME);
    U8(rival + RIVAL_FLAGS) = (uint8_t)((U8(rival + RIVAL_FLAGS) & ~(RIVAL_CLIMBS | RIVAL_HIDDEN)) |
                                        (U16(pilot + PILOT_SECRETS) >> 1 & 1) << 2 | (U16(pilot + PILOT_RANKING) >> 8 & 1) << 1);
    U8(rival + RIVAL_PHOTO) = U8(pilot + PILOT_PHOTO_NUMBER);
    U16(rival + RIVAL_UPGRADES) = (U16(rival + RIVAL_UPGRADES) & 0x8000) | (U16(pilot + PILOT_UPGRADES) & 0x7FFF);
    U16(rival + RIVAL_UPGRADES + 2) = (U16(rival + RIVAL_UPGRADES + 2) & 0x8000) | (U16(pilot + PILOT_UPGRADES + 2) & 0x7FFF);
    U8(rival + RIVAL_ENDURANCE) = (U8(rival + RIVAL_ENDURANCE) & 0x80) | (U8(pilot + PILOT_ENDURANCE) & 0x7F);
    U16(rival + RIVAL_ABILITIES) = (U16(rival + RIVAL_ABILITIES) & 0xC000) | (U16(pilot + PILOT_ABILITIES) & 0x3FFF);
    U32(rival + RIVAL_MONEY) = U32(pilot + PILOT_MONEY);
    U16(rival + RIVAL_RANK) = U16(pilot + PILOT_RANK);
    U16(rival + RIVAL_WINS) = U16(pilot + PILOT_WINS);
    U16(rival + RIVAL_LOSSES) = U16(pilot + PILOT_LOSSES);
    U16(rival + RIVAL_SKILL) = U16(pilot + PILOT_SKILL);
    U16(rival + RIVAL_BLOCKS) = U16(pilot + PILOT_BLOCKS);
    gmemcpy(rival + RIVAL_COLORS, pilot + PILOT_COLORS, 3);
    U32(rival + RIVAL_PRIZE) = U32(pilot + PILOT_PRIZE);
    if (I8(rival + RIVAL_MODEL) != -1) return;
    uint32_t model;
    do {
        ICOUNT(18);
        model = random_below(11);
        if (!U8(g_melee_extra)) model = random_below(3);
    } while (!robot_has_file(model) || I32(rival + RIVAL_MONEY) < I32(g_robot_prices + model * 4));
    U8(rival + RIVAL_MODEL) = (uint8_t)model;
    U32(rival + RIVAL_MONEY) -= U32(g_robot_prices + model * 4);
}

/* Move to rival `number` in the open tournament file. */
static void seek_rival(uint32_t fd, uint32_t number) {
    gptr at = stack_alloc(4);
    call_guest(w_lseek, fd, FILE_POSITIONS + number * 4, 0, 0);
    call_guest(w_read, fd, at, 4, 0);
    call_guest(w_lseek, fd, U32(at), 0, 0);
    stack_free(4);
}

/* Load a rival with all it has, from the file of the first pilot's tournament, into the record `pilot`. Returns 0,
   or -1 without the file. */
int32_t opponent_load(gptr rival, gptr pilot) {
    ICOUNT(90);
    int32_t fd = (int16_t)call_guest_cdecl(w_sopen, 2, U32(g_pilot1) + PILOT_TOURNAMENT_FILE, 0x200);
    robot_free(pilot);
    if (fd == -1) return -1;
    seek_rival((uint32_t)fd, U16(rival + RIVAL_NUMBER));
    robot_load(pilot, (uint32_t)fd);
    pilot_from_rival(rival, pilot);
    pilot_load_photo(pilot + PILOT_PHOTO);
    pilot_take_pronouns(pilot);
    call_guest(w_close, (uint32_t)fd, 0, 0, 0);
    return 0;
}

/* Give a pilot's rivals the ranks 1, 2, ... without the pilot's own. */
void pilot_rank_rivals(gptr pilot) {
    U8(pilot + PILOT_FLAGS) &= 0xF9;
    U8(pilot + PILOT_SECRETS) &= 0xFE;
    if (!U32(pilot + PILOT_RIVALS)) return;
    ICOUNT(23);
    uint32_t number = 1;
    if (I16(pilot + PILOT_RIVAL_COUNT) <= 0) return;
    for (int16_t i = 0;; i++) {
        ICOUNT(21);
        if ((int32_t)(int16_t)number == U8(pilot + PILOT_RANK)) number++;
        U8(RIVAL(pilot, i) + RIVAL_RANK) = (uint8_t)number;
        number++;
        if ((int16_t)(i + 1) >= I16(pilot + PILOT_RIVAL_COUNT)) return;
    }
}

/* ---- money ------------------------------------------------------------------------------------------- */

/* Worth of a rival's training and robot upgrades, and a fiftieth of its prize. */
static uint32_t levels_value(gptr rival) {
    static const uint8_t worth[UPGRADES] = {8, 8, 8, 8, 14, 10};
    gptr pilot = rival_levels(rival);
    uint32_t v = 2 * pilot_power(pilot) + 2 * pilot_endurance(pilot) + 2 * pilot_agility(pilot);
    for (int u = 0; u < UPGRADES; u++) v += worth[u] * upgrade_level(pilot, u);
    return U32(rival + RIVAL_PRIZE) / 50 + v;
}

uint32_t rival_value(gptr rival) {
    ICOUNT(72);
    return levels_value(rival);
}

/* The same and half of how good the computer is with it: how likely it is to win. */
uint32_t rival_strength(gptr rival) {
    ICOUNT(89);
    return levels_value(rival) + (uint32_t)(I16(rival + RIVAL_SKILL) / 2) + (uint32_t)(I16(rival + RIVAL_BLOCKS) / 2);
}

/* Sell the last level of a pilot's dearest upgrade, for the prices in g_upgrade_costs. Returns what it was, in
   g_text_buffer, or 0 if there is nothing to sell. */
static gptr sell_dearest(gptr pilot) {
    static const uint8_t order[UPGRADES] = {ARM_SPEED, LEG_SPEED, ARM_POWER, LEG_POWER, STUN_RESISTANCE, ARMOR};
    int dearest = -1;
    int32_t price = 0;
    ICOUNT(36);
    for (int k = 0; k < UPGRADES; k++) {
        int u = order[k];
        if (price < upgrade_cost(u) && upgrade_level(pilot, u)) dearest = u, price = upgrade_cost(u);
    }
    if (dearest < 0) return 0;
    ICOUNT(110);
    U32(pilot + PILOT_MONEY) += (uint32_t)price;
    call_guest_cdecl(w_sprintf, 3, g_text_buffer, lang_string(0x1EC), upgrade_level(pilot, dearest) + 1);
    gstrcpy(g_text_buffer + (uint32_t)strlen(gstr(g_text_buffer)), 0x80C8C /* " " */);
    gptr part = upgrades[dearest].part ? upgrade_part(dearest) : 0, label = lang_string(upgrades[dearest].label);
    gptr end = g_text_buffer + (uint32_t)strlen(gstr(g_text_buffer));
    call_guest_cdecl(w_sprintf, upgrades[dearest].part ? 3 : 2, end, label, part);
    U8(g_text_buffer + (uint32_t)strlen(gstr(g_text_buffer)) - 1) = 0;          /* the colon */
    upgrade_set(pilot, dearest, upgrade_level(pilot, dearest) - 1);
    return g_text_buffer;
}

gptr pilot_sell_upgrade(gptr pilot) {
    ICOUNT(18);
    U8(g_lab_buying) = 0;
    pilot_update_prices(pilot);
    robot_load_limits(pilot_model(pilot));
    return sell_dearest(pilot);
}

/* A rival spends its money: perhaps on an upgrade of each kind and on training. One in debt sells an upgrade. */
void rival_spend(gptr rival) {
    enum { HIGHEST = 25 };
    static const struct { uint8_t upgrade, chance; } wanted[UPGRADES] = {        /* one time in `chance` */
        {ARM_SPEED, 6}, {LEG_SPEED, 6}, {ARM_POWER, 6}, {LEG_POWER, 6}, {ARMOR, 10}, {STUN_RESISTANCE, 8},
    };
    gptr levels = rival_levels(rival);
    ICOUNT(85 + 9 * (UPGRADES + ABILITIES));
    robot_load_limits(I8(rival + RIVAL_MODEL));
    pilot_from_rival(rival, g_lab_robot);
    U8(g_lab_buying) = 1;
    pilot_update_prices(g_lab_robot);
    for (int k = 0; k < UPGRADES; k++) {
        int u = wanted[k].upgrade;
        if (upgrade_level(levels, u) >= upgrade_limit(u)) continue;
        ICOUNT(7);
        if (random_below(wanted[k].chance) || upgrade_cost(u) >= I32(rival + RIVAL_MONEY)) continue;
        ICOUNT(16);
        upgrade_set(levels, u, upgrade_level(levels, u) + 1);
        I32(rival + RIVAL_MONEY) -= upgrade_cost(u);
    }
    for (int a = 0; a < ABILITIES; a++) {
        if (ability(levels, a) >= HIGHEST) continue;
        ICOUNT(17);
        if (random_below(3)) continue;
        int32_t price = training_price(ability(levels, a));
        if (price >= I32(rival + RIVAL_MONEY)) continue;
        ICOUNT(15);
        I32(rival + RIVAL_MONEY) -= price;
        ability_set(levels, a, ability(levels, a) + 1);
    }
    if (I32(rival + RIVAL_MONEY) >= 0) return;
    ICOUNT(74);
    pilot_from_rival(rival, g_lab_robot);
    U8(g_lab_buying) = 0;
    pilot_update_prices(g_lab_robot);
    robot_load_limits(pilot_model(g_lab_robot));
    sell_dearest(g_lab_robot);
    rival_from_pilot(rival, g_lab_robot);
}

/* ---- the tournament ------------------------------------------------------------------------------------ */

static uint8_t flags_of(gptr rival) { return U8(rival + RIVAL_FLAGS); }
static void earn(gptr rival, float sum) {
    gptr money = rival + RIVAL_MONEY;
    I32(money) = flt_to_int(flt_add(flt_from_int(I32(money)), sum));
}
static void pay(gptr rival, uint32_t value) {
    gptr money = rival + RIVAL_MONEY;
    I32(money) = flt_to_int(flt_sub(flt_from_int(I32(money)), flt_mul(flt_from_int((int32_t)value), 0.6f)));
}

/* A rival challenges the one above it. The winner gets a prize, the loser pays for the repair, and a challenger who
   wins takes the other's place. */
static void rivals_fight(gptr pilot, gptr challenger, gptr above) {
    ICOUNT(60);
    int32_t strength1 = (int32_t)rival_strength(challenger), strength2 = (int32_t)rival_strength(above);
    U8(challenger + RIVAL_FLAGS) |= RIVAL_FOUGHT;
    U8(above + RIVAL_FLAGS) |= RIVAL_FOUGHT;
    double d1 = dbl_from_int(strength1), base1 = dbl_mul(d1, 1.7);
    int32_t luck1 = (int32_t)random_below((uint32_t)dbl_to_int(dbl_mul(d1, 1.5)));
    int16_t score1 = (int16_t)dbl_to_int(dbl_add(base1, dbl_from_int(luck1)));
    double d2 = dbl_from_int(strength2), base2 = dbl_mul(d2, 1.2);
    int32_t luck2 = (int32_t)random_below((uint32_t)dbl_to_int(dbl_mul(d2, 1.3)));
    int16_t score2 = (int16_t)dbl_to_int(dbl_add(base2, dbl_from_int(luck2)));

    bool wins = (score2 < score1 || !random_below(10)) && flags_of(above) & RIVAL_CLIMBS;
    gptr winner = wins ? challenger : above, loser = wins ? above : challenger;
    ICOUNT(wins ? 69 : 43);
    uint32_t value = rival_value(loser), prize = value * 6 + U32(loser + RIVAL_PRIZE);
    if (wins) {
        double factor = dbl_call(w_sqrt, dbl_bits(dbl_from_flt(FLT(pilot + PILOT_PRIZES))), 0);
        earn(winner, flt_mul(flt_from_dbl(dbl_mul(dbl_from_uint(prize), factor)), 0.6f));
    } else {
        earn(winner, flt_mul(flt_from_uint(prize), 0.6f));
    }
    pay(loser, value);
    U16(winner + RIVAL_WINS)++;
    U16(loser + RIVAL_LOSSES)++;
    if (wins) {
        uint8_t t[RIVAL_SIZE];
        memcpy(t, mem + challenger, RIVAL_SIZE);
        gmemcpy(challenger, above, RIVAL_SIZE);
        memcpy(mem + above, t, RIVAL_SIZE);
    }
    rival_spend(challenger);
    rival_spend(above);
}

/* Perhaps make the computer a little better with a rival, the more likely the worse it is. `chance` is in percent. */
static void perhaps_improve(gptr skill, int32_t chance) {
    ICOUNT(14);
    if ((int32_t)random_below(100) >= chance) return;
    int32_t now = I16(skill);
    if ((int32_t)random_below(400) > now || !random_below(50)) U16(skill)++;
}

/* A round of the tournament without the player: from the lowest rank up, rivals fight for the next rank, and all of
   them may get better. With `fought`, the player has just fought the one above, who fights nobody else. */
void tournament_round(gptr pilot, uint32_t fought_arg) {
    uint8_t fought = (uint8_t)fought_arg;
    ICOUNT(60);
    int32_t chance = 27;
    if (pilot_difficulty(pilot) == 0) chance = 4;
    if (pilot_difficulty(pilot) == 1) chance /= 4;
    if (pilot_difficulty(pilot) == 2) chance /= 2;
    chance = flt_to_int(flt_mul(flt_from_int(chance), FLT(pilot + PILOT_PRIZES)));

    for (int16_t i = 0; i < I16(pilot + PILOT_RANKED); i++) {
        ICOUNT(18);
        U8(RIVAL(pilot, i) + RIVAL_FLAGS) &= (uint8_t)~RIVAL_FOUGHT;
        if (i == U8(pilot + PILOT_RANK) - 2 && fought) U8(RIVAL(pilot, i) + RIVAL_FLAGS) |= RIVAL_FOUGHT;
    }
    for (int16_t i = (int16_t)(U16(pilot + PILOT_RANKED) - 1); i > 0; i--) {
        gptr rival = RIVAL(pilot, i), above = RIVAL(pilot, i - 1);
        ICOUNT(24);
        if ((int32_t)random_below(100) >= 65) continue;
        if ((flags_of(rival) & (RIVAL_CLIMBS | RIVAL_FOUGHT)) == RIVAL_CLIMBS && !(flags_of(above) & RIVAL_FOUGHT))
            rivals_fight(pilot, rival, above);
        if (!(flags_of(above) & (RIVAL_CLIMBS | RIVAL_FOUGHT)) && !random_below(5)) U16(above + RIVAL_LOSSES)++;
    }
    for (int16_t i = 0; i < I16(pilot + PILOT_RIVAL_COUNT); i++) {
        gptr rival = RIVAL(pilot, i), highest = g_rival_skill_limits + pilot_difficulty(pilot) * 8;
        ICOUNT(50);
        perhaps_improve(rival + RIVAL_SKILL, chance);
        perhaps_improve(rival + RIVAL_BLOCKS, chance);
        if (i >= I16(pilot + PILOT_RANKED)) {            /* hidden ones don't fight, but don't stay behind */
            U32(rival + RIVAL_MONEY) += 800;
            rival_spend(rival);
        }
        U8(rival + RIVAL_RANK) = (uint8_t)(i + 1);
        if (I16(rival + RIVAL_SKILL) > I32(highest)) U16(rival + RIVAL_SKILL) = U16(highest);
        if (I16(rival + RIVAL_BLOCKS) > I32(highest + 4)) U16(rival + RIVAL_BLOCKS) = U16(highest + 4);
    }
}

/* How good the computer is with a rival, at the tournament's difficulty. */
static void adjust_skill(gptr skill, uint32_t difficulty) {
    int32_t s = I16(skill), least = 10;
    switch (difficulty) {
    case 0: s = s / 4; break;
    case 1: s = s * 2 / 3, least = 20; break;
    case 2: s = s * 3 / 2, least = 35; break;
    case 3: s = s * 2 + 10, least = 65; break;
    }
    I16(skill) = (int16_t)((int16_t)s < least ? least : (int16_t)s);
}

/* Enter the tournament whose file the pilot's record names, at the lowest rank: load its rivals and let them play it
   for a while. The more the pilot has, compared with what others start with, the longer they play and the more money
   each of them gets. */
void tournament_enter(gptr pilot) {
    enum { STARTING_MONEY = 500, WARM_UP = 60, MOST_MONEY = 10000 };
    loading_begin();
    ICOUNT(260);
    gptr record = stack_alloc(0x1AC);
    robot_reset(record);
    if (U32(pilot + PILOT_RIVALS)) call_guest(w_free, U32(pilot + PILOT_RIVALS), 0, 0, 0);
    U8(g_lab_buying) = 1;
    U32(pilot + PILOT_RIVALS) = 0;
    pilot_update_prices(pilot);
    int32_t cheapest = (int32_t)(U32(g_robot_prices) * 85) / 100;
    int32_t worth = (int32_t)(U32(pilot + PILOT_ROBOT_WORTH) + U32(pilot + PILOT_MONEY) - (uint32_t)cheapest - STARTING_MONEY);

    gptr name = pilot + PILOT_TOURNAMENT_FILE;
    uint32_t fd = (uint32_t)(int16_t)call_guest_cdecl(w_sopen, 2, name, 0x200);
    if (fd == 0xFFFFFFFF) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0xA8), name);
        fatal_error(g_message_buffer, 0x101, 0x80C74 /* "mechlab.cpp" */);
    }
    call_guest(w_read, fd, pilot + PILOT_RIVAL_COUNT, 2, 0);
    call_guest(w_lseek, fd, FILE_PRIZES, 0, 0);
    call_guest(w_read, fd, pilot + PILOT_PRIZES, 4, 0);
    call_guest(w_lseek, fd, FILE_USUAL_WORTH, 0, 0);
    call_guest(w_read, fd, g_tournament_usual_worth, 4, 0);
    U8(pilot + PILOT_RANK) = (uint8_t)(U16(pilot + PILOT_RIVAL_COUNT) + 1);
    U16(pilot + PILOT_RANKED) = U16(pilot + PILOT_RIVAL_COUNT);
    U32(pilot + PILOT_RIVALS) = mem_alloc((uint32_t)(I16(pilot + PILOT_RIVAL_COUNT) * RIVAL_SIZE));
    if (!U32(pilot + PILOT_RIVALS)) fatal_message(0xA7, 0x10F, 0x80C80 /* "mechlab.cpp" */);

    call_guest(w_lseek, fd, FILE_RIVALS, 0, 0);
    for (int16_t i = 0; i < I16(pilot + PILOT_RIVAL_COUNT); i++) {
        gptr rival = RIVAL(pilot, i);
        ICOUNT(110);
        seek_rival(fd, (uint32_t)(int32_t)i);
        robot_load(record, fd);
        gmemset(rival, 0, RIVAL_SIZE);
        rival_from_pilot(rival, record);
        U32(rival + RIVAL_MONEY) += (uint32_t)(worth / 2);
        U16(rival + RIVAL_NUMBER) = (uint16_t)i;
        if (flags_of(rival) & RIVAL_HIDDEN) {            /* they are the last ones in the file */
            U8(pilot + PILOT_RANK)--;
            U16(pilot + PILOT_RANKED)--;
        }
        adjust_skill(rival + RIVAL_SKILL, pilot_difficulty(pilot));
        adjust_skill(rival + RIVAL_BLOCKS, pilot_difficulty(pilot));
    }
    /* The original leaves the file open and runs out of handles after about 13 tournaments. */
    if (!selftest_active) call_guest(w_close, fd, 0, 0, 0);
    pilot_rank_rivals(pilot);

    int32_t rounds = flt_to_int(flt_div(flt_from_int((int32_t)((uint32_t)worth - U32(g_tournament_usual_worth)) / 320), 0.6f));
    if (rounds > 1500) rounds = 1500;
    if (rounds < 0) rounds = 0;
    for (int16_t i = 0; i < rounds; i++) tournament_round(pilot, 0);
    for (int32_t i = 0; i < WARM_UP; i++)
        for (int16_t k = 0; k < I16(pilot + PILOT_RIVAL_COUNT); k++) rival_spend(RIVAL(pilot, k));
    for (int16_t i = 0; i < I16(pilot + PILOT_RIVAL_COUNT); i++) {
        gptr money = RIVAL(pilot, i) + RIVAL_MONEY;
        ICOUNT(14);
        if (I32(money) < 0) I32(money) = 0;
        if (I32(money) > MOST_MONEY) I32(money) = MOST_MONEY;
    }
    double ranked = dbl_mul(dbl_from_int(I16(pilot + PILOT_RANKED) + 10), 0.5);
    FLT(pilot + PILOT_BONUS) = flt_from_dbl(dbl_add(ranked, dbl_from_int(rounds / 15)));
    robot_clear(record);
    stack_free(0x1AC);
    loading_end();
}
