/* mechlab.cpp, continued - the fights that start in the mech lab, rewritten from the recompiled code: those of the
 * tournament and those in the simulator, which don't count. */
#include "endings.h"
#include "icepit.h"
#include "float.h"
#include "lab.h"

/* Out of the lab and back. */
static void leave_lab(uint16_t screen) {
    uint16_t before = U16(g_mechlab_screen);
    U16(g_mechlab_screen) = screen;
    mechlab_fade_out();
    U16(g_mechlab_screen) = before;
}

static void come_back(void) {
    ICOUNT(18);
    mechlab_start();
    U8(g_lab_colors_new) = 0;
    lab_frame(0);
    lab_show_pilot(U32(g_pilot1));
    mechlab_present();
    screen_present_all();
    palette_fade_in(g_screen);
}

/* The arena a pilot always fights in, or a random one; the shareware version has only the Power Plant. */
static void choose_arena(void) {
    enum { POWER_PLANT = 2 };
    uint32_t own = U16(U32(g_pilot2) + PILOT_DIFFICULTY) >> 1 & 0x3F;
    ICOUNT(12);
    U8(g_arena) = (uint8_t)(own ? own - 1 : random_below(ARENA_COUNT));
    if (!U8(g_melee_extra)) U8(g_arena) = POWER_PLANT;
}

/* The colours that the last fade in the lab has left out. */
static void keep_colors(void) { gmemcpy(g_robot_palette + 64 * 3, g_palette_faded + 64 * 3, 34 * 3); }

/* A fight that doesn't count, against a pilot of the tournament or one saved in a file. */
void lab_simulator(void) {
    gptr pilot = U32(g_pilot1);
    ICOUNT(120);
    mechlab_press_button(ENTRIES_MAIN, SIMULATOR - 1);
    wait_key_release(U32(g_controls));
    U32(g_points) = U32(g_points + 4) = 0;
    list_saved_pilots();
    if (U16(g_saved_pilots)) saved_pilots_open(0x169E, 0x80CE8 /* "mechlab.cpp" */);
    photos_of_rivals(pilot);
    call_guest_cdecl(w_sprintf, 2, g_message_buffer, lang_string(0xE4));
    U8(g_lab_panel_stays) = 1;
    U16(g_lab_scroll_start) = (uint16_t)(U8(U32(g_pilot1) + PILOT_RANK) - 2);
    if (I16(g_lab_scroll_start) == -1) U16(g_lab_scroll_start) = 1;
    int16_t chosen = lab_scroll(0x48C40 /* choose_opponent */);
    if (chosen == -1) {
        mechlab_draw_panel();
        mechlab_panel_fade_in();
        U8(g_mechlab_busy + 1) = 0;
        lab_show_pilot(U32(g_pilot1));
    } else {
        int32_t ranked = I16(U32(g_pilot1) + PILOT_RANKED);
        ICOUNT(60);
        if (chosen <= ranked) {
            int32_t place = chosen - (chosen >= U8(U32(g_pilot1) + PILOT_RANK));        /* the player isn't in the list */
            opponent_load(RIVAL(pilot, place), U32(g_pilot2));
            pilot_load_photo(U32(g_pilot2) + PILOT_PHOTO);
            U16(g_player2_input) = INPUT_COMPUTER;
        } else {
            U8(g_pilot_keep_photos) = 1;
            pilot_load(U32(g_pilot2), saved_pilot_name((int16_t)(chosen - ranked - 1)));
            U16(g_player2_input) = U16(g_player2_input_kept);
        }
        choose_arena();
        pilot_save(U32(g_pilot1));
        photo_draw(0, 0, -1, 0);
        keep_colors();
        leave_lab(SCREEN_SCROLL);
        U8(g_simulation) = 1;
        vs_show(1);
        if (!U8(g_fight_left)) fight_run(2);
        palette_fade_out(g_screen);
        pilot_restore_rivals(U32(g_pilot1));
        U8(g_mechlab_busy + 1) = 0;
        come_back();
    }
    saved_pilots_close();
    wait_key_release(U32(g_controls));
    U8(g_mechlab_busy + 1) = 0;
    U8(g_lab_cant_select) = 0;
    U16(g_lab_last_main) = 0;
}

/* ---- hidden opponents ---------------------------------------------------------------------------------------- */

/* When a hidden opponent comes, after a fight that the player has won; 0 = it doesn't matter. */
#define COMES_SECRETS 0xB2      /* uint16, PILOT_SECRETS: bit 3 it comes only once; bits 4..10 wins in percent of the losses */
#define COMES_RANK 0xB4         /* uint8: exact rank of the one just beaten, */
#define COMES_RANK_MAX 0xB5     /* uint8: or the lowest one */
#define COMES_MODEL 0xB6        /* uint16, bits 0..4: the player's robot; bits 5..9 the arena */
#define COMES_AFTER 0xB8        /* uint8: number of the one just beaten, and 1 */
#define COMES_DIFFICULTY 0xB9   /* uint8, bits 0..3: of the tournament, at least */
#define COMES_HEALTH 0xBA       /* uint16, bits 0..6: left, in percent; bits 7..13: attacks that hit, in percent */
#define COMES_DAMAGE 0xBC       /* uint16, bits 0..6: of an average hit; bit 7: after scrapping, bit 8: after destroying a robot */

