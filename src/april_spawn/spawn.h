// Assigned member: April  |  Task: Randomized player/enemy spawn point, exit, loot
#ifndef SPAWN_H
#define SPAWN_H

#include "game.h"

bool same_position(Position a, Position b);

/*
 * Breadth-first search. Fills dist[r * MAX_COLS + c] with the number of
 * steps from the nearest source (-1 = unreachable). `blocked` may be NULL.
 */
void bfs_distances(const Maze *m, const Position *sources, int source_count,
                   const bool *blocked, int *dist);

/* Places the player, exit, chest (key) and enemies. */
bool place_entities(Game *g);

#endif
