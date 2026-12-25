/* The ENDINGS entry of the main menu. Not part of the original, which has its ordering information there.
 *
 * It lists the endings that the player has reached: that of the one-player game for each pilot, and that of a tournament for each
 * robot, as these have texts of their own. Enter shows one again, just as it was. They are kept in ENDINGS.DAT in the game's folder, with
 * what is needed of the player: for a tournament the robot and its colours, those of the last time it was won with that robot.
 *
 * Without that file the saved pilots tell which tournaments have been won before: the present one if they are its champion, and
 * those in which they have beaten the best rival (paint.c notes that). With which robot isn't known, so it is the one they have now.
 * Of the one-player game nothing tells it. */
#include <stddef.h>
#include <stdio.h>

#include "endings.h"
#include "lab.h"
#include "runtime.h"

enum kind { STORY, IN_TOURNAMENT };
enum { FILE_SIZE = 13, TITLE_SIZE = 31, COLORS = 3, GRADIENTS = 0x90 };
enum { MOST = 200, TEXT_PILOTS = 0x15, TEXT_ROBOTS = 0x20, PILOTS = 10 /* without Kreissack */, ROBOT_COUNT = 11 };

/* As it is in the file: bytes only. */
struct ending {
    uint8_t kind, who;                  /* the pilot's number, or the robot */
    char file[FILE_SIZE], title[TITLE_SIZE];            /* of the tournament */
    uint8_t colors[COLORS], gradients[GRADIENTS];       /* of the robot, as in a pilot's record */
};
static struct endings { char magic[8]; uint8_t count; struct ending list[MOST]; } endings;
static const char magic[8] = "ENDING1";
static bool loaded, playing;
bool endings_open_again;

bool endings_there(void) { return FIXED && U8(g_melee_extra); }         /* without the full game, texts tell of the ordering information */
bool endings_playing(void) { return playing; }

/* ---- the file ------------------------------------------------------------------------------------------------- */

enum { PATH = 200 };

/* A file in the game's folder, with its path in `path`. */
static void path_make(gptr path, const char *name) {
    gstrcpy(path, g_data_path);
    strcat(gstr(path), name);
}

static int32_t file_open(uint32_t how) {
    gptr path = stack_alloc(PATH);
    path_make(path, "ENDINGS.DAT");
    int32_t fd = (int16_t)call_guest_cdecl(w_sopen, 3, path, how, 0x180);
    stack_free(PATH);
    return fd;
}

/* Pass the first `size` bytes of `endings` through the game's memory, as its C library can only read and write there. */
static void file_pass(void (*pass)(void), int32_t fd, uint32_t size, bool reads) {
    enum { PIECE = 512 };
    gptr piece = stack_alloc(PIECE);
    for (uint32_t done = 0; done < size; done += PIECE) {
        uint32_t n = size - done < PIECE ? size - done : PIECE;
        uint8_t *at = (uint8_t *)&endings + done;
        if (reads) gmemset(piece, 0, PIECE);
        else memcpy(mem + piece, at, n);
        call_guest(pass, (uint32_t)fd, piece, n, 0);
        if (reads) memcpy(at, mem + piece, n);
    }
    stack_free(PIECE);
}

static void endings_save(void) {
    enum { WRITE_NEW = 0x261 /* binary */ };
    int32_t fd = file_open(WRITE_NEW);
    if (fd == -1) return;
    file_pass(w_write, fd, (uint32_t)(offsetof(struct endings, list) + endings.count * sizeof endings.list[0]), false);
    call_guest(w_close, (uint32_t)fd, 0, 0, 0);
}

/* ---- the list ------------------------------------------------------------------------------------------------- */

/* The one-player game comes first, then the tournaments from the easiest on, and others by name. */
static int order_of(const struct ending *e) {
    static const char *const known[] = {"NORTH_AM.", "KATUSHAI.", "WAR.", "WORLD."};
    enum { KNOWN = sizeof known / sizeof *known };
    if (e->kind == STORY) return -1;
    for (int i = 0; i < KNOWN; i++)
        if (!strncasecmp(e->file, known[i], strlen(known[i]))) return i;
    return KNOWN;
}
static int compare(const struct ending *a, const struct ending *b) {
    int order = order_of(a) - order_of(b);
    if (!order && a->kind == IN_TOURNAMENT) order = strcasecmp(a->file, b->file);
    return order ? order : a->who - b->who;
}

