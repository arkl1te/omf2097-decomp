/* The photo from the fight that the news shows, with all the pixels of the frame it was taken from (newsphoto.c). Not part of
   the original. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { PHOTO_WIDTH = 140, PHOTO_HEIGHT = 100, PHOTO_X = 165, PHOTO_Y = 15 };    /* its place behind the speaker */
enum { PHOTO_ROBOT_COLORS = 96 };       /* the colours before this one stay, the others are grey */

void news_photo_take(int32_t x, int32_t y, int32_t scale);
void news_photo_show(void);
void news_photo_leave(void);

/* for the window */
bool news_photo_draw(uint32_t *window, const uint8_t *screen, int32_t left, int32_t top, int32_t *first, int32_t *last);
