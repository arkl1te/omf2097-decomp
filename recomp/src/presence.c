/* Discord Rich Presence, which the original doesn't have: from the state of the game to what Discord shows of it.
 *
 * The game says which part of it is running (presence_scene). Twice a second presence_poll() writes the texts for it and hands them
 * to runtime/discord.c if they are new. All of this only reads the game's memory: it must never change it, call one of the game's
 * functions or count instructions, as recordings and network games depend on those.
 *
 * The other player's name in a network game isn't shown, as they haven't been asked. */
#include <stdarg.h>
#include <stdio.h>
#include <time.h>

#include "endings.h"
#include "lab.h"
#include "presence.h"
#include "runtime.h"

#define DOT " \xC2\xB7 "                /* a dot in the middle of the line, in UTF-8 */

enum { TEXT = 128, KEY = 32 };          /* Discord's limit is 128 characters */
enum { MELEE_ROBOTS = 1 };              /* g_melee_screen_kind: ROBOTS in melee.h, which lab.h has another one of */
struct shown {
    char details[TEXT], state[TEXT];    /* the first and the second line */
    char picture[KEY], picture_text[TEXT];              /* names of the application's pictures, and what is shown when pointed at */
    int64_t since;                      /* ms since 1970 */
    int players;                        /* here, of two; 0 = not said */
};

/* Names as in ENGLISH.DAT, where lang_string() would read them: that changes the game's memory. */
static const char *const pilots[] = {"Crystal", "Steffan", "Milano", "Christian", "Shirro", "Jean-Paul", "Ibrahim", "Angel", "Cossette", "Raven",
                                     "Major Kreissack"};
static const char *const robots[] = {"Jaguar", "Shadow", "Thorn", "Pyros", "Electra", "Katana", "Shredder", "Flail", "Gargoyle", "Chronos", "Nova"};
static const struct { const char *name, *picture; } arenas[] = {        /* "in the ..." */
    {"Stadium", "arena_stadium"}, {"Danger Room", "arena_danger_room"}, {"Power Plant", "arena_power_plant"}, {"Fire Pit", "arena_fire_pit"},
    {"Desert", "arena_desert"}, {"Ice Pit", "arena_ice_pit"},
};
#define COUNT(list) ((int32_t)(sizeof(list) / sizeof(list)[0]))

static enum scene scene;
static bool simulator;                  /* the fight is one in the mech lab's simulator */
static int64_t fight_since;

static int64_t clock_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

void presence_scene(enum scene now) {
    if (now == scene) return;
    scene = now;
    if (now == SCENE_VERSUS) simulator = U8(g_simulation);              /* it is cleared before the fight */
    if (now == SCENE_FIGHT) fight_since = clock_ms();
}

/* ---- the texts ----------------------------------------------------------------------------------------- */

static void __attribute__((format(printf, 2, 3))) put(char *to, const char *format, ...) {
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(to, TEXT, format, arguments);
    va_end(arguments);
}

/* A name from the game's memory. Those all in capitals get small letters after the first one of each word. */
static void name_read(char *to, gptr from, int32_t most) {
    int32_t n = 0;
    bool small = false;
    for (int32_t i = 0; i < most && U8(from + (uint32_t)i); i++) {
        uint8_t c = U8(from + (uint32_t)i);
        if (c < ' ' || c > '~') continue;               /* a line break, or a letter of the game's own character set */
        small |= c >= 'a' && c <= 'z';
        to[n++] = (char)c;
    }
    while (n && to[n - 1] == ' ') n--;
    to[n] = 0;
    bool inside = false;
    for (int32_t i = 0; i < n && !small; i++) {
        bool capital = to[i] >= 'A' && to[i] <= 'Z';
        if (capital && inside) to[i] += 'a' - 'A';
        inside = capital || (to[i] >= '0' && to[i] <= '9') || to[i] == '\'';
    }
}