static void add(const struct ending *e) {
    int i = 0;
    while (i < endings.count && compare(&endings.list[i], e) < 0) i++;
    if (i == endings.count || compare(&endings.list[i], e)) {
        if (endings.count == MOST) return;
        memmove(&endings.list[i + 1], &endings.list[i], (size_t)(endings.count - i) * sizeof *e);
        endings.count++;
    }
    endings.list[i] = *e;
}

/* The ending of tournament `file` for this pilot. */
static void add_tournament(gptr pilot, const char *file, const char *title) {
    struct ending e = {.kind = IN_TOURNAMENT, .who = U8(pilot + PILOT_MODEL)};
    if (e.who >= ROBOT_COUNT) return;
    snprintf(e.file, sizeof e.file, "%s", file);
    snprintf(e.title, sizeof e.title, "%s", title);
    memcpy(e.colors, mem + pilot + PILOT_COLORS, sizeof e.colors);
    memcpy(e.gradients, mem + pilot + PILOT_PHOTO + 4, sizeof e.gradients);
    add(&e);
}

/* What the pilot saved in file `name` has won. */
static void add_from_pilot(gptr name) {
    static const struct { const char *file, *title; } known[] = {       /* as in paint.c */
        {"NORTH_AM.TRN", "North American Open"}, {"KATUSHAI.TRN", "Katushai Challenge"},
        {"WAR.TRN", "WAR Invitational"}, {"WORLD.TRN", "World Championship"},
    };
    enum { RECORD = 0x1AC };
    gptr pilot = stack_alloc(RECORD), path = stack_alloc(PATH);
    uint8_t keep = U8(g_pilot_keep_photos);
    gmemset(pilot, 0, RECORD);
    robot_reset(pilot);
    U8(g_pilot_keep_photos) = 1;
    if (pilot_load(pilot, name) != -1) {
        uint32_t size = 0;
        path_make(path, gstr(name));
        gptr all = file_read(path, &size);
        uint8_t won = all ? paint_tournaments_won(mem + all, size) : 0;
        if (all) mem_free(all);
        for (int t = 0; t < 4; t++)
            if (won >> t & 1) add_tournament(pilot, known[t].file, known[t].title);
        U8(pilot + PILOT_TOURNAMENT_FILE + FILE_SIZE - 1) = U8(pilot + PILOT_TOURNAMENT_NAME + TITLE_SIZE - 1) = 0;
        if (U8(pilot + PILOT_RANK) == 1) add_tournament(pilot, gstr(pilot + PILOT_TOURNAMENT_FILE), gstr(pilot + PILOT_TOURNAMENT_NAME));
    }
    U8(g_pilot_keep_photos) = keep;
    robot_free(pilot);
    stack_free(PATH);
    stack_free(RECORD);
}

static void add_from_pilots(void) {
    enum { NAME = 0x1E /* in what readdir returns: always opendir's record */, NAME_SIZE = 14, MOST_FILES = 100 };
    static char names[MOST_FILES][NAME_SIZE];
    int count = 0;
    gptr path = stack_alloc(PATH);
    path_make(path, "*.chr");
    uint32_t dir = call_guest(w_opendir, path, 0, 0, 0);
    while (dir && count < MOST_FILES && call_guest(w_readdir, dir, 0, 0, 0)) snprintf(names[count++], NAME_SIZE, "%s", gstr(dir + NAME));
    if (dir) call_guest(w_closedir, dir, 0, 0, 0);
    for (int i = 0; i < count; i++) {
        strcpy(gstr(path), names[i]);
        add_from_pilot(path);
    }
    stack_free(PATH);
}

static void endings_load(void) {
    enum { READ = 0x200 /* binary */ };
    if (loaded) return;
    loaded = true;
    loading_begin();
    int32_t fd = file_open(READ);
    if (fd != -1) {
        file_pass(w_read, fd, sizeof endings, true);
        call_guest(w_close, (uint32_t)fd, 0, 0, 0);
    }
    bool good = fd != -1 && !memcmp(endings.magic, magic, sizeof magic) && endings.count <= MOST;
    for (int i = 0; good && i < endings.count; i++) {
        struct ending *e = &endings.list[i];
        good = e->kind == STORY ? e->who < PILOTS : e->kind == IN_TOURNAMENT && e->who < ROBOT_COUNT;
        e->file[FILE_SIZE - 1] = e->title[TITLE_SIZE - 1] = 0;
    }
    if (!good) {
        memset(&endings, 0, sizeof endings);
        memcpy(endings.magic, magic, sizeof magic);
        add_from_pilots();
        endings_save();
    }
    loading_end();
}

