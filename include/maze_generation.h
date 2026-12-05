// Faith
#ifndef RAMIFY_MAZE_GENERATION_H
#define RAMIFY_MAZE_GENERATION_H

#include "common.h"

/*
 * Builds the current level's valid-cell mask and its binary-tree maze.
 * Levels 1-10 use 50-cell-wide HELLOWORLD letter masks; later levels use
 * square masks. Binary-tree passages are generated first, then DSU adds only
 * the minimum extra edges needed to connect the resulting forest.
 */
bool maze_generate(Maze *maze, int level_number, uint32_t seed);

/* Query helpers shared by movement, BFS placement, and enemy navigation. */
bool maze_in_bounds(const Maze *maze, int row, int col);
bool maze_is_valid_cell(const Maze *maze, int row, int col);
bool maze_has_wall(const Maze *maze, int row, int col, Direction direction);
bool maze_is_open(const Maze *maze, int row, int col, Direction direction);
int maze_count_open_edges(const Maze *maze);
bool maze_validate_tree(const Maze *maze);

#endif /* RAMIFY_MAZE_GENERATION_H */
