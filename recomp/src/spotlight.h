/* The spotlights that move over the robot and the building behind the main menu (spotlight.c). */
#pragma once
#include "guest.h"

void spotlight_prepare(gptr screen, gptr name);
void spotlight_leave(void);
void spotlight_note(int32_t number, gptr sprite);

/* for the window */
bool spotlight_draw(uint32_t *window, const uint8_t *screen, int32_t left, int32_t top, int32_t *first, int32_t *last);
