#ifndef RAMIFY_RENDERING_H
#define RAMIFY_RENDERING_H

#include "common.h"

/* World rendering only; the UI/HUD is drawn separately in screen space. */
void rendering_compute_layout(Game *game);
void rendering_draw_world(const Game *game, bool draw_entities,
                          bool draw_fog, int visible_carve_events);
void rendering_draw_character_preview(CharacterType character, Vector2 center,
                                      float pixel_scale, float time_seconds,
                                      bool selected);

#endif /* RAMIFY_RENDERING_H */
