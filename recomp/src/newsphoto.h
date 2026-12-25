/* The two pictures of the fight that the news show, with everything that the window has drawn in it (newsphoto.c). Not part of the original. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { PHOTO_WIDTH = 140, PHOTO_HEIGHT = 100, PHOTO_X = 165, PHOTO_Y = 15 };    /* its place behind the speaker */
enum { PHOTO_ROBOT_COLORS = 96 };       /* the colours before this one stay, the others are grey */

/* for the fight: the photo, and the last frame */
void news_photo_take(int32_t x, int32_t y, int32_t scale);
void news_photo_develop(void);
void news_photo_fight_ends(bool news);
extern bool news_photo_finds_robots;

/* for the news: first the last frame of the fight, of which a part moves behind the speaker, and then the photo */
void news_photo_all_grey(int32_t left, int32_t top);
void news_photo_moved(int32_t x, int32_t y);
void news_photo_show(void);
void news_photo_leave(void);

/* for the window */
bool news_photo_draw(uint32_t *window, const uint8_t *screen, int32_t left, int32_t top, int32_t *first, int32_t *last);
