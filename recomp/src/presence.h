/* What Discord shows of the game: presence.c. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* What is on the screen. Each part of the game says so as it starts, or in every frame if the player can come back to it. */
enum scene { SCENE_START, SCENE_INTRO, SCENE_MENU, SCENE_SCORES, SCENE_CREDITS, SCENE_CHOOSING, SCENE_VERSUS, SCENE_FIGHT, SCENE_NEWS,
             SCENE_CHALLENGE, SCENE_SHOP, SCENE_LAB, SCENE_ENDING, SCENE_TOURNAMENT_ENDING };
void presence_scene(enum scene scene);

void presence_poll(uint64_t ms);        /* called often, with the time since the start of the program */
