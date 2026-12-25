/* The robot's colours in the mech lab: choosing them from swatches, and more of them for sale. This isn't in the original:
 * there each press of a button goes on to the next colour, and a robot has the sixteen standard ones and those that come with
 * the pilot's own portrait. Here the player can also buy the colours of other pilots, in the BUY menu.
 *
 * Whose colours can be on offer (`for_sale`):
 * - those of the portraits for new pilots; of the one that the player has taken the first level isn't needed;
 * - those of a rival that the player has beaten in its own place in a ranking, and who isn't in the present tournament;
 *   in the world championship, where everybody is, it's those beaten before in the ranking of another tournament;
 * - those of a champion, or of somebody who only comes as a hidden opponent, once beaten in every tournament they are in.
 * Up to five of them are offered at a time, others after each fight of the tournament.
 *
 * The three colours of a pilot can be bought three times. The first level has each of them where that pilot has it; with the
 * next ones they move on by one slot each, so that with all levels each can be anywhere on the robot.
 *
 * A colour number of 16 or more means "the pilot's own colours", which are in the record. A bought one is copied there when
 * it is chosen, so whatever draws a robot, and the original game too, shows it without knowing about this. What has been
 * bought and who has been beaten is at the end of the pilot's file, where the original doesn't look; it is lost when the
 * original saves the pilot. */
#include <stddef.h>
#include <stdio.h>

#include "lab.h"
#include "runtime.h"

enum { SLOTS = 3, GRADIENT = 0x30, OWN_COLORS = SLOTS * GRADIENT, STANDARD_COLORS = 16 };
enum { MOST_OWNERS = 48, NAME_SIZE = 18, MOST_OFFERS = 5, LEVELS = SLOTS };

/* ---- whose colours there are ------------------------------------------------------------------------- */

static const char *const tournaments[] = {"NORTH_AM", "KATUSHAI", "WAR", "WORLD"};
enum { TOURNAMENTS = sizeof tournaments / sizeof tournaments[0], WORLD = 3 };

static struct owner {
    char name[NAME_SIZE];
    uint8_t colors[OWN_COLORS];
    uint8_t ranked, hidden;     /* a bit for each tournament the pilot is in, by what it is there */
    bool champion;              /* is the best one in some tournament */
    int8_t portrait;            /* number of a portrait for new pilots, or -1 */
    int32_t wins, losses;       /* that the pilot starts its tournaments with, all together */
    const char *photos;         /* the file with the pilot's photo, without .PIC, */
    uint16_t photo;             /* and its number there */
} owners[MOST_OWNERS];
static int owner_count;
static const struct owner *best_rivals[TOURNAMENTS];

static struct owner *find_owner(const char *name) {
    for (int i = 0; i < owner_count; i++)
        if (!strcmp(owners[i].name, name)) return &owners[i];
    return 0;
}

static struct owner *add_owner(const char *name) {
    struct owner *o = find_owner(name);
    if (o || owner_count >= MOST_OWNERS) return o;
    o = &owners[owner_count++];
    memset(o, 0, sizeof *o);
    snprintf(o->name, sizeof o->name, "%s", name);
    o->portrait = -1;
    return o;
}

/* Open file `name` with this ending; -1 if there is none. */
static int32_t open_file(const char *name, const char *ending) {
    enum { SIZE = 16 };
    gptr path = stack_alloc(SIZE);
    snprintf(gstr(path), SIZE, "%s%s", name, ending);
    int32_t fd = (int16_t)call_guest_cdecl(w_sopen, 2, path, 0x200);
    stack_free(SIZE);
    return fd;
}

/* Read `size` bytes from place `at` of a file, or from where it is for -1. What is missing is 0. */
static void read_at(int32_t fd, int32_t at, void *to, uint32_t size) {
    enum { PIECE = 128 };
    gptr piece = stack_alloc(PIECE);
    if (at >= 0) call_guest(w_lseek, (uint32_t)fd, (uint32_t)at, 0, 0);
    for (uint32_t done = 0; done < size; done += PIECE) {
        uint32_t n = size - done < PIECE ? size - done : PIECE;
        gmemset(piece, 0, PIECE);
        call_guest(w_read, (uint32_t)fd, piece, n, 0);
        memcpy((uint8_t *)to + done, mem + piece, n);
    }
    stack_free(PIECE);
}

/* Where photo `number` is in an open file of photos. */
static int32_t photo_position(int32_t fd, uint32_t number) {
    enum { POSITIONS = 0xC8 };
    int32_t at;
    read_at(fd, (int32_t)(POSITIONS + number * 4), &at, sizeof at);
    return at;
}

/* Note the photo of a pilot, which is in the open file `fd` of this name, and the colours that come with it. */
static void take_photo(struct owner *o, int32_t fd, const char *file, uint32_t number) {
    enum { COLORS = 3 };                                 /* in a photo */
    o->photos = file;
    o->photo = (uint16_t)number;
    read_at(fd, photo_position(fd, number) + COLORS, o->colors, OWN_COLORS);
}

/* A rival can have standard colours instead, as Ariel does. They are the same for all robots. */
static void take_standard_colors(struct owner *o, gptr numbers) {
    for (uint32_t which = 0; which < SLOTS; which++) {
        uint32_t number = U8(numbers + which);
        if (number < STANDARD_COLORS) memcpy(o->colors + which * GRADIENT, mem + g_pilot_palettes + number * GRADIENT, GRADIENT);
    }
}

