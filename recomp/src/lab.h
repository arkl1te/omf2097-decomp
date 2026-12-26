/* Shared by the files about the mech lab and its tournaments. */
#pragma once
#include "har.h"

/* The robot upgrades, in the order of g_upgrade_costs. */
enum { ARM_SPEED, ARM_POWER, LEG_SPEED, LEG_POWER, ARMOR, STUN_RESISTANCE, UPGRADES };
extern const struct upgrade {
    uint8_t field, shift;       /* its level: 5 bits of a pilot's record */
    uint8_t weight;             /* in the price */
    uint8_t limit;              /* where the highest level is in g_robot_limits */
    uint8_t part;               /* and the word for what it is part of (arm or leg), 0 = none */
    uint8_t entry;              /* in the menu for buying and selling */
    uint16_t label;             /* text with its name and a colon */
} upgrades[UPGRADES];

static inline uint32_t upgrade_level(gptr pilot, int u) { return U16(pilot + upgrades[u].field) >> upgrades[u].shift & 0x1F; }
static inline void upgrade_set(gptr pilot, int u, uint32_t level) {
    uint32_t mask = 0x1Fu << upgrades[u].shift;
    U16(pilot + upgrades[u].field) = (uint16_t)((U16(pilot + upgrades[u].field) & ~mask) | (level << upgrades[u].shift & mask));
}
static inline uint32_t upgrade_limit(int u) { return U8(g_robot_limits + upgrades[u].limit); }
static inline int32_t upgrade_cost(int u) { return I32(g_upgrade_costs + 4 * (uint32_t)u); }
gptr upgrade_part(int u);                               /* mechlab.c: its word */

#define HIGHEST_ABILITY 24      /* that a player can train to */
/* What the next level of an ability costs. */
static inline int32_t training_price(uint32_t level) { return U16(g_training_prices + 2 * level) * 10; }

static inline int32_t pilot_model(gptr pilot) { return I8(pilot + PILOT_MODEL); }
static inline uint32_t pilot_difficulty(gptr pilot) { return U16(pilot + PILOT_DIFFICULTY) >> 11 & 7; }

/* A rival in a tournament (0x44 bytes, in PILOT_RIVALS with the best first). It has what a tournament changes in a
   pilot; the rest is in the tournament's file. */
#define RIVAL_SIZE 0x44
#define RIVAL(pilot, i) (U32((pilot) + PILOT_RIVALS) + (uint32_t)(i) * RIVAL_SIZE)
#define RIVAL_WINS 0x12         /* uint16 */
#define RIVAL_LOSSES 0x14       /* uint16 */
#define RIVAL_RANK 0x16         /* uint8 */
#define RIVAL_MODEL 0x17        /* int8: robot, -1 = buys one */
#define RIVAL_UPGRADES 0x18     /* as PILOT_UPGRADES, */
#define RIVAL_ABILITIES 0x1C    /* PILOT_ABILITIES */
#define RIVAL_ENDURANCE 0x1E    /* and PILOT_ENDURANCE */
#define RIVAL_PRIZE 0x20        /* uint32: what beating it brings, besides its worth */
#define RIVAL_PHOTO 0x24        /* uint8: number */
#define RIVAL_SKILL 0x26        /* int16, as PILOT_SKILL */
#define RIVAL_BLOCKS 0x28       /* int16 */
#define RIVAL_MONEY 0x2C        /* int32 */
#define RIVAL_COLORS 0x30       /* uint8 [3] */
#define RIVAL_NUMBER 0x34       /* uint16: which one it is in the file */
#define RIVAL_FLAGS 0x36        /* uint8, see below */
enum {
    RIVAL_FOUGHT = 1,           /* has had its fight of this round */
    RIVAL_CLIMBS = 2,           /* fights the others for a better rank; those without it keep theirs */
    RIVAL_HIDDEN = 4,           /* a hidden opponent: not in the ranking, comes when its conditions are met */
    RIVAL_MET = 8,              /* and has done so */
};
/* A rival's upgrades and abilities are laid out as a pilot's, for the functions that take one. */
static inline gptr rival_levels(gptr rival) { return rival + RIVAL_UPGRADES - PILOT_UPGRADES; }

/* The lab's screens, in g_mechlab_screen: which menu the panel at the bottom shows. */
enum { SCREEN_ROBOT = 0, SCREEN_TRAINING = 1, SCREEN_MAIN = 2, SCREEN_QUESTION = 3, SCREEN_SCROLL = 4, SCREEN_DIFFICULTY = 6,
       SCREEN_TRADE = 100, SCREEN_PAINT = 101, SCREEN_SWATCHES = 102, SCREEN_MANAGE = 103 /* these three aren't in the original */ };

enum { ARENA = 1, TRAINING, BUY, SELL, LOAD, NEW, DELETE, SIMULATOR, QUIT, NEW_TOURNAMENT };      /* the main menu */
/* DELETE is called MANAGE there, unlike in the original, and opens a menu. Its entries look like some of the main menu, moved. */
enum { MANAGE_RENAME = 1, MANAGE_DELETE, MANAGE_DONE, MANAGE_ENTRIES = MANAGE_DONE };
extern const struct manage_entry { uint8_t like; int8_t dx, dy; } manage_entries[MANAGE_ENTRIES + 1];     /* mechlab.c */
#define ENTRY I16(g_lab_entry)                          /* of the menu, from 1 */
#define PLACES 16                                       /* in g_lab_places */
#define PLACES_SIZE (PLACES * 4)

