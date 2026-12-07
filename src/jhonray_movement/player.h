// Assigned member: Jhon Ray  |  Task: Player and enemy movement - player
#ifndef PLAYER_H
#define PLAYER_H

#include "game.h"

void  player_reset(Game *g);                           /* back to the spawn */
void  player_move(Game *g, const Maze *m, Direction dir);
bool  player_update(Game *g, float dt);  /* true when a new cell is reached */
bool  player_reached_exit(const Game *g);
bool  player_hit_enemy(const Game *g);
void  player_grid_pos(const Game *g, float *row, float *col);
float player_speed(const Game *g);

#endif