static gptr pilot_of(int side) { return U32(g_pilot1 + 4 * (uint32_t)side); }
static bool networked(void) { return U8(g_net_mode) == 1; }
static bool two_players(void) { return !networked() && I16(g_player2_input) != INPUT_COMPUTER; }
static int own_side(void) { return networked() && U32(g_local_player) == 1; }

static void pilot_name(char *to, int side) {
    gptr pilot = pilot_of(side);
    to[0] = 0;
    if (networked()) {                                  /* there it is the player's: say which pilot it is instead */
        if (U8(pilot + PILOT_NUMBER) < COUNT(pilots)) put(to, "%s", pilots[U8(pilot + PILOT_NUMBER)]);
    } else {
        name_read(to, pilot + PILOT_NAME, PILOT_WINS - PILOT_NAME);
    }
    if (!to[0]) put(to, "Somebody");
}

static const char *robot_name(int side) {
    int32_t model = pilot_model(pilot_of(side));
    return model >= 0 && model < COUNT(robots) ? robots[model] : "a robot";
}

/* "Steel Claw+Flail", and "[Unranked] Killian+Electra" for a tournament's hidden opponents. */
static void pilot_and_robot(char *to, int side) {
    enum { HIDDEN = 2 };                                /* PILOT_SECRETS */
    char name[TEXT];
    bool unranked = side == 1 && U8(g_match_kind) == TOURNAMENT && !simulator && U8(pilot_of(1) + PILOT_SECRETS) & HIDDEN;
    pilot_name(name, side);
    put(to, "%s%.24s+%s", unranked ? "[Unranked] " : "", name, robot_name(side));
}

/* The second line of a fight: "Jaguar vs. Shirro+Electra in the Stadium", in a tournament, where the first line has the player's robot,
   "vs. Steel Claw+Flail in the Stadium". With two people here, or none, both pilots are named. */
static void matchup(char *to, const char *place) {
    char own[TEXT] = "", other[TEXT];
    int side = own_side();
    pilot_and_robot(other, !side);
    if (two_players() || U8(g_demo) || U8(g_playing)) pilot_and_robot(own, side);
    else if (U8(g_match_kind) != TOURNAMENT) put(own, "%s", robot_name(side));
    put(to, "%s%.40s%svs. %.50s in the %s", U8(g_match_kind) == TOURNAMENT && simulator ? "Practicing " : "", own, own[0] ? " " : "", other, place);
}

/* " · Rank 5 of 12 · W 44 L 14" */
static void standing(char *to) {
    gptr pilot = pilot_of(0);
    int32_t rank = U8(pilot + PILOT_RANK), last = I16(pilot + PILOT_RANKED) + 1;
    char text[TEXT] = "";
    if (rank && rank <= last) put(text, DOT "Rank %d of %d", rank, last);
    else if (rank) put(text, DOT "Rank %d", rank);
    put(to, "%.40s" DOT "W %u L %u", text, U16(pilot + PILOT_WINS), U16(pilot + PILOT_LOSSES));
}

/* The first line: "#4 in Katushai Challenge as Jaguar", or what kind of game it is. */
static void game_mode(char *to) {
    if (U8(g_playing)) put(to, "Watching a recording");
    else if (U8(g_demo)) put(to, "Watching the demo");
    else if (networked()) put(to, "Network Match");
    else if (U8(g_match_kind) == TOURNAMENT) {
        char name[TEXT];
        int32_t rank = U8(pilot_of(0) + PILOT_RANK);
        name_read(name, pilot_of(0) + PILOT_TOURNAMENT_NAME, PILOT_PHOTO_FILE - PILOT_TOURNAMENT_NAME);
        if (rank && name[0]) put(to, "#%d in %.40s as %s", rank, name, robot_name(0));
        else put(to, "Tournament Mode as %s", robot_name(0));
    } else put(to, "%s", two_players() ? "Two Player Mode" : "One Player Mode");
}