enum { NOT_FINISHED, SCRAPPED, DESTROYED };

/* Whether `part` is less than `percent` percent of `whole`. Of nothing it never is. The original divides, at `at`, and ends
   the game then. */
static bool below(int32_t part, int32_t whole, uint32_t percent, uint32_t at) {
    if (!whole && !FIXED) divide_error(at);
    return part * 100 < (int32_t)percent * whole;
}

/* Does the hidden opponent `o` come now, after the fight against the rival with this rank and number? The wins of a player
   who has never lost are always enough; one who has made no attacks isn't accurate. */
static bool comes_now(gptr player, gptr o, int32_t rank, int32_t number, uint32_t finish) {
    uint32_t after = U16(o + COMES_AFTER), wins = U16(o + COMES_SECRETS) >> 4 & 0x7F, model = U16(o + COMES_MODEL) & 0x1F;
    uint32_t arena = U16(o + COMES_MODEL) >> 5 & 0x1F;
    uint32_t health = U16(o + COMES_HEALTH) & 0x7F, hits = U16(o + COMES_HEALTH) >> 7 & 0x7F;
    uint32_t damage = U16(o + COMES_DAMAGE) & 0x7F;
    ICOUNT(100);
    if ((after >> 8 & 0xF) > pilot_difficulty(player)) return false;
    if (U8(o + COMES_RANK_MAX) && U8(o + COMES_RANK_MAX) < rank) return false;
    if (U8(o + COMES_RANK) && U8(o + COMES_RANK) != rank) return false;
    if (wins && below(U16(player + PILOT_WINS), U16(player + PILOT_LOSSES), wins, 0x417A0)) return false;
    if (model && pilot_model(player) != (int32_t)model) return false;
    if (after & 0xFF && (int32_t)(after & 0xFF) - 1 != number) return false;
    if (arena && U8(g_arena) != (FIXED ? arena : model)) return false;
    if (health && below(I16(player + PILOT_HEALTH), I16(player + PILOT_HEALTH_MAX), health, 0x4188B)) return false;
    uint32_t hits_made = U16(player + PILOT_HITS) & 0x1FF, attacks = U16(player + PILOT_ATTACKS) & 0xFFF;
    if (hits && (below((int32_t)hits_made, (int32_t)attacks, hits, 0x418E4) || !attacks)) return false;
    if (damage) {
        float average = flt_div(flt_from_uint(U16(player + PILOT_DAMAGE_DONE) & 0xFFF), flt_from_uint(hits_made));
        if ((int32_t)call_guest(w_float_cmp, flt_bits(average), flt_bits(flt_from_uint(damage)), 0, 0) < 0) return false;
    }
    if (U16(o + COMES_DAMAGE) & 0x80 && finish < SCRAPPED) return false;
    if (U16(o + COMES_DAMAGE) & 0x100 && finish < DESTROYED) return false;
    return true;
}

/* ---- the tournament -------------------------------------------------------------------------------------------- */

static void count_win(gptr pilot) { U16(pilot + PILOT_WINS)++; }
static void count_loss(gptr pilot) { U16(pilot + PILOT_LOSSES)++; }

/* Note the result of a fight against the rival in `place` of the ranking. Winning brings the player a place up, and to
   the end of the tournament from the second one; losing brings a place down. */
static void rank_result(gptr pilot, gptr rival, bool won) {
    gptr player = U32(g_pilot1);
    ICOUNT(35);
    if (won) {
        U8(pilot + PILOT_RANK)--;
        if (U8(pilot + PILOT_RANK) == 1) {
            endings_unlock_tournament(U32(g_pilot1));
            tournament_ending_show();
            if (!U8(g_melee_extra)) U8(g_order_wanted) = 1;
        }
        count_win(U32(g_pilot1));
    } else {
        if (U8(player + PILOT_RANK) <= I16(player + PILOT_RANKED)) U8(player + PILOT_RANK)++;
        count_loss(player);
        U16(rival + RIVAL_WINS)++;
    }
}

/* The same for a hidden opponent. Destroying its robot brings the enhancement of the player's model that it had. */
static void hidden_result(gptr rival, bool won) {
    enum { ONLY_ONCE = 8 };
    gptr player = U32(g_pilot1), o = U32(g_pilot2);
    ICOUNT(35);
    if (won) count_win(player);
    else count_loss(player);
    if (won || U8(o + PILOT_SECRETS) & ONLY_ONCE) U8(rival + RIVAL_FLAGS) |= RIVAL_MET;
    if (!(U8(o + PILOT_FLAGS) & 4)) return;
    uint32_t model = (uint32_t)pilot_model(player);
    if (U8(o + PILOT_ENHANCED + model) > U8(player + PILOT_ENHANCED + model)) {
        U8(player + PILOT_ENHANCED + model) = U8(o + PILOT_ENHANCED + model);
        U8(player + PILOT_SECRETS) |= 1;
    }
}

