#ifndef RAMIFY_GAME_H
#define RAMIFY_GAME_H

#include "common.h"

bool game_initialize(Game *game);
void game_update(Game *game, float delta_time);
void game_draw(const Game *game);
void game_shutdown(Game *game);

#endif /* RAMIFY_GAME_H */
