// Cedrix
#ifndef RAMIFY_LEVEL_H
#define RAMIFY_LEVEL_H

#include "common.h"

/* Generate and initialize a fresh maze for the requested level number. */
bool level_start(Game *game, int level_number);

/* Restart the same level with a new seed and three hearts. */
bool level_restart(Game *game);

/* Advance only after the player confirms NEXT LEVEL on the YOU WON screen. */
bool level_advance(Game *game);

/* Start or replay the visible binary-tree carving sequence. */
void level_begin_carving(Game *game, bool slow_replay, bool return_to_play);

/* Update the time-based carving demonstration and report when it is done. */
bool level_update_carving(Game *game, float delta_time);

/* Update camera transitions for initial zoom-in and post-win zoom-out. */
bool level_update_camera(Game *game, float delta_time, bool zooming_in);

#endif /* RAMIFY_LEVEL_H */