static void add_portraits(void) {
    static const char file[] = "PLAYERS";
    int32_t fd = open_file(file, ".PIC");
    if (fd == -1) return;
    uint16_t count;
    read_at(fd, 0, &count, sizeof count);
    for (int i = 0; i < count; i++) {
        char name[NAME_SIZE];
        snprintf(name, sizeof name, "PORTRAIT %i", i + 1);
        struct owner *o = add_owner(name);
        if (!o) break;
        o->portrait = (int8_t)i;
        take_photo(o, fd, file, (uint32_t)i);
    }
    call_guest(w_close, (uint32_t)fd, 0, 0, 0);
}

static void add_rivals(int tournament) {
    enum { POSITIONS = 0x12C, RECORD = 0x1AC, HIDDEN = 2 };
    int32_t file = open_file(tournaments[tournament], ".TRN"), photos = open_file(tournaments[tournament], ".PIC");
    gptr record = stack_alloc(RECORD);
    uint16_t count = 0;
    if (file != -1 && photos != -1) read_at(file, 0, &count, sizeof count);
    for (int i = 0; i < count; i++) {
        uint32_t at;
        read_at(file, POSITIONS + 4 * i, &at, sizeof at);
        read_at(file, (int32_t)at, mem + record, RECORD);
        str_descramble(record, RECORD);
        U8(record + PILOT_NAME + NAME_SIZE - 1) = 0;
        struct owner *o = add_owner(gstr(record + PILOT_NAME));
        if (!o) break;
        if (U8(record + PILOT_SECRETS) & HIDDEN) o->hidden |= (uint8_t)(1 << tournament);
        else o->ranked |= (uint8_t)(1 << tournament);
        o->wins += U16(record + PILOT_WINS);
        o->losses += U16(record + PILOT_LOSSES);
        if (i == 0) o->champion = true, best_rivals[tournament] = o;                 /* the best one comes first */
        take_photo(o, photos, tournaments[tournament], U16(record + PILOT_PHOTO_NUMBER) & 0x3FF);
        take_standard_colors(o, record + PILOT_COLORS);
    }
    stack_free(RECORD);
    if (file != -1) call_guest(w_close, (uint32_t)file, 0, 0, 0);
    if (photos != -1) call_guest(w_close, (uint32_t)photos, 0, 0, 0);
}

static void find_owners(void) {
    if (owner_count) return;
    loading_begin();
    add_portraits();
    for (int t = 0; t < TOURNAMENTS; t++) add_rivals(t);
    loading_end();
}

/* ---- what the first pilot has -------------------------------------------------------------------------- */

/* As it is in the file: bytes only. */
static struct paints {
    char magic[8];
    uint8_t own[OWN_COLORS];                             /* the colours that came with the pilot's portrait */
    uint8_t bought_count, beaten_count, offer_count, unused;
    char bought[MOST_OWNERS][NAME_SIZE];                 /* in the order in which they are gone through */
    struct { char name[NAME_SIZE]; uint8_t tournaments; } beaten[MOST_OWNERS];
    char offers[MOST_OFFERS][NAME_SIZE];
    uint8_t levels[MOST_OWNERS];                         /* how many levels of `bought` */
    /* what the player has last seen of the rivals, low byte first; a file from before this was noted ends here */
    struct { char name[NAME_SIZE]; uint8_t wins[2], losses[2]; } records[MOST_OWNERS];
} paints;
static const char magic[8] = "PAINTS2", magic_without_levels[8] = "PAINTS1";

/* The number of a colour of level `level` (from 0 on) of `bought[i]`. */
static int color_number(int i, int level) { return STANDARD_COLORS + 1 + i * LEVELS + level; }

/* Where the colour for slot `which` is among a pilot's colours at this level. */
static uint32_t gradient_at(uint32_t which, int level) { return (which + (uint32_t)level) % SLOTS * GRADIENT; }

/* Is this the portrait that the player has chosen? Its first level are the pilot's own colours, which needn't be bought. */
static bool is_own(const struct owner *o) {
    return o->portrait >= 0 && o->portrait == (U16(U32(g_pilot1) + PILOT_PHOTO_NUMBER) & 0x3FF);
}
static const char *shown_name(const struct owner *o) { return is_own(o) ? "YOUR PORTRAIT" : o->name; }

/* How many levels of a pilot's colours the player has. */
static int owned_levels(const struct owner *o) {
    for (int i = 0; i < paints.bought_count; i++)
        if (!strcmp(paints.bought[i], o->name)) return paints.levels[i];
    return is_own(o);
}

/* The tournaments in which the player has beaten a pilot. */
static uint8_t beaten_in(const char *name) {
    for (int i = 0; i < paints.beaten_count; i++)
        if (!strcmp(paints.beaten[i].name, name)) return paints.beaten[i].tournaments;
    return 0;
}

/* Which of the tournaments a pilot is in, or -1. */
static int tournament_of(gptr pilot) {
    const char *file = gstr(pilot + PILOT_TOURNAMENT_FILE);
    for (int t = 0; t < TOURNAMENTS; t++) {
        size_t length = strlen(tournaments[t]);
        if (!strncasecmp(file, tournaments[t], length) && file[length] == '.') return t;
    }
    return -1;
}