/* How far a one-player game is: " · Opponent 3 of 10". */
static void opponent_number(char *to) {
    to[0] = 0;
    if (U8(g_match_kind) == TOURNAMENT || networked() || two_players() || U8(g_demo) || U8(g_playing)) return;
    if (U8(g_hidden_opponent)) {                        /* Fire or Ice */
        put(to, DOT "Secret opponent");
        return;
    }
    int32_t others = U8(g_melee_extra) ? 10 : 9, beaten = -1;           /* the player's own pilot is marked as well */
    for (int32_t i = 0; i < others; i++) beaten += !U8(g_melee_to_fight + (uint32_t)i);
    put(to, DOT "Opponent %d of %d", beaten < 0 ? 1 : beaten + 1, others);
}

/* Add who the player is to the text of the picture: " · Raven+Jaguar · Rank 5 of 12 · W 44 L 14 · Steel". */
static void add_player(struct shown *s, int side) {
    static const char *const difficulties[] = {"Aluminum", "Iron", "Steel", "Heavy Metal"};
    char place[TEXT], own[TEXT], text[TEXT] = "";
    put(place, "%s", s->picture_text);
    pilot_and_robot(own, side);
    uint32_t difficulty = pilot_difficulty(pilot_of(side));
    if (U8(g_match_kind) == TOURNAMENT) standing(text);
    else difficulty = COUNT(difficulties);
    put(s->picture_text, "%.20s" DOT "%.40s%.40s%s%s", place, own, text, difficulty < COUNT(difficulties) ? DOT : "",
        difficulty < COUNT(difficulties) ? difficulties[difficulty] : "");
}

/* The picture, of the arena or the main menu; other screens have the logo. */
static void show_place(struct shown *s, const char *picture, const char *text) {
    snprintf(s->picture, KEY, "%s", picture);
    put(s->picture_text, "%s", text);
}

static void describe_scene(struct shown *s, int64_t started) {
    char text[TEXT], other[TEXT];
    bool watching = U8(g_demo) || U8(g_playing);
    s->since = started;
    show_place(s, "logo", "One Must Fall: 2097");
    switch (scene) {
    case SCENE_START: put(s->details, "Starting the game"); return;
    case SCENE_INTRO: put(s->details, "Watching the intro"); return;
    case SCENE_CREDITS: put(s->details, "Watching the credits"); return;
    case SCENE_MENU:
        put(s->details, "In the Main Menu");
        show_place(s, "screen_main_menu", "Main Menu");
        return;
    case SCENE_SCORES:
        put(s->details, "Looking at the high scores");
        show_place(s, "screen_main_menu", "Scoreboard");
        return;
    case SCENE_CHOOSING:
        game_mode(s->details);
        put(s->state, "Choosing a %s", U8(g_melee_screen_kind) == MELEE_ROBOTS ? "HAR" : "pilot");
        show_place(s, "logo", "Pilot selection");
        if (networked()) s->players = 2;
        return;
    default: break;
    }
    if (!pilot_of(0) || !pilot_of(1)) return;           /* all others need them; nothing is sent without details */
    game_mode(s->details);
    pilot_and_robot(other, !own_side());
    if (networked()) s->players = 2;
    switch (scene) {
    case SCENE_VERSUS:
        matchup(s->state, "Holding Bay");
        show_place(s, "logo", "Holding Bay");
        break;
    case SCENE_FIGHT:
        s->since = fight_since;
        if (U8(g_arena) >= COUNT(arenas)) break;
        matchup(s->state, arenas[U8(g_arena)].name);
        show_place(s, arenas[U8(g_arena)].picture, arenas[U8(g_arena)].name);
        break;
    case SCENE_NEWS:
    case SCENE_CHALLENGE:
        show_place(s, "logo", "News");
        if (watching) put(s->state, "Reading the news");
        else if (scene == SCENE_CHALLENGE) put(s->state, "Challenged by %.60s", other);
        else if (pilot_beaten(pilot_of(0))) put(s->state, "Lost to %.60s", other);
        else if (pilot_beaten(pilot_of(1))) put(s->state, "Beat %.60s", other);
        else put(s->state, "Reading the news");
        return;
    case SCENE_SHOP:
        put(s->state, "At the mechanic's");
        show_place(s, "logo", "Mechanic");
        return;
    case SCENE_LAB:
        show_place(s, "logo", "Command Center");
        if (U8(g_pilot_missing)) {
            put(s->details, "Tournament Mode");
            put(s->state, "Making a new pilot");
        } else {
            put(s->state, "Preparing for next match");
        }
        return;
    case SCENE_ENDING:
        put(s->state, "Beat the game with %s", robot_name(0));
        return;
    case SCENE_TOURNAMENT_ENDING:
        put(s->state, "Won the tournament");
        return;
    default: return;
    }
    opponent_number(text);
    strncat(s->details, text, TEXT - 1 - strlen(s->details));
}

