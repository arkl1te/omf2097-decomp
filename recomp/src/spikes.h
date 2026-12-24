/* More pictures for the spikes of the Danger Room (spikes.c). */
#pragma once
#include "guest.h"

void spikes_prepare(gptr screen);
void spikes_leave(void);
gptr spikes_picture(int32_t number, int32_t tick, gptr sprite);