static bool in_tournament(gptr pilot, const char *name) {
    for (int32_t i = 0; U32(pilot + PILOT_RIVALS) && i < I16(pilot + PILOT_RIVAL_COUNT); i++)
        if (!strcmp(gstr(RIVAL(pilot, i)), name)) return true;
    return false;
}

/* How many levels there are: with the same colour everywhere the others would change nothing. */
static int levels_of(const struct owner *o) {
    bool same = !memcmp(o->colors, o->colors + GRADIENT, GRADIENT) && !memcmp(o->colors, o->colors + 2 * GRADIENT, GRADIENT);
    return same ? 1 : LEVELS;
}

static bool for_sale(gptr pilot, const struct owner *o) {
    if (owned_levels(o) >= levels_of(o)) return false;
    if (o->portrait >= 0) return true;
    uint8_t beaten = beaten_in(o->name), all = o->ranked | o->hidden;
    /* everybody is in the world championship, so there it is enough to have beaten them in an earlier ranking */
    bool beaten_before = tournament_of(pilot) == WORLD && beaten & o->ranked & ~(1 << WORLD);
    if (in_tournament(pilot, o->name) && !beaten_before) return false;
    if (o->champion || !o->ranked) return (beaten & all) == all;
    return beaten & o->ranked;
}

/* Note how often the rivals in the present tournament have won and lost, for the prices once it is over. Hidden ones only
   fight the player, so theirs don't change. */
static void note_records(gptr pilot) {
    if (tournament_of(pilot) < 0) return;
    for (int32_t i = 0; U32(pilot + PILOT_RIVALS) && i < I16(pilot + PILOT_RIVAL_COUNT); i++) {
        gptr rival = RIVAL(pilot, i);
        const struct owner *o = find_owner(gstr(rival));
        if (!o || U8(rival + RIVAL_FLAGS) & RIVAL_HIDDEN || !(U16(rival + RIVAL_WINS) | U16(rival + RIVAL_LOSSES))) continue;
        for (int k = 0; k < MOST_OWNERS; k++) {
            if (paints.records[k].name[0] && strcmp(paints.records[k].name, o->name)) continue;
            memcpy(paints.records[k].name, o->name, NAME_SIZE);
            memcpy(paints.records[k].wins, mem + rival + RIVAL_WINS, 2);
            memcpy(paints.records[k].losses, mem + rival + RIVAL_LOSSES, 2);
            break;
        }
    }
}

/* Choose what is on offer until the next fight. */
void paint_make_offers(gptr pilot) {
    int possible[MOST_OWNERS], count = 0;
    find_owners();
    for (int i = 0; i < owner_count; i++)
        if (for_sale(pilot, &owners[i])) possible[count++] = i;
    paints.offer_count = 0;
    while (count && paints.offer_count < MOST_OFFERS) {
        uint32_t k = random_below((uint32_t)count);
        memcpy(paints.offers[paints.offer_count++], owners[possible[k]].name, NAME_SIZE);
        possible[k] = possible[--count];
    }
}

/* The pilot's own colours are those in the record now, and nothing has been bought. */
void paint_start(gptr pilot) {
    memset(&paints, 0, sizeof paints);
    memcpy(paints.magic, magic, sizeof magic);
    memcpy(paints.own, mem + pilot + PILOT_PHOTO + 4, OWN_COLORS);
    paint_make_offers(pilot);
    note_records(pilot);
}

/* The original game leaves out what is behind the photo when it saves a pilot. A bought colour that the robot had then
   makes place for that of the portrait again. */
static void forget_bought(gptr pilot) {
    int32_t portrait = U16(pilot + PILOT_PHOTO_NUMBER) & 0x3FF;
    find_owners();
    for (uint32_t which = 0; which < SLOTS; which++) {
        if (U8(pilot + PILOT_COLORS + which) <= STANDARD_COLORS) continue;
        U8(pilot + PILOT_COLORS + which) = STANDARD_COLORS;
        for (int i = 0; i < owner_count; i++)
            if (owners[i].portrait == portrait)
                memcpy(mem + pilot + PILOT_PHOTO + 4 + which * GRADIENT, owners[i].colors + which * GRADIENT, GRADIENT);
    }
}

/* Read what the pilot has, from behind the photo in its file. */
void paint_read(gptr pilot, int32_t fd) {
    struct paints p;
    read_at(fd, -1, &p, sizeof p);
    bool no_levels = !memcmp(p.magic, magic_without_levels, sizeof magic);
    if ((memcmp(p.magic, magic, sizeof magic) && !no_levels) || p.bought_count > MOST_OWNERS || p.beaten_count > MOST_OWNERS || p.offer_count > MOST_OFFERS) {
        forget_bought(pilot);
        paint_start(pilot);
        return;
    }
    for (int i = 0; i < MOST_OWNERS; i++) p.bought[i][NAME_SIZE - 1] = p.beaten[i].name[NAME_SIZE - 1] = 0;
    for (int i = 0; i < MOST_OFFERS; i++) p.offers[i][NAME_SIZE - 1] = 0;
    if (no_levels) {                                     /* from before there were any: all are of the first one */
        memcpy(p.magic, magic, sizeof magic);
        memset(p.levels, 1, sizeof p.levels);
        for (uint32_t which = 0; which < SLOTS; which++) {
            gptr number = pilot + PILOT_COLORS + which;
            if (U8(number) > STANDARD_COLORS) U8(number) = (uint8_t)color_number(U8(number) - STANDARD_COLORS - 1, 0);
        }
    }
    for (int i = 0; i < MOST_OWNERS; i++)
        if (p.levels[i] > LEVELS) p.levels[i] = LEVELS;
    for (int i = 0; i < MOST_OWNERS; i++) p.records[i].name[NAME_SIZE - 1] = 0;
    paints = p;
    find_owners();
    note_records(pilot);
}

