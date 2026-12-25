/* The clouds of the Desert. Not part of the original, where they are painted on the arena's picture and never move.
 *
 * The sky has the colours 128 to 159, from dark to bright, so all of this is done with their numbers. It is taken apart into what
 * drifts and what stays. Down to row 58 there is one bank of clouds: whatever makes a pixel darker or brighter than its row is a cloud.
 * Below that is the evening light, which stays with the sun, and only the thin streaks in it move, more slowly, as they are farther away.
 * Everything in a layer has the same speed, so that the clouds keep their shape, and beyond the edges of the picture they are mirrored,
 * so that they never end. They swell and thin out a little on the way, and thin wisps pass below them, faster.
 *
 * The grain of the picture stays where it is: only what is left without it moves. */
#include <math.h>
#include <string.h>

#include "clouds.h"
#include "elements.h"

enum { WIDTH = 320, FIRST = 128, LAST = 159, ALL = WIDTH * CLOUD_ROWS };
enum { BANK_ENDS = 59 };                /* the row below its edge */

/* How it looks: pixels per second, and shades. */
#define BANK_SPEED 5.0
#define STREAKS_SPEED 1.8
#define WISPS_SPEED 9.0
#define WISPS 5.0f
#define SWELL 0.5f                      /* how much a cloud can get stronger or weaker */

static float painted[ALL];              /* the sky as the game has it; where the dunes are it goes on */
static float clouds[ALL];               /* the difference they make */
static float moves[CLOUD_ROWS];         /* how much of it does, by row: nothing at the edge of the bank, and where the sun is */
static float shades[ALL];

static float smooth(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }

/* The mean around a pixel, in the rows from `first` to `last`. */
static float mean(int32_t x, int32_t y, int32_t across, int32_t down, int32_t first, int32_t last) {
    float sum = 0;
    int32_t count = 0;
    for (int32_t v = y - down; v <= y + down; v++)
        for (int32_t u = x - across; u <= x + across; u++)
            if (u >= 0 && u < WIDTH && v >= first && v <= last) sum += painted[v * WIDTH + u], count++;
    return sum / (float)count;
}

void clouds_begin(const uint8_t *picture, const uint8_t *skyline) {
    for (int32_t x = 0; x < WIDTH; x++)
        for (int32_t y = 0; y < CLOUD_ROWS; y++) painted[y * WIDTH + x] = y < skyline[x] || !y ? picture[y * WIDTH + x] : painted[(y - 1) * WIDTH + x];
    for (int32_t y = 0; y < CLOUD_ROWS; y++) {
        bool bank = y < BANK_ENDS;
        int32_t first = bank ? 0 : BANK_ENDS + 2, last = bank ? BANK_ENDS - 1 : CLOUD_ROWS - 1;
        float row = mean(WIDTH / 2, y, WIDTH / 2, 0, 0, CLOUD_ROWS - 1);
        moves[y] = bank ? 1 - smooth((float)(y - 53) / 6) : smooth((float)(y - 63) / 6) * (1 - smooth((float)(y - 81) / 8));
        for (int32_t x = 0; x < WIDTH; x++)
            clouds[y * WIDTH + x] = moves[y] > 0 ? mean(x, y, 2, bank ? 1 : 0, first, last) - (bank ? row : mean(x, y, 6, 9, first, last)) : 0;
    }
}

/* The shades of the sky so many seconds after the start, with the wind to the right (1) or to the left (-1). */
const float *clouds_at(double seconds, int32_t way) {
    static struct { int32_t at, next; float part; } from[2][WIDTH];
    const double speeds[2] = {BANK_SPEED, STREAKS_SPEED};
    enum { PERIOD = 2 * WIDTH };
    for (int32_t k = 0; k < 2; k++)
        for (int32_t x = 0; x < WIDTH; x++) {
            double place = fmod(x - way * speeds[k] * seconds, PERIOD);
            if (place < 0) place += PERIOD;
            int32_t i = (int32_t)place % PERIOD, j = (i + 1) % PERIOD;
            from[k][x].at = i < WIDTH ? i : PERIOD - 1 - i, from[k][x].next = j < WIDTH ? j : PERIOD - 1 - j;
            from[k][x].part = (float)(place - floor(place));
        }
    const float LONG = 46, THIN = 7, SWELLS = 55;       /* pixels */
    float wisps = (float)fmod(way * WISPS_SPEED * seconds / LONG, 64), swells = (float)fmod(way * BANK_SPEED * seconds / SWELLS, 64), time = (float)seconds;
    for (int32_t y = 0; y < CLOUD_ROWS; y++) {
        int32_t k = y >= BANK_ENDS;
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t i = y * WIDTH + x;
            shades[i] = painted[i];
            if (moves[y] <= 0) continue;
            const float *row = &clouds[y * WIDTH];
            float cloud = row[from[k][x].at] * (1 - from[k][x].part) + row[from[k][x].next] * from[k][x].part;
            cloud *= 1 + SWELL * (2 * vapor_noise((float)x / SWELLS - swells, (float)y / 14 + time * 0.03f) - 1);
            if (!k) {
                float bend = 1.5f * vapor_noise((float)x / 90 - wisps * 0.5f, (float)y / 30 + 5);
                float wisp = vapor_noise((float)x / LONG - wisps, (float)y / THIN + bend + time * 0.02f);
                cloud += WISPS * (wisp - 0.5f) * (0.6f + 0.4f * smooth((float)y / 30));
            }
            float shade = painted[i] + moves[y] * (cloud - clouds[i]);
            shades[i] = shade < FIRST ? FIRST : shade > LAST ? LAST : shade;
        }
    }
    return shades;
}