static void describe(struct shown *s, int64_t started) {
    if (endings_playing()) {
        put(s->state, "Watching an ending");
        return;
    }
    describe_scene(s, started);
    if (scene < SCENE_VERSUS || !s->details[0] || U8(g_demo) || U8(g_playing)) return;
    bool fights = scene == SCENE_VERSUS || scene == SCENE_FIGHT;        /* elsewhere the second player's keys don't matter */
    if ((fights && two_players()) || (scene == SCENE_LAB && U8(g_pilot_missing))) return;
    add_player(s, own_side());
}

/* ---- to JSON --------------------------------------------------------------------------------------------- */

struct json { char text[DISCORD_ACTIVITY_SIZE]; size_t n; };

static void add(struct json *j, const char *text) {
    size_t n = strlen(text);
    if (j->n + n >= sizeof j->text) return;             /* can't happen: see DISCORD_ACTIVITY_SIZE */
    memcpy(j->text + j->n, text, n + 1);
    j->n += n;
}

/* The field `name` with a comma behind it, unless it is empty. Nothing in the texts is below a space. */
static void add_text(struct json *j, const char *name, const char *value) {
    if (!value[0]) return;
    add(j, "\"");
    add(j, name);
    add(j, "\":\"");
    for (; *value; value++) {
        if (*value == '"' || *value == '\\') add(j, "\\");
        add(j, (char[2]){*value, 0});
    }
    add(j, "\",");
}

static void send(const struct shown *s) {
    static struct json j;
    char number[96];
    j.n = 0;
    add(&j, "{");
    add_text(&j, "details", s->details);
    add_text(&j, "state", s->state);
    snprintf(number, sizeof number, "\"timestamps\":{\"start\":%lld},", (long long)s->since);
    add(&j, number);
    if (s->players) {
        static long long party;                         /* only has to differ from others */
        if (!party) party = (long long)clock_ms();
        snprintf(number, sizeof number, "\"party\":{\"id\":\"omf%lld\",\"size\":[%d,2]},", party, s->players);
        add(&j, number);
    }
    add(&j, "\"assets\":{");
    add_text(&j, "large_image", s->picture);
    add_text(&j, "large_text", s->picture_text);
    j.n--;                                              /* the last comma */
    add(&j, "},\"instance\":false}");
    discord_show(j.text);
}

/* This runs at any moment, also while the game changes what is read here. So texts only count once they are the same twice, which
   leaves out screens that are only passed through, too. */
void presence_poll(uint64_t ms) {
    enum { EVERY = 500 };
    static struct shown last, sent;
    static uint64_t next;
    static int64_t started;
    if (ms < next) return;
    next = ms + EVERY;
    if (!started) started = clock_ms() - (int64_t)ms;
    struct shown now;
    memset(&now, 0, sizeof now);                        /* the bytes behind the texts are compared too */
    describe(&now, started);
    bool settled = !memcmp(&now, &last, sizeof now);
    last = now;
    if (!settled || !now.details[0] || !memcmp(&now, &sent, sizeof now)) return;
    sent = now;
    send(&now);
}