void paint_write(gptr pilot, int32_t fd) {
    enum { PIECE = 128 };
    note_records(pilot);
    gptr piece = stack_alloc(PIECE);
    for (uint32_t done = 0; done < sizeof paints; done += PIECE) {
        uint32_t n = sizeof paints - done < PIECE ? (uint32_t)sizeof paints - done : PIECE;
        memcpy(mem + piece, (uint8_t *)&paints + done, n);
        call_guest(w_write, (uint32_t)fd, piece, n, 0);
    }
    stack_free(PIECE);
}

/* The first pilot has beaten `rival` in its tournament. */
void paint_note_win(gptr pilot, gptr rival) {
    const char *name = gstr(rival + PILOT_NAME);
    int tournament = tournament_of(pilot), i = 0;
    if (tournament < 0) return;
    while (i < paints.beaten_count && strcmp(paints.beaten[i].name, name)) i++;
    if (i == MOST_OWNERS) return;
    if (i == paints.beaten_count) {
        snprintf(paints.beaten[i].name, NAME_SIZE, "%s", name);
        paints.beaten[i].tournaments = 0;
        paints.beaten_count++;
    }
    paints.beaten[i].tournaments |= (uint8_t)(1 << tournament);
}

/* The tournaments whose best rival has been beaten, and which have been won with that, from all of a saved pilot's file: a bit for each. */
uint8_t paint_tournaments_won(const uint8_t *file, uint32_t size) {
    static struct paints p;
    uint32_t at = 0;
    while (at + sizeof magic <= size && memcmp(file + at, magic, sizeof magic)) at++;
    if (at + offsetof(struct paints, records) > size) return 0;
    memset(&p, 0, sizeof p);
    memcpy(&p, file + at, size - at < sizeof p ? size - at : sizeof p);
    uint8_t won = 0;
    find_owners();
    for (int t = 0; t < TOURNAMENTS; t++)
        for (int i = 0; i < p.beaten_count && i < MOST_OWNERS; i++) {
            p.beaten[i].name[NAME_SIZE - 1] = 0;
            if (best_rivals[t] && !strcmp(p.beaten[i].name, best_rivals[t]->name) && p.beaten[i].tournaments >> t & 1) won |= (uint8_t)(1 << t);
        }
    return won;
}

/* ---- choosing a colour ----------------------------------------------------------------------------------- */

/* The colours that a part of the robot can have, as swatches in rows: the standard ones and the pilot's own in the first
   row, then the bought ones, level by level. */
enum { COLUMNS = 17, ROWS = 2 /* seen at a time */, SWATCH_ENTRIES = COLUMNS * ROWS * 2 /* in the palette */ };
static struct swatches {
    bool shown;
    uint32_t which;                                      /* slot of the robot's colours */
    int count, chosen, top;                              /* `top`: the first row seen */
    uint8_t number_before, colors_before[OWN_COLORS];    /* in the record, for Escape */
} swatches;

/* The number of choice `n`, or -1 if there are fewer. */
static int choice_number(int n) {
    if (n <= STANDARD_COLORS) return n;
    n -= STANDARD_COLORS + 1;
    for (int i = 0; i < paints.bought_count; i++) {
        const struct owner *o = find_owner(paints.bought[i]);
        if (!o) continue;                                /* its file is gone */
        int first = is_own(o);                           /* the pilot's own colours are in the first row already */
        if (n < paints.levels[i] - first) return color_number(i, first + n);
        n -= paints.levels[i] - first;
    }
    return -1;
}

/* The pilot and the level that the number of a bought colour is for. */
static const struct owner *owner_of(int number, int *level) {
    int i = (number - color_number(0, 0)) / LEVELS;
    *level = (number - color_number(0, 0)) % LEVELS;
    return find_owner(paints.bought[i]);
}

/* The sixteen shades of choice `n`, from dark to bright. */
static const uint8_t *choice_gradient(gptr pilot, int n) {
    int number = choice_number(n), level;
    if (number < STANDARD_COLORS) return mem + g_pilot_palettes + (uint32_t)pilot_model(pilot) * PALETTE_SIZE + (uint32_t)number * GRADIENT;
    if (number == STANDARD_COLORS) return paints.own + swatches.which * GRADIENT;
    const struct owner *o = owner_of(number, &level);
    return o->colors + gradient_at(swatches.which, level);
}

/* Give the robot the chosen colour. Only with the number of a bought one is it in the record (see forget_bought). */
static void take_choice(gptr pilot) {
    uint32_t at = swatches.which * GRADIENT;
    int number = choice_number(swatches.chosen);
    memcpy(mem + pilot + PILOT_PHOTO + 4 + at, number > STANDARD_COLORS ? choice_gradient(pilot, swatches.chosen) : paints.own + at, GRADIENT);
    U8(pilot + PILOT_COLORS + swatches.which) = (uint8_t)number;
    robot_palette_build(pilot, 0);
    U8(g_lab_colors_new) = 1;
}

static int swatch_rows(void) { return (swatches.count + COLUMNS - 1) / COLUMNS; }
static int rows_seen(void) { return swatch_rows() < ROWS ? swatch_rows() : ROWS; }
static int swatch_shades(void) { return SWATCH_ENTRIES / COLUMNS / rows_seen(); }

