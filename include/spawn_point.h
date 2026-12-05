// April
#ifndef RAMIFY_SPAWN_POINT_H
#define RAMIFY_SPAWN_POINT_H

#include "common.h"

/*
 * Finds a tree diameter for the player/exit pair, then places the mandatory
 * chest on the best available side branch. Enemies prefer other side-branch
 * cells and are never placed next to the player spawn.
 */
bool spawn_place_entities(const Maze *maze, SpawnResult *result, uint32_t seed);

/* BFS utilities are also used by enemy AI. Distances count corridor edges. */
int spawn_bfs_distance(const Maze *maze, int start_row, int start_col,
                       int target_row, int target_col);
bool spawn_bfs_next_step(const Maze *maze, int start_row, int start_col,
                         int target_row, int target_col,
                         int *next_row, int *next_col);

#endif /* RAMIFY_SPAWN_POINT_H */