/* ---- in play -------------------------------------------------------------------------------------------------- */

/* The player has beaten the one-player game with this pilot. */
void endings_unlock_story(gptr pilot) {
    struct ending e = {.kind = STORY, .who = U8(pilot + PILOT_NUMBER)};
    if (!endings_there() || U8(g_demo) || e.who >= PILOTS) return;
    endings_load();
    add(&e);
    endings_save();
}

/* This pilot is the champion of its tournament. */
void endings_unlock_tournament(gptr pilot) {
    if (!endings_there()) return;
    endings_load();
    add_tournament(pilot, gstr(pilot + PILOT_TOURNAMENT_FILE), gstr(pilot + PILOT_TOURNAMENT_NAME));
    endings_save();
}

/* ---- the menu ------------------------------------------------------------------------------------------------- */

static void label_make(char *to, uint32_t size, const struct ending *e) {
    if (e->kind == STORY) snprintf(to, size, "ONE PLAYER GAME - %s", gstr(lang_string(TEXT_PILOTS + e->who)));
    else snprintf(to, size, "%.24s - %s", e->title, gstr(lang_string(TEXT_ROBOTS + e->who)));
    for (char *c = to; *c; c++)
        if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 'a' + 'A');
        else if (*c == '\n') *c = 0, c--;
}

/* Show an ending for the player it was reached with, and then have the first pilot back. */
static void play(const struct ending *e) {
    enum { RECORD = 0x1AC };
    gptr pilot = U32(g_pilot1), kept = stack_alloc(RECORD);
    gmemcpy(kept, pilot, RECORD);
    playing = true;
    palette_fade_out(g_screen);
    if (e->kind == STORY) {
        U8(pilot + PILOT_NUMBER) = e->who;
        ending_show();
    } else {
        U8(pilot + PILOT_MODEL) = e->who;
        memcpy(mem + pilot + PILOT_TOURNAMENT_FILE, e->file, FILE_SIZE);
        memcpy(mem + pilot + PILOT_TOURNAMENT_NAME, e->title, TITLE_SIZE);
        memcpy(mem + pilot + PILOT_COLORS, e->colors, COLORS);
        memcpy(mem + pilot + PILOT_PHOTO + 4, e->gradients, GRADIENTS);
        tournament_ending_show();
    }
    playing = false;
    gmemcpy(pilot, kept, RECORD);
    stack_free(RECORD);
}

static void say(const char *text) {
    enum { SIZE = 200 };
    gptr message = stack_alloc(SIZE);
    strcpy(gstr(message), text);
    text_box_show(message, 0x28, 0x3C, 0x118, 0x64);
    stack_free(SIZE);
}

/* Show the list. True if an ending has been shown, which takes the place of the main menu; then the list should be opened again. */
bool endings_menu(void) {
    static char labels[MOST][MENU_LABEL];
    static int32_t chosen;
    endings_load();
    endings_open_again = false;
    if (!endings.count) {
        say("NO ENDINGS YET. WIN THE ONE PLAYER GAME OR A TOURNAMENT TO SEE THEM HERE.");
        return false;
    }
    for (int i = 0; i < endings.count; i++) label_make(labels[i], MENU_LABEL, &endings.list[i]);
    for (;;) {
        menu_screen_draw();                             /* without the main menu */
        anim_table_new_frame(U32(g_anim_table));
        screen_present_all();
        if (chosen >= endings.count) chosen = 0;
        if (!menu_list("ENDINGS", labels, endings.count, &chosen, 0x1E5F0 /* menu_screen_draw, to draw what is behind */)) return false;
        const struct ending *e = &endings.list[chosen];
        gptr file = stack_alloc(FILE_SIZE);
        memcpy(mem + file, e->file, FILE_SIZE);
        bool there = e->kind == STORY || file_exists(file);
        stack_free(FILE_SIZE);
        if (there) {
            screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
            play(e);
            endings_open_again = true;
            return true;
        }
        say("THE FILE OF THIS TOURNAMENT IS MISSING.");
    }
}