/* What the buttons of its screen file are: the pictures of the panels and of what is in them, and the cursor. */
enum { PANELS = 1, ENTRIES_DIFFICULTY = 2, ENTRIES_ROBOT = 3, KITS = 5, ENTRIES_QUESTION = 6, ENTRIES_SCROLL = 7,
       ENTRIES_MAIN = 8, ENTRIES_TRAINING = 9, OFFERS = 13, BACKGROUNDS = 14, ROBOTS = 15 /* .. 25 */, LAB_CURSOR = 29 };
enum { PANEL_TYPING = 5 };                              /* the other pictures of PANELS go with the screen's number */
enum { CURSOR_PRESSED = 3, CURSOR_CHOOSES = 7 };        /* frames of the cursor */
#define LAB_SPRITE(button, n) (BUTTON(U32(g_buttons), button) + BTN_SPRITES + (uint32_t)(n) * 0x10)

/* Buying several levels of an ability or of an upgrade at once, which the original can't. */
extern struct purchase {
    bool choosing;              /* how many, and the gauge shows them */
    bool asking;                /* whether to pay for them */
    bool upgrade;               /* else training */
    int which;                  /* of the upgrades or abilities */
    int count, most;            /* chosen, and what the money and the robot or pilot allow */
} purchase;
#define PURCHASE_COLOR 0xF8                             /* on the gauge, pulses */
int purchase_level(gptr pilot);                         /* lab.c: the present one */
int32_t purchase_price(gptr pilot, int count);
struct gauge { int32_t x, y, cell, cells; };            /* its place, the width of a cell, and how many it has */
struct gauge purchase_gauge(void);                      /* labdraw.c */
int32_t upgrade_price(gptr pilot, int u, uint32_t level);               /* mechlab.c */

gptr tournament_name(int32_t i);                                        /* lab.c */
#define TOURNAMENT_NAME(i) tournament_name(i)                           /* of its file, without .TRN */
#define SAVED_NAME_SIZE 14                                               /* in g_saved_pilot_names */

/* labdraw.c */
void lab_wipe_out(void);
void lab_wipe_in(void);
int32_t lab_opponent_at(int32_t selected, int32_t x, int32_t y);
/* mechlab.c */
void lab_select_robot(int32_t model, uint16_t frame);
void pilot_take_pronouns(gptr pilot);
/* lab.c */
void saved_pilots_open(int32_t line, gptr file);
void saved_pilots_close(void);
gptr saved_pilot_name(int16_t number);
void photos_of_rivals(gptr pilot);
/* paint.c: colours for sale, for the first pilot. Only call it with FIXED, as the original has none. */
#define PAINT 12                                        /* its entry in the BUY menu, */
#define PAINT_DISTANCE 265                              /* to the right of DONE */
#define PAINT_SELECTED 0xF8                             /* colour behind the selected photo */
void paint_start(gptr pilot);
void paint_read(gptr pilot, int32_t fd);
void paint_write(gptr pilot, int32_t fd);
void paint_note_win(gptr pilot, gptr rival);
uint8_t paint_tournaments_won(const uint8_t *file, uint32_t size);
void paint_make_offers(gptr pilot);
void paint_swatches_begin(gptr pilot, uint32_t which);
void paint_swatches_end(gptr pilot, bool keep);
void paint_show_swatches(gptr pilot, bool shown);
bool paint_swatches_select(gptr pilot, int n);
bool paint_swatches_move(gptr pilot, int columns, int rows);
bool paint_swatches_scroll(gptr pilot, int steps);
int paint_swatch_at(int32_t x, int32_t y);
int32_t paint_swatch_x(void);
void paint_draw_swatches(void);
int paint_swatch_button(void);
void paint_swatch_info(char *text, uint32_t size);
int paint_offers(gptr pilot);
const char *paint_offer_name(gptr pilot, int n);
int paint_offer_level(gptr pilot, int n);
int32_t paint_price(gptr pilot, int n);
bool paint_can_pay(gptr pilot, int n);
void paint_buy(gptr pilot, int n);
bool paint_has_button(void);
void paint_draw_button(void);
void paint_draw_label(void);
void paint_draw_details(gptr pilot);
void paint_draw_offers(gptr pilot);
void paint_info(gptr pilot, char *text, uint32_t size);
void paint_menu_begin(gptr pilot);
void paint_menu_end(void);
void paint_fade_photos(int32_t level);
void paint_photos_gone(void);
void paint_preview(gptr pilot, int n);
/* The middle of offer `n` of `count` in the menu. */
static inline int32_t paint_offer_x(int n, int count) { return 0xA0 - count * 29 + n * 58 + 29; }
/* labfight.c */
void lab_simulator(void);
void lab_tournament_fight(void);
