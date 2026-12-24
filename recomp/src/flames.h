/* More pictures for the torches of the Fire Pit (flames.c). */
#pragma once
#include "guest.h"

void flames_prepare(gptr screen);
void flames_leave(void);
gptr flames_picture(int32_t number, int32_t tick, gptr sprite);