/* Entry `i` of the palette for the swatches: those that the lab doesn't use while this menu is there, whatever the robot
   and the photo. Some are the colours of the buttons of other menus. */
static uint32_t swatch_entry(int i) {
    static const struct { uint8_t first, count; } free_entries[] = {
        {0x30, 23}, {0x48, 6}, {0x4F, 17}, {0x63, 13}, {0x7B, 5}, {0x9C, 4},
    };
    for (unsigned k = 0; k < sizeof free_entries / sizeof free_entries[0]; k++) {
        if (i < free_entries[k].count) return (uint32_t)(free_entries[k].first + i);
        i -= free_entries[k].count;
    }
    return 0;
}

/* The first of the entries for choice `n`. A row keeps its own when the rows scroll. */
static int first_entry(int n) { return (n / COLUMNS % rows_seen() * COLUMNS + n % COLUMNS) * swatch_shades(); }

static void swatch_palette(gptr pilot) {
    int shades = swatch_shades(), first = swatches.top * COLUMNS;
    gptr rgb = stack_alloc(4);
    for (int n = first; n < first + rows_seen() * COLUMNS && n < swatches.count; n++)
        for (int s = 0; s < shades; s++) {               /* from bright to dark */
            memcpy(mem + rgb, choice_gradient(pilot, n) + 3 * (15 - (2 * s + 1) * 6 / shades), 3);
            set_palette_range(g_screen, swatch_entry(first_entry(n) + s), 1, rgb);
        }
    stack_free(4);
}

/* Start choosing the colour of slot `which`. Nothing is drawn until paint_show_swatches. */
void paint_swatches_begin(gptr pilot, uint32_t which) {
    swatches = (struct swatches){.which = which, .chosen = STANDARD_COLORS, .number_before = U8(pilot + PILOT_COLORS + which)};
    memcpy(swatches.colors_before, mem + pilot + PILOT_PHOTO + 4, OWN_COLORS);
    for (int number; (number = choice_number(swatches.count)) >= 0; swatches.count++)
        if (number == swatches.number_before) swatches.chosen = swatches.count;
    int row = swatches.chosen / COLUMNS;
    swatches.top = row < rows_seen() ? 0 : row - rows_seen() + 1;
}

/* Show the swatches, or the panel without them. As the photos, they are only there while it is lit. */
void paint_show_swatches(gptr pilot, bool shown) {
    swatches.shown = shown;
    if (shown) swatch_palette(pilot);
    mechlab_draw_panel();
}

/* Once they are no longer on the screen: keep the chosen colour, or go back to the one before. */
void paint_swatches_end(gptr pilot, bool keep) {
    for (int i = 0; i < SWATCH_ENTRIES; i++) set_palette_range(g_screen, swatch_entry(i), 1, g_robot_palette + 3 * swatch_entry(i));
    if (keep) return;
    U8(pilot + PILOT_COLORS + swatches.which) = swatches.number_before;
    memcpy(mem + pilot + PILOT_PHOTO + 4, swatches.colors_before, OWN_COLORS);
}

/* Choose swatch `n`, and show the robot in that colour. False if there is none or it is chosen already. */
bool paint_swatches_select(gptr pilot, int n) {
    if (n < 0 || n >= swatches.count || n == swatches.chosen) return false;
    swatches.chosen = n;
    int row = n / COLUMNS;
    if (row < swatches.top || row >= swatches.top + rows_seen()) {
        swatches.top = row < swatches.top ? row : row - rows_seen() + 1;
        swatch_palette(pilot);
    }
    take_choice(pilot);
    mechlab_draw_panel();
    return true;
}

/* Move on by so many swatches or rows. */
bool paint_swatches_move(gptr pilot, int columns, int rows) {
    int to = swatches.chosen + columns + rows * COLUMNS;
    if (rows > 0 && to >= swatches.count && swatches.chosen / COLUMNS < swatch_rows() - 1) to = swatches.count - 1;       /* a shorter row */
    return paint_swatches_select(pilot, to);
}

/* The same for steps of the mouse's wheel: rows, unless there is only one. */
bool paint_swatches_scroll(gptr pilot, int steps) {
    return swatch_rows() > 1 ? paint_swatches_move(pilot, 0, steps) : paint_swatches_move(pilot, steps, 0);
}

enum { SWATCH_PITCH = 15, SWATCH_WIDTH = 13, SWATCH_GAP = 4, SWATCH_X = 160 - COLUMNS * SWATCH_PITCH / 2 + 1, SWATCH_MIDDLE = 168 };
static int32_t swatch_height(void) { return rows_seen() == 1 ? 24 : 16; }
static int32_t swatches_height(void) { return rows_seen() * (swatch_height() + SWATCH_GAP) - SWATCH_GAP; }
static int32_t swatch_x(int n) { return SWATCH_X + n % COLUMNS * SWATCH_PITCH; }
static int32_t swatch_y(int n) {
    return SWATCH_MIDDLE - swatches_height() / 2 + (n / COLUMNS - swatches.top) * (swatch_height() + SWATCH_GAP);
}

/* The first of those that are seen, and the one after the last. */
static int first_seen(void) { return swatches.top * COLUMNS; }
static int end_seen(void) {
    int end = first_seen() + rows_seen() * COLUMNS;
    return end < swatches.count ? end : swatches.count;
}

