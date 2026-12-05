// Kellie
#ifndef RAMIFY_FOG_OF_WAR_H
#define RAMIFY_FOG_OF_WAR_H

#include "common.h"

/* Clear exploration for a genuinely new level. */
void fog_reset(FogState *fog);

/* Recalculate current visibility and permanently add newly revealed cells. */
void fog_update(FogState *fog, const Maze *maze, int player_row,
                int player_col, int radius);

/* Character-specific radius from the agreed RAMIFY design. */
int fog_radius_for_character(CharacterType character);

bool fog_is_seen(const FogState *fog, int row, int col);
bool fog_is_currently_visible(const FogState *fog, int row, int col);
void fog_toggle(FogState *fog);

#endif /* RAMIFY_FOG_OF_WAR_H */
