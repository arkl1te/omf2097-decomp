/* Smooth force fields in the Desert. Not part of the original.
 *
 * When a robot hits one of the two, it lights up in three ticks, stays like that for 22, and goes out in 10. For that it has only
 * five pictures, and the four darker ones are shown for 2 to 4 ticks each as it goes out: it does so in steps. When the arena has
 * been loaded, one more is made for every tick between two pictures, so that the light changes in every frame.
 *
 * The pixels of these pictures aren't colours, but how much brighter what is behind them gets. The pictures show the same rays, only
 * brighter or darker, so in between each pixel just goes from its light in one to its light in the other.
 *
 * The script stays as it is. The fight never sees any of this: what touches a robot looks for the colours of robots alone, which
 * light never makes of others, and a frame takes as long as before (draw_list_instead). */
#include <math.h>
#include <stdlib.h>

#include "fields.h"

enum { FIRST_FIELD = 20, FIELDS = 2 };                  /* animations of the arena: at the left, and at the right */
enum { PICTURES = 5, MOST_LETTERS = 20, MOST_TICKS = 100 };
enum { WIDTH = SCREEN_PITCH, HEIGHT = 200 };

/* The light of a pixel. The game's table (g_blend_table) has something else for 1, dark blue, so that is never drawn: it is what
   a pixel without any light has here, as it is one step below 2. */
enum { NOTHING = 0, NO_LIGHT = 1, LEAST = 2, MOST = 15 };

typedef uint8_t picture[HEIGHT][WIDTH];

/* When a picture is seen as it is. Between two of these moments the light goes from one to the other. */
struct moment { double tick; int32_t picture; };        /* -1 = no field */
enum { DARK = -1 };

static struct field {
    int32_t ticks;                      /* the length of its script */
    gptr instead[MOST_TICKS];           /* the sprite for each tick, 0 = the one of the script */
} fields[FIELDS];
static bool made;                       /* without a mistake; once, and then they are kept */
static bool there;                      /* the screen that is shown now is the Desert, and has them */

/* Find the moments in a script: a letter for each picture, with a number of ticks behind it. Each one is seen as it is in the
   middle of its time, and the longest, when the field is fully lit, all the time. So on average there is as much light as before.
   Returns their number, 0 if this isn't such a script. */
static int32_t script_read(const char *script, struct moment *moments, int32_t *ticks) {
    int32_t numbers[MOST_LETTERS], lengths[MOST_LETTERS], letters = 0, longest = 0, count = 0;
    for (const char *c = script; *c; c++) {
        if (*c < 'A' || *c > 'Z') continue;
        if (*c >= 'A' + PICTURES || letters == MOST_LETTERS) return 0;
        numbers[letters] = *c - 'A';
        lengths[letters] = atoi(c + 1);
        if (lengths[letters] <= 0) return 0;
        if (lengths[letters] > lengths[longest]) longest = letters;
        letters++;
    }
    *ticks = 0;
    moments[count++] = (struct moment){-1, DARK};
    for (int32_t i = 0; i < letters; i++) {
        double first = *ticks, last = first + lengths[i] - 1;
        if (i == longest) moments[count++] = (struct moment){first, numbers[i]}, moments[count++] = (struct moment){last, numbers[i]};
        else moments[count++] = (struct moment){(first + last) / 2, numbers[i]};
        *ticks += lengths[i];
    }
    moments[count++] = (struct moment){*ticks, DARK};
    return letters && *ticks <= MOST_TICKS ? count : 0;
}

static double light_of(uint8_t pixel) { return pixel == NOTHING ? NO_LIGHT : pixel; }

/* The picture at `part` (0..1) of the way from `a` to `b`. */
static void picture_between(picture a, picture b, double part, picture result) {
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            double from = light_of(a[y][x]), to = light_of(b[y][x]);
            int32_t light = (int32_t)lround(from + (to - from) * part);
            result[y][x] = (uint8_t)(light < LEAST ? NOTHING : light);
        }
}

static bool field_make(gptr button, struct field *f) {
    static picture pictures[PICTURES], dark, between;
    struct moment moments[MOST_LETTERS + 3];
    int32_t place = I16(button + BTN_X), count = script_read(gstr(U32(button + BTN_SCRIPT)), moments, &f->ticks);
    if (!count) return false;
    for (int32_t i = 0; i < PICTURES; i++) {
        gptr sprite = button + BTN_SPRITES + (uint32_t)i * 0x10;
        if (!U32(sprite + SPRITE_DATA)) return false;
        sprite_to_pixels(sprite, place, 0, pictures[i]);
        for (int32_t k = 0; k < WIDTH * HEIGHT; k++)
            if (pictures[i][k / WIDTH][k % WIDTH] == NO_LIGHT || pictures[i][k / WIDTH][k % WIDTH] > MOST) return false;
    }
    for (int32_t tick = 0, next = 1; tick < f->ticks; tick++) {
        while (moments[next].tick < tick) next++;
        const struct moment *a = &moments[next - 1], *b = &moments[next];
        if (b->tick == tick || a->picture == b->picture) continue;      /* the script has this one */
        picture_between(a->picture == DARK ? dark : pictures[a->picture], b->picture == DARK ? dark : pictures[b->picture],
                        (tick - a->tick) / (b->tick - a->tick), between);
        gptr sprite = mem_alloc(0x10);
        if (!sprite) return false;
        memset(mem + sprite, 0, 0x10);
        sprite_from_pixels(sprite_init(sprite), between[0], WIDTH, -place, 0, WIDTH, HEIGHT);
        if (!U32(sprite + SPRITE_DATA)) return false;
        f->instead[tick] = sprite;
    }
    return true;
}

/* The Desert has just been loaded. */
void fields_prepare(gptr screen) {
    enum { LOADED = 0x40 };
    static bool tried;
    if (!FIXED) return;
    for (int32_t i = 0; i < FIELDS; i++) {
        gptr button = BUTTON(screen, FIRST_FIELD + i);
        if (!(U8(button + BTN_STYLE) & LOADED) || U8(button + BTN_SPRITE_COUNT) != PICTURES || I16(button + BTN_Y)) return;
    }
    if (!tried) {
        tried = made = true;
        for (int32_t i = 0; i < FIELDS; i++) made = made && field_make(BUTTON(screen, FIRST_FIELD + i), &fields[i]);
    }
    there = made;
}

/* Another screen comes. */
void fields_leave(void) { there = false; }

/* What to show at a tick of the screen's animation `number` instead of `sprite`, which its script asks for; 0 = nothing else. */
gptr fields_picture(int32_t number, int32_t tick, gptr sprite) {
    int32_t i = number - FIRST_FIELD;
    if (!there || i < 0 || i >= FIELDS || tick < 0 || tick >= fields[i].ticks) return 0;
    gptr own = BUTTON(U32(g_buttons), number) + BTN_SPRITES;
    return sprite >= own && sprite < own + PICTURES * 0x10 ? fields[i].instead[tick] : 0;
}