/* The middle of the chosen swatch. */
int32_t paint_swatch_x(void) { return swatch_x(swatches.chosen) + SWATCH_WIDTH / 2; }

/* The swatch at a place on the screen, with half of the gap around it; -1 = none. */
int paint_swatch_at(int32_t x, int32_t y) {
    for (int n = first_seen(); n < end_seen(); n++) {
        int32_t dx = x - swatch_x(n) + 1, dy = y - swatch_y(n) + SWATCH_GAP / 2;
        if (dx >= 0 && dx < SWATCH_PITCH && dy >= 0 && dy < swatch_height() + SWATCH_GAP) return n;
    }
    return -1;
}

static void fill(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t color) {
    screen_fill_rect(g_screen, (uint32_t)x, (uint32_t)y, (uint32_t)(x + width), (uint32_t)(y + height), color);
}

/* Draw them, each from bright to dark, the chosen one in a frame that pulses. With more rows than are seen, a bar on the
   right shows which ones these are. */
void paint_draw_swatches(void) {
    enum { BAR_X = 292, BAR_WIDTH = 2, BAR = 0xE2, BAR_SEEN = 0xE6 };
    if (!swatches.shown) return;
    int shades = swatch_shades(), rows = swatch_rows();
    int32_t height = swatch_height();
    for (int n = first_seen(); n < end_seen(); n++) {
        int32_t x = swatch_x(n), y = swatch_y(n);
        if (n == swatches.chosen) fill(x - 2, y - 2, SWATCH_WIDTH + 4, height + 4, PAINT_SELECTED);
        for (int s = 0; s < shades; s++)
            fill(x, y + s * height / shades, SWATCH_WIDTH, height / shades, swatch_entry(first_entry(n) + s));
    }
    if (rows <= ROWS) return;
    int32_t top = swatch_y(first_seen()), all = swatches_height();
    fill(BAR_X, top, BAR_WIDTH, all, BAR);
    fill(BAR_X, top + all * swatches.top / rows, BAR_WIDTH, all * ROWS / rows, BAR_SEEN);
}

/* The entry of the button that led here, for its line of text. */
int paint_swatch_button(void) { return (int)(swatches.which + 1) % SLOTS + 1; }

/* Add whose colour the chosen one is to that line; the standard ones are nobody's. */
void paint_swatch_info(char *text, uint32_t size) {
    int number = choice_number(swatches.chosen), level;
    size_t length = strlen(text);
    if (number < STANDARD_COLORS) return;
    if (number == STANDARD_COLORS) {
        snprintf(text + length, size - length, "\nYOUR OWN");
    } else {
        const struct owner *o = owner_of(number, &level);
        snprintf(text + length, size - length, "\nCOLORS OF %s, LEVEL %i", shown_name(o), level + 1);
    }
}

/* ---- buying -------------------------------------------------------------------------------------------- */

/* Offer `n`, from 0 on, of those that can still be bought; 0 = there are no more. A tournament entered since the last
   fight can have brought their owners back. */
static const struct owner *offer(gptr pilot, int n) {
    for (int i = 0; i < paints.offer_count; i++) {
        const struct owner *o = find_owner(paints.offers[i]);
        if (o && for_sale(pilot, o) && !n--) return o;
    }
    return 0;
}

int paint_offers(gptr pilot) {
    int count = 0;
    while (offer(pilot, count)) count++;
    return count;
}

/* What offer `n` costs: 1,000K, times the wins for each defeat of the pilot whose colours they are, times 1 (aluminum) to 4
   (heavy metal). They are those of the last time the player was in a tournament with that pilot, or else those that the pilot starts
   with. The portraits for new pilots and some hidden opponents have no fights: they count as having won as often as they lost. */
int32_t paint_price(gptr pilot, int n) {
    enum { BASE = 1000 };
    const struct owner *o = offer(pilot, n);
    int32_t wins = o ? o->wins : 0, losses = o ? o->losses : 0;
    for (int k = 0; o && k < MOST_OWNERS; k++) {
        if (strcmp(paints.records[k].name, o->name)) continue;
        wins = paints.records[k].wins[0] | paints.records[k].wins[1] << 8;
        losses = paints.records[k].losses[0] | paints.records[k].losses[1] << 8;
    }
    if (!wins && !losses) wins = 1;
    if (!losses) losses = 1;
    return BASE * (int32_t)(pilot_difficulty(pilot) + 1) * wins / losses;
}

bool paint_can_pay(gptr pilot, int n) { return paint_price(pilot, n) <= I32(pilot + PILOT_MONEY); }

const char *paint_offer_name(gptr pilot, int n) {
    const struct owner *o = offer(pilot, n);
    return o ? shown_name(o) : "";
}

/* The level that offer `n` is for, from 1 on. */
int paint_offer_level(gptr pilot, int n) {
    const struct owner *o = offer(pilot, n);
    return o ? owned_levels(o) + 1 : 0;
}

/* Buy the next level. The one after it is on offer then. */
void paint_buy(gptr pilot, int n) {
    const struct owner *o = offer(pilot, n);
    int i = 0;
    if (!o || !paint_can_pay(pilot, n)) return;
    int32_t price = paint_price(pilot, n);               /* before the offers change */
    while (i < paints.bought_count && strcmp(paints.bought[i], o->name)) i++;
    if (i >= MOST_OWNERS) return;
    if (i == paints.bought_count) {
        paints.levels[i] = (uint8_t)owned_levels(o);
        memcpy(paints.bought[i], o->name, NAME_SIZE);
        paints.bought_count++;
    }
    paints.levels[i]++;
    I32(pilot + PILOT_MONEY) -= price;
}

