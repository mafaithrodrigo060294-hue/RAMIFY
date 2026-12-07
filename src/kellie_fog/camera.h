// Assigned member: Kellie  |  Task: Fog of war (player to radius) - camera zoom
#ifndef CAMERA_H
#define CAMERA_H

#include "game.h"

void     view_layout(Game *g);                      /* cell size + position */
Vector2  view_point(const Game *g, float row, float col);
Camera2D view_camera(const Game *g, Vector2 focus, float amount, float max_zoom);

#endif
