// Jhon Ray
#ifndef RAMIFY_PLAYER_MOVEMENT_H
#define RAMIFY_PLAYER_MOVEMENT_H

#include "common.h"

/* Initialize both the logical grid position and the smooth visual position. */
void player_initialize(Player *player, int spawn_row, int spawn_col);

/*
 * Reads WASD/arrow input and advances one grid edge smoothly. Input is read
 * every frame; a changed direction is applied at the next safe cell centre.
 * Returns true only when the player enters a new logical cell.
 */
bool player_update_movement(Player *player, const Maze *maze, float delta_time,
                            float cells_per_second,
                            int *entered_row, int *entered_col);

/* Put the player at the saved original spawn without clearing key/fog state. */
void player_respawn(Player *player);

#endif /* RAMIFY_PLAYER_MOVEMENT_H */
