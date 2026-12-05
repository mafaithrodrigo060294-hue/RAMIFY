// Jhylle
#ifndef RAMIFY_UI_H
#define RAMIFY_UI_H

#include "common.h"

/* UI navigation is keyboard-only. This function returns actions for game.c. */
UIAction ui_handle_input(Game *game);

/* Draw the current non-world screen or overlay. */
void ui_draw_screen(const Game *game);
void ui_draw_hud(const Game *game);
void ui_draw_generation_status(const Game *game);

#endif /* RAMIFY_UI_H */