/* Look for a hidden opponent who comes now, and load it as the second pilot. */
static gptr find_hidden(gptr pilot, bool won, int32_t rank, int32_t number, uint32_t finish) {
    for (int16_t i = I16(pilot + PILOT_RANKED); i < I16(pilot + PILOT_RIVAL_COUNT); i++) {
        gptr rival = RIVAL(pilot, i);
        ICOUNT(18);
        if ((U8(rival + RIVAL_FLAGS) & (RIVAL_MET | RIVAL_HIDDEN)) != RIVAL_HIDDEN) continue;
        opponent_load(rival, U32(g_pilot2));
        if (won && comes_now(U32(g_pilot1), U32(g_pilot2), rank, number, finish)) return rival;
    }
    return 0;
}

/* A fight of the tournament, against the rival one rank above. After it the others have theirs, and there is the news,
   the bill and perhaps a hidden opponent, who can be fought at once. */
void lab_tournament_fight(void) {
    gptr pilot = U32(g_pilot1);
    ICOUNT(100);
    mechlab_press_button(ENTRIES_MAIN, ARENA - 1);
    int16_t place = (int16_t)(U8(pilot + PILOT_RANK) - 2);
    uint32_t finish = NOT_FINISHED;
    wait_key_release(U32(g_controls));
    U32(g_points) = U32(g_points + 4) = 0;
    photos_of_rivals(pilot);
    mechlab_fade_out();
    gptr rival = RIVAL(pilot, place);
    opponent_load(rival, U32(g_pilot2));
    U16(U32(g_pilot2) + PILOT_RIVAL_COUNT) = 0;
    U32(U32(g_pilot2) + PILOT_RIVALS) = 0;

    for (;;) {
        ICOUNT(60);
        int16_t number = I16(rival + RIVAL_NUMBER);
        choose_arena();
        U16(g_player2_input) = INPUT_COMPUTER;
        pilot_save(U32(g_pilot1));
        pilot_load_photo(U32(g_pilot2) + PILOT_PHOTO);
        photo_draw(0, 0, -1, 0);
        keep_colors();
        vs_show(1);
        if (U8(g_fight_left)) break;

        int32_t rank = U8(rival + RIVAL_RANK);
        gptr blocks = U32(g_pilot2) + PILOT_BLOCKS;
        U16(blocks) = (uint16_t)flt_to_int(flt_mul(flt_from_int(I16(blocks)), 0.7f));
        fight_run(2);
        pilot_restore_rivals(pilot);
        if (U8(pilot + PILOT_RANK) > 2) tournament_round(pilot, 1);
        pilot_update_prices(pilot);
        pilot_save(pilot);                               /* once more, with the ranking after this round */
        robot_free(pilot);
        ICOUNT(60);
        if (U8(U32(g_pilot2) + PILOT_FLAGS) & 2) finish = SCRAPPED;
        if (U8(U32(g_pilot2) + PILOT_FLAGS) & 4) finish = DESTROYED;
        pilot_make_offers(pilot);
        if (!U8(g_fight_left)) news_show(U32(g_pilot1), U32(g_pilot2));
        pilot_restore_rivals(pilot);

        bool won = !pilot_beaten(U32(g_pilot1)) && pilot_beaten(U32(g_pilot2));
        if (FIXED && won) paint_note_win(pilot, U32(g_pilot2));
        if (!(U8(U32(g_pilot2) + PILOT_SECRETS) & 2)) rank_result(pilot, RIVAL(pilot, place), won);
        if (U8(U32(g_pilot2) + PILOT_SECRETS) & 2) hidden_result(RIVAL(pilot, number), won);
        if (U8(g_order_wanted)) run_order_program();
        shop_run();
        if (FIXED) paint_make_offers(pilot);
        pilot_save(pilot);

        rival = find_hidden(pilot, won, rank, number, finish);
        if (!rival) break;
        ICOUNT(20);
        pilot_rank_rivals(pilot);
        news_show(U32(g_pilot2), U32(g_pilot1));       /* about the hidden opponent */
        if (!(uint16_t)yes_no_box(0x50, 0x50, 0xF0, 0x82, lang_string(0x4D), 1, 1, 0x1E5E8 /* news_frame_draw */)) break;
        palette_fade_out(g_screen);
    }
    palette_fade_out(g_screen);
    come_back();
    pilot_rank_rivals(pilot);
    U16(g_lab_last_main) = 0;
    if (!U8(g_mechlab_enabled + ARENA)) U16(g_lab_entry) = SIMULATOR;
}