/* ---- drawing ------------------------------------------------------------------------------------------- */

enum { TITLE = 0x60, DETAIL = 0x61, LABEL = 0x46, NO_BACKGROUND = 0xFF };

static void draw_text(const char *text, int32_t x, int32_t y, uint32_t color) {
    snprintf(gstr(g_text_buffer), 100, "%s", text);
    font_draw_text(U32(g_font), g_text_buffer, x, y, color, NO_BACKGROUND);
}

/* Does the menu for the robot have the PAINT button? */
bool paint_has_button(void) { return FIXED && U8(g_lab_buying) && I16(g_mechlab_screen) == SCREEN_ROBOT; }

/* The button, at the right end of the panel: a copy of DONE at the left one, before that gets its text. */
void paint_draw_button(void) {
    enum { DONE_X = 24, DONE_Y = 146, WIDTH = 16, HEIGHT = 50 };
    for (uint32_t y = DONE_Y; y < DONE_Y + HEIGHT; y++) {
        gptr row = U32(g_frame_buffer) + y * 320 + DONE_X;
        gmemcpy(row + PAINT_DISTANCE, row, WIDTH);
        if (!U8(g_mechlab_enabled + PAINT)) disabled_shade(row + PAINT_DISTANCE, 0, WIDTH);
    }
}

void paint_draw_label(void) {
    enum { MIDDLE = 0x1D, LETTERS = 5, LINE = 6 };
    for (int i = 0; i < LETTERS; i++) {
        char letter[2] = {"PAINT"[i], 0};
        draw_text(letter, MIDDLE + PAINT_DISTANCE, 0x9C + i * LINE, LABEL);
    }
}

/* Beside the menu: whose colours are on offer. */
void paint_draw_details(gptr pilot) {
    enum { X = 0xCF, Y = 0x95, NAMES = Y + 9, LINE = 6, AVAILABLE = 0x1CE };
    int count = paint_offers(pilot);
    if (count) font_draw_text(U32(g_font), lang_string(AVAILABLE), X, Y, TITLE, NO_BACKGROUND);
    else draw_text("NONE ON OFFER", X, Y, TITLE);
    for (int i = 0; i < count; i++) draw_text(paint_offer_name(pilot, i), X, NAMES + i * LINE, DETAIL);
}

/* The line about the button, or in the menu about the selected offer. */
void paint_info(gptr pilot, char *text, uint32_t size) {
    if (I16(g_mechlab_screen) == SCREEN_PAINT)
        snprintf(text, size, "COLORS OF %s, LEVEL %i: %s%s", paint_offer_name(pilot, ENTRY - 1), paint_offer_level(pilot, ENTRY - 1),
                 gstr(money_format(paint_price(pilot, ENTRY - 1))), paint_can_pay(pilot, ENTRY - 1) ? "" : " - NOT ENOUGH MONEY");
    else if (paint_offers(pilot)) snprintf(text, size, "BUY THE COLORS OF OTHER PILOTS FOR YOUR ROBOT");
    else snprintf(text, size, "OTHER COLORS MAY BE ON OFFER AFTER THE NEXT FIGHT");
}

/* The menu: the photos of those whose colours are on offer, each in a photo slot. */
#define PHOTO_SLOT_SIZE 0x98
static gptr photos;                                     /* the slots, while the menu is there */
static bool photos_shown;
static gptr photo_slot(int i) { return photos + (uint32_t)i * PHOTO_SLOT_SIZE; }

/* Load the photos. They fade in and out with the panel, see paint_fade_photos. */
void paint_menu_begin(gptr pilot) {
    photos_shown = true;
    photos = mem_alloc(MOST_OFFERS * PHOTO_SLOT_SIZE);
    if (!photos) fatal_message(0xA7, __LINE__, 0x80C98 /* "mechlab.cpp" */);
    loading_begin();
    for (int i = 0; i < MOST_OFFERS; i++) {
        const struct owner *o = offer(pilot, i);
        photo_slot_clear(photo_slot(i));
        int32_t fd = o ? open_file(o->photos, ".PIC") : -1;
        if (fd == -1) continue;
        call_guest(w_lseek, (uint32_t)fd, (uint32_t)photo_position(fd, o->photo), 0, 0);
        photo_slot_read(photo_slot(i), fd);
        call_guest(w_close, (uint32_t)fd, 0, 0, 0);
    }
    loading_end();
}

void paint_menu_end(void) {
    for (int i = 0; i < MOST_OFFERS; i++) sprite_delete(photo_slot(i));
    call_guest(w_free, photos, 0, 0, 0);
    photos = 0;
    set_palette_range(g_screen, PAINT_SELECTED, 1, g_robot_palette + 3 * PAINT_SELECTED);
}

/* Where the photos are on the screen, and their pixels there; -1 = none. */
enum { PHOTOS_TOP = 147, PHOTOS_BOTTOM = 200 };
static int16_t photo_pixels[(PHOTOS_BOTTOM - PHOTOS_TOP) * SCREEN_PITCH];

