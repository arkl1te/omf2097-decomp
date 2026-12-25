/* The Stadium around the robots: its lamps, and the sky above the net of the roof (stadium.c, lamps.c, bulbs.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight */
void stadium_begin(void);
void stadium_stop(void);
void stadium_status_begin(void);
void stadium_status_end(void);
void stadium_slam(int32_t x, float strength);

/* for its picture (particles.c) */
bool stadium_there(void);
void stadium_time_goes_by(double part);

/* for what the window shows (particles.c, glide.c) */
void stadium_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last);
void stadium_scene_draw(uint32_t *window, int32_t left, int32_t top);
void stadium_scene_front_draw(uint32_t *window, int32_t left, int32_t top);
void stadium_dim(uint32_t *window, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last);

/* ---- between the files that draw it ---- */

#define STADIUM_FRAMES 48.0                             /* of a fight, in a second */

struct rgb { float r, g, b; };                          /* 0..255 */
struct rgb stadium_color(uint8_t color);                /* as the palette is now */
double stadium_between(double from, double to);         /* at random */
void stadium_put(int32_t u, int32_t v, struct rgb color, uint8_t glow);         /* at a step of the frame, of which a pixel has 4 by 4 */

/* lamps.c; `picture` is the arena without anything in it */
void lamps_begin(const uint8_t *picture);
void lamps_slam(bool left, float strength);
bool lamps_moving(void);
void lamps_move(float frames);
void lamps_draw(const uint8_t *picture);
float lamps_bent(int32_t side, float x);
float lamps_missing(bool left);                         /* how much of the light on this side has gone out, 0..1 */

/* bulbs.c; a side is 0 on the left, 1 on the right */
void bulbs_begin(const uint8_t *picture, const uint8_t *racks);
void bulb_loosen(int32_t side);
bool bulb_gone(int32_t x, int32_t y);
bool bulbs_falling(void);
void bulbs_move(float seconds);
void bulbs_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *covered, int32_t *first, int32_t *last);
