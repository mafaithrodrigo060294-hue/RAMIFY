// Assigned member: Jhon Ray  |  Task: Player and enemy movement - enemy behaviour
#ifndef ENEMY_H
#define ENEMY_H

#include "game.h"

void enemy_init(Enemy *e, const Maze *m, Position home);
void enemies_reset(Game *g);               /* send everyone back home */
void enemies_update(Game *g, float dt);
void enemy_grid_pos(const Enemy *e, float *row, float *col);

#endif