/* Called for each step of a fade of the panel, before it is shown; 0 is lit and 64 dark. The panel fades by its own part of the
   palette, but the photos share their colours with the upper half of the screen, so the window fades them (vga_fade). */
void paint_fade_photos(int32_t level) {
    enum { DARK = 64, PANEL = 0xA8 };                    /* the colour that the panel fades to */
    static bool faded;
    if (photos && I16(g_mechlab_screen) == SCREEN_PAINT) {
        vga_fade(photo_pixels, PHOTOS_TOP, PHOTOS_BOTTOM, PANEL, level);
        faded = level;
    } else if (faded && level < DARK) {                  /* the step before has put another panel in their place */
        vga_fade(0, 0, 0, 0, 0);
        faded = false;
    }
}

/* The panel has faded out: the photos aren't drawn any more. */
void paint_photos_gone(void) {
    if (I16(g_mechlab_screen) == SCREEN_PAINT) photos_shown = false;
}

/* Which corner of a photo is kept when it is wider than its square. Most faces look to the right, below little hair. */
enum corner { TOP_RIGHT, TOP_LEFT, BOTTOM_RIGHT };
static enum corner corner_to_keep(const struct owner *o) {
    static const struct { const char *name; enum corner corner; } others[] = {
        {"Prince Vassar", TOP_LEFT}, {"Nathaniel", TOP_LEFT}, {"ICEMAN", TOP_LEFT}, {"Ian Tavares", TOP_LEFT},
        {"PORTRAIT 2", TOP_LEFT}, {"Raven", TOP_LEFT}, {"Jean Paul", BOTTOM_RIGHT},
    };
    for (size_t i = 0; i < sizeof others / sizeof others[0]; i++)
        if (!strcmp(o->name, others[i].name)) return others[i].corner;
    return TOP_RIGHT;
}

/* Draw a photo into a square. One that is wider keeps this corner; one that isn't is placed about as the game does it in the
   simulator, but without a gap above or below. */
static void draw_photo(gptr slot, enum corner corner, int32_t left, int32_t top, int32_t right, int32_t bottom) {
    enum { PHOTO_Y = 5 };                                /* where the simulator has it */
    gptr sprite = U32(slot);
    if (!sprite) return;
    int32_t width = I16(sprite + SPRITE_WIDTH), rest = bottom - I16(sprite + SPRITE_HEIGHT);
    int32_t x = left, y = top + PHOTO_Y + I16(sprite + SPRITE_Y);
    if (width > right - left) x = corner == TOP_LEFT ? left : right - width, y = corner == BOTTOM_RIGHT ? rest : top;
    if (y > top) y = top;
    if (y < rest) y = rest;                              /* also one that isn't as high as the square */
    U16(g_clip) = (uint16_t)left;
    U16(g_clip + 2) = (uint16_t)top;
    U16(g_clip + 4) = (uint16_t)right;
    U16(g_clip + 6) = (uint16_t)bottom;
    photo_slot_draw(slot, x - I16(sprite + SPRITE_X), y - I16(sprite + SPRITE_Y));
    U16(g_clip) = U16(g_clip + 2) = 0;
    U16(g_clip + 4) = 320;
    U16(g_clip + 6) = 200;
}

/* Draw them, cut to the same size and with the selected one on a background that pulses, as in the simulator. */
void paint_draw_offers(gptr pilot) {
    enum { WIDTH = 56 };
    static uint8_t panel[sizeof photo_pixels / sizeof photo_pixels[0]];
    gptr pixels = U32(g_frame_buffer) + PHOTOS_TOP * SCREEN_PITCH;
    int count = photos && photos_shown ? paint_offers(pilot) : 0;
    if (!count) return;
    memcpy(panel, mem + pixels, sizeof panel);
    U16(g_draw_flags) = 0;
    for (int i = 0; i < count; i++) {
        int32_t x = paint_offer_x(i, count) - WIDTH / 2;
        if (i == ENTRY - 1) screen_fill_rect(g_screen, (uint32_t)x, PHOTOS_TOP, (uint32_t)(x + WIDTH), PHOTOS_BOTTOM, PAINT_SELECTED);
        draw_photo(photo_slot(i), corner_to_keep(offer(pilot, i)), x, PHOTOS_TOP, x + WIDTH, PHOTOS_BOTTOM);
    }
    for (uint32_t i = 0; i < sizeof panel; i++) photo_pixels[i] = U8(pixels + i) == panel[i] ? -1 : U8(pixels + i);
}

/* Show the robot in the colours of offer `n`, until it is shown again. */
void paint_preview(gptr pilot, int n) {
    const struct owner *o = offer(pilot, n);
    gptr numbers = pilot + PILOT_COLORS, colors = pilot + PILOT_PHOTO + 4;
    uint8_t numbers_before[SLOTS], colors_before[OWN_COLORS];
    if (!o) return;
    memcpy(numbers_before, mem + numbers, SLOTS);
    memcpy(colors_before, mem + colors, OWN_COLORS);
    gmemset(numbers, STANDARD_COLORS, SLOTS);
    int level = owned_levels(o);                         /* the next one */
    for (uint32_t which = 0; which < SLOTS; which++)
        memcpy(mem + colors + which * GRADIENT, o->colors + gradient_at(which, level), GRADIENT);
    robot_palette_build(pilot, 0);
    memcpy(mem + numbers, numbers_before, SLOTS);
    memcpy(mem + colors, colors_before, OWN_COLORS);
    U8(g_lab_colors_new) = 1;
}
