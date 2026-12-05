#ifndef RAMIFY_ENEMY_AI_H
#define RAMIFY_ENEMY_AI_H

#include "common.h"

/* Initialize both enemies at the spawn points returned by April's module. */
void enemy_initialize(Enemy enemies[ENEMY_COUNT], const SpawnResult *placement);

/* Update idle/chase/return behavior. Enemies are non-blocking hazards. */
void enemy_update_all(Enemy enemies[ENEMY_COUNT], const Maze *maze,
                      int player_row, int player_col, float delta_time);

/* Restore enemies to their original positions after a player is caught. */
void enemy_reset_to_spawn(Enemy enemies[ENEMY_COUNT]);

#endif /* RAMIFY_ENEMY_AI_H */
