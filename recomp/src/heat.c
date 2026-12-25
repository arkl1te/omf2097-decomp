/* Robots that get hot as they are destroyed. Not part of the original.
 *
 * In the original a destroyed robot is there in its own colours until the explosion takes its place. Only when Kreissack is beaten,
 * colour hides that: it gets stronger until he explodes, stays for some ticks and fades. Here the body of each destroyed robot does
 * the same, in the colours of the explosion: red, orange, yellow and white.
 *
 * Its script says when it explodes: where it scatters as many pieces as only an explosion does (har_scatter), or up to some ticks
 * before that, with the first fireball. Only the colours of the picture change, before scripts add their flashes to them: the fight
 * never sees this. */
#include <math.h>

#include "har.h"
#include "heat.h"

/* Ticks: it is as hot as it gets with the last of HEATS, that of the impact, stays so for STAYS after the pieces have come, and is
   cold again after COOLS more. The last two are Kreissack's. */
enum { HEATS = 3, STAYS = 3, COOLS = 10 };
enum { COLORS = 47 };                   /* of a robot, from side * 48 + 1 on */

static double heat[2];                  /* 0..1 */

void heat_clear(void) { heat[0] = heat[1] = 0; }

/* How hot the robot is that has this colour of the palette. */
double heat_of_color(uint32_t color) { return color < 96 ? heat[color / 48] : 0; }

/* ---- when it explodes -------------------------------------------------------------------------------------- */

static bool is_small(char c) { return c >= 'a' && c <= 'z'; }
static bool is_digit(char c) { return c >= '0' && c <= '9'; }

/* The next part of a script, which is only read: a tag of one or two small letters with its number, without the sign, or a sprite
   (a capital letter) and for how many ticks it is shown. False at the end. For the tags see anim.c. */
bool script_next(const char **script, struct script_part *part) {
    static const char *const seconds[26] = {['m' - 'a'] = "acdgimnoprsuxy", ['u' - 'a'] = "abcdefghjlnrsz"};
    const char *s = *script;
    while (*s && !is_small(*s) && !(*s >= 'A' && *s <= 'Z')) s++;
    *part = (struct script_part){.first = *s};
    if (*s) s++;
    if (is_small(part->first)) {
        const char *known = seconds[part->first - 'a'];
        if (known ? is_small(*s) && strchr(known, *s) : is_small(*s) && strchr("abcjopsz", part->first)) part->second = *s++;
        while (*s == '+' || *s == '-' || *s == '=') s++;
    }
    for (; is_digit(*s); s++) part->number = part->number * 10 + (*s - '0');
    *script = s;
    return part->first;
}

/* The ticks of a script in which the robot explodes: of the impact, which is the first fireball right before the pieces are scattered
   if there is one, and of the pieces. False without an explosion. */
static bool explosion_find(const char *s, int32_t *impact, int32_t *pieces) {
    enum { FIREBALL = 55, LARGE_FIREBALL = 57 /* moves of every robot */, SOON = 4 /* ticks */ };
    int32_t tick = 0, object = 0, count = 0, fireball = -1;
    for (struct script_part part; script_next(&s, &part);) {
        if (is_small(part.first)) {
            if (part.first == 'm' && !part.second) object = part.number;
            if (part.first == 'm' && part.second == 'i') count = part.number;
            continue;
        }
        if (object == MOVE_SCRAP && count + 1 >= EXPLOSION) {
            *impact = fireball >= 0 && tick - fireball <= SOON ? fireball : tick;
            *pieces = tick;
            return true;
        }
        if ((object == FIREBALL || object == LARGE_FIREBALL) && (fireball < 0 || tick - fireball > SOON)) fireball = tick;
        tick += part.number;
        object = count = 0;
    }
    return false;
}

/* Whether it goes on with the script of its destruction, not still with that of a scrap before it, in which Gargoyle's victim explodes, too. */
static bool script_destroys(gptr har, gptr script) {
    gptr m = har_move(U32(har + HAR_OPPONENT)), victim = U32(m + MOVE_VICTIM);
    if (!script || !har_is_destroyed(har)) return false;
    return move_category(m) != CAT_DESTRUCTION || (victim && !strcmp(gstr(script), gstr(victim)));
}

static void heat_advance(uint32_t side) {
    gptr har = U32(g_player1 + 4 * side), script = U32(har_move(har) + MOVE_SCRIPT);
    int32_t tick = I32(har + HAR_TICK), impact, pieces;
    if (script_destroys(har, script) && explosion_find(gstr(script), &impact, &pieces) && tick <= pieces + STAYS) {
        double now = 1 - (double)(impact - tick) / HEATS;
        heat[side] = now < 0 ? 0 : now > 1 ? 1 : now;
    } else if ((heat[side] -= 1.0 / COOLS) < 0) {
        heat[side] = 0;
    }
}

/* ---- its colours ------------------------------------------------------------------------------------------- */

/* What glows, from dark red to white: the colours of the explosions, 0..63. */
static void glowing(double part, double rgb[3]) {
    static const double colors[][3] = {{20, 0, 0}, {47, 2, 0}, {63, 15, 0}, {63, 39, 0}, {63, 51, 6}, {63, 57, 27}, {63, 62, 50}};
    enum { LAST = sizeof colors / sizeof *colors - 1 };
    double at = (part < 0 ? 0 : part > 1 ? 1 : part) * LAST;
    int i = at >= LAST ? LAST - 1 : (int)at;
    for (int k = 0; k < 3; k++) rgb[k] = colors[i][k] + (colors[i + 1][k] - colors[i][k]) * (at - i);
}

static double light_of(uint32_t color) {
    gptr rgb = g_screen + SCREEN_PALETTE + 3 * color;
    return 0.3 * U8(rgb) + 0.59 * U8(rgb + 1) + 0.11 * U8(rgb + 2);
}

static void heat_color(uint32_t side) {
    const double SHADES = 0.65;         /* how much of the gradient light and dark parts of the robot are apart */
    double h = heat[side], mixed = h < 0.5 ? h * 2 : 1;     /* first it takes on the colours, then they get brighter */
    uint32_t first = side * 48 + 1;
    uint8_t colors[COLORS][3];
    double lightest = 1;
    for (uint32_t i = 0; i < COLORS; i++) lightest = fmax(lightest, light_of(first + i));
    for (uint32_t i = 0; i < COLORS; i++) {
        gptr own = g_screen + SCREEN_PALETTE + 3 * (first + i);
        double hot[3];
        glowing(light_of(first + i) / lightest * SHADES + h * h * (1 - SHADES), hot);
        for (uint32_t k = 0; k < 3; k++) colors[i][k] = (uint8_t)lround(U8(own + k) + (hot[k] - U8(own + k)) * mixed);
    }
    palette_work_set(g_screen, first, COLORS, colors);
}

/* A frame of the fight is about to be drawn. */
void heat_robots(void) {
    enum { PAUSED = 2, COLORS_CHANGE = 1 /* the setting */ };
    if (!FIXED || I32(g_fight_over) <= 0) {
        heat_clear();
        return;
    }
    for (uint32_t side = 0; side < 2; side++) {
        if (!(U8(g_replay_flags) & PAUSED)) heat_advance(side);
        if (heat[side] > 0 && U8(g_video_options) & COLORS_CHANGE) heat_color(side);
    }
}
