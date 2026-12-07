// Assigned member: Kellie  |  Task: Fog of war (player to radius)
#ifndef FOG_H
#define FOG_H

#include "game.h"

int  player_radius(const Game *g);
void fog_reset(Game *g);
void fog_update(Game *g, int radius);
bool fog_is_visible(const Game *g, int r, int c);   /* ever revealed */
bool fog_in_light(const Game *g, int r, int c);     /* lit right now */
void fog_draw(const Game *g, float strength);       /* 0 = gone, 1 = full */
void fog_draw_light(const Game *g, Vector2 centre);

#endif
