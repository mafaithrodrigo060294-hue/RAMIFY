#include "rendering.h"

#include "fog_of_war.h"
#include "maze_generation.h"

#include <math.h>
#include <stddef.h>

static const Color COLOR_MAZE_FLOOR = { 18, 18, 22, 255 };
static const Color COLOR_MAZE_WALL = { 255, 128, 48, 255 };
static const Color COLOR_CONNECTOR = { 72, 224, 220, 255 };
static const Color COLOR_GOLD = { 246, 190, 63, 255 };
static const Color COLOR_SILVER = { 190, 198, 205, 255 };
static const Color COLOR_GREEN = { 38, 142, 92, 255 };
static const Color COLOR_BLUE = { 70, 160, 255, 255 };

static void draw_pixel(float x, float y, float scale, Color color) {
    DrawRectangle((int)x, (int)y, (int)ceilf(scale), (int)ceilf(scale), color);
}

static void draw_pixel_rect(float x, float y, float scale, int px, int py,
                            int width, int height, Color color) {
    DrawRectangle((int)(x + (float)px * scale),
                  (int)(y + (float)py * scale),
                  (int)ceilf((float)width * scale),
                  (int)ceilf((float)height * scale), color);
}

static void draw_lancelot(Vector2 center, float scale, float time_seconds,
                          bool moving) {
    float x = center.x - 8.0f * scale;
    float y = center.y - 8.0f * scale;
    float bob = moving ? sinf(time_seconds * 18.0f) * scale * 0.45f :
                         sinf(time_seconds * 3.0f) * scale * 0.15f;
    y += bob;

    DrawCircleV(center, 8.8f * scale, (Color){ 246, 190, 63, 35 });
    DrawCircleLines((int)center.x, (int)center.y, 8.3f * scale, COLOR_GOLD);

    /* Gold helmet, black visor, silver armor, and the cross from the board. */
    draw_pixel_rect(x, y, scale, 5, 1, 6, 2, COLOR_GOLD);
    draw_pixel_rect(x, y, scale, 4, 3, 8, 3, (Color){ 224, 167, 37, 255 });
    draw_pixel_rect(x, y, scale, 5, 4, 6, 2, (Color){ 26, 24, 22, 255 });
    draw_pixel_rect(x, y, scale, 7, 4, 2, 1, (Color){ 255, 227, 169, 255 });
    draw_pixel_rect(x, y, scale, 4, 7, 8, 4, COLOR_SILVER);
    draw_pixel_rect(x, y, scale, 3, 8, 2, 3, COLOR_GOLD);
    draw_pixel_rect(x, y, scale, 11, 8, 2, 3, COLOR_GOLD);
    draw_pixel_rect(x, y, scale, 7, 7, 2, 4, COLOR_GOLD);
    draw_pixel_rect(x, y, scale, 6, 8, 4, 1, COLOR_GOLD);
    draw_pixel_rect(x, y, scale, 5, 12, 2, 3, (Color){ 65, 73, 82, 255 });
    draw_pixel_rect(x, y, scale, 9, 12, 2, 3, (Color){ 65, 73, 82, 255 });
    draw_pixel_rect(x, y, scale, 4, 15, 4, 1, (Color){ 30, 30, 34, 255 });
    draw_pixel_rect(x, y, scale, 8, 15, 4, 1, (Color){ 30, 30, 34, 255 });

    /* Sword is drawn on the left, matching the approved concept-board render. */
    draw_pixel_rect(x, y, scale, 1, 4, 1, 8, (Color){ 220, 229, 235, 255 });
    draw_pixel_rect(x, y, scale, 0, 11, 3, 1, COLOR_GOLD);
    draw_pixel_rect(x, y, scale, 1, 12, 1, 2, (Color){ 107, 67, 35, 255 });
}

static void draw_archivist(Vector2 center, float scale, float time_seconds,
                           bool moving) {
    float x = center.x - 8.0f * scale;
    float y = center.y - 8.0f * scale;
    float bob = moving ? sinf(time_seconds * 20.0f) * scale * 0.55f :
                         sinf(time_seconds * 2.5f) * scale * 0.2f;
    y += bob;

    DrawCircleV(center, 7.3f * scale, (Color){ 70, 160, 255, 30 });
    DrawCircleLines((int)center.x, (int)center.y, 7.4f * scale, COLOR_BLUE);

    /* Cloak and hood. The dark face keeps the figure mysterious. */
    draw_pixel_rect(x, y, scale, 4, 5, 8, 8, (Color){ 20, 96, 80, 255 });
    draw_pixel_rect(x, y, scale, 3, 7, 10, 5, (Color){ 18, 111, 88, 255 });
    draw_pixel_rect(x, y, scale, 5, 2, 7, 5, (Color){ 11, 103, 92, 255 });
    draw_pixel_rect(x, y, scale, 6, 4, 5, 3, (Color){ 22, 34, 32, 255 });
    draw_pixel_rect(x, y, scale, 8, 5, 2, 1, (Color){ 241, 177, 80, 255 });
    draw_pixel_rect(x, y, scale, 6, 12, 3, 3, (Color){ 115, 72, 42, 255 });
    draw_pixel_rect(x, y, scale, 10, 12, 3, 3, (Color){ 115, 72, 42, 255 });
    draw_pixel_rect(x, y, scale, 5, 15, 4, 1, (Color){ 55, 38, 26, 255 });
    draw_pixel_rect(x, y, scale, 10, 15, 4, 1, (Color){ 55, 38, 26, 255 });

    /* Brown book under the left arm. */
    draw_pixel_rect(x, y, scale, 1, 9, 4, 4, (Color){ 110, 61, 34, 255 });
    draw_pixel_rect(x, y, scale, 2, 10, 2, 2, (Color){ 190, 136, 68, 255 });

    /* Blue torch and flame on the right. */
    draw_pixel_rect(x, y, scale, 13, 5, 1, 7, (Color){ 113, 72, 42, 255 });
    draw_pixel_rect(x, y, scale, 12, 3, 3, 3, COLOR_BLUE);
    DrawTriangle((Vector2){ x + 13.5f * scale, y + 0.5f * scale },
                 (Vector2){ x + 11.5f * scale, y + 4.0f * scale },
                 (Vector2){ x + 15.5f * scale, y + 4.0f * scale },
                 (Color){ 116, 205, 255, 255 });
}

static void draw_orc(Vector2 center, float scale, float time_seconds,
                     bool moving) {
    float x = center.x - 8.0f * scale;
    float y = center.y - 8.0f * scale;
    float step = moving ? sinf(time_seconds * 19.0f) * scale : 0.0f;

    /* Pixel-art orc approximation based on the green enemy in the concept board. */
    draw_pixel_rect(x, y, scale, 2, 7, 12, 7, (Color){ 36, 111, 49, 255 });
    draw_pixel_rect(x, y, scale, 4, 3, 8, 7, (Color){ 63, 158, 67, 255 });
    draw_pixel_rect(x, y, scale, 3, 4, 10, 5, (Color){ 66, 169, 73, 255 });
    draw_pixel_rect(x, y, scale, 4, 5, 2, 2, WHITE);
    draw_pixel_rect(x, y, scale, 10, 5, 2, 2, WHITE);
    draw_pixel_rect(x, y, scale, 5, 6, 1, 1, BLACK);
    draw_pixel_rect(x, y, scale, 10, 6, 1, 1, BLACK);
    draw_pixel_rect(x, y, scale, 6, 8, 4, 1, (Color){ 93, 25, 30, 255 });
    draw_pixel_rect(x, y, scale, 6, 9, 1, 1, (Color){ 238, 231, 198, 255 });
    draw_pixel_rect(x, y, scale, 9, 9, 1, 1, (Color){ 238, 231, 198, 255 });
    draw_pixel_rect(x, y, scale, 3, 2, 2, 2, COLOR_GOLD);
    draw_pixel_rect(x, y, scale, 11, 2, 2, 2, COLOR_GOLD);
    draw_pixel_rect(x, y, scale, 4, 1, 1, 2, (Color){ 239, 224, 181, 255 });
    draw_pixel_rect(x, y, scale, 11, 1, 1, 2, (Color){ 239, 224, 181, 255 });
    draw_pixel_rect(x + step, y, scale, 3, 13, 3, 3, (Color){ 71, 48, 32, 255 });
    draw_pixel_rect(x - step, y, scale, 10, 13, 3, 3, (Color){ 71, 48, 32, 255 });
}

static void draw_heart(float x, float y, float size, Color color) {
    DrawCircle((int)(x + size * 0.30f), (int)(y + size * 0.30f), size * 0.30f, color);
    DrawCircle((int)(x + size * 0.70f), (int)(y + size * 0.30f), size * 0.30f, color);
    DrawTriangle((Vector2){ x, y + size * 0.34f },
                 (Vector2){ x + size, y + size * 0.34f },
                 (Vector2){ x + size * 0.50f, y + size }, color);
}

static void draw_chest(float x, float y, float size, bool opened) {
    float body_y = opened ? y + size * 0.38f : y + size * 0.28f;
    DrawRectangle((int)(x + size * 0.12f), (int)body_y,
                  (int)(size * 0.76f), (int)(size * 0.53f),
                  (Color){ 119, 62, 31, 255 });
    DrawRectangleLinesEx((Rectangle){ x + size * 0.12f, body_y,
                                      size * 0.76f, size * 0.53f },
                         fmaxf(1.0f, size * 0.05f), (Color){ 232, 169, 64, 255 });
    DrawRectangle((int)(x + size * 0.12f), (int)(y + size * 0.20f),
                  (int)(size * 0.76f), (int)(size * 0.22f),
                  (Color){ 156, 78, 35, 255 });
    DrawRectangle((int)(x + size * 0.45f), (int)(y + size * 0.32f),
                  (int)(size * 0.12f), (int)(size * 0.18f), COLOR_GOLD);
    if (opened) {
        DrawRectangle((int)(x + size * 0.20f), (int)(y + size * 0.02f),
                      (int)(size * 0.60f), (int)(size * 0.16f),
                      (Color){ 202, 137, 52, 255 });
    } else {
        DrawCircle((int)(x + size * 0.50f), (int)(y + size * 0.47f),
                   size * 0.08f, (Color){ 255, 216, 95, 255 });
        DrawRectangle((int)(x + size * 0.48f), (int)(y + size * 0.48f),
                      (int)(size * 0.04f), (int)(size * 0.21f),
                      (Color){ 255, 216, 95, 255 });
    }
}

static void draw_exit_door(float x, float y, float size, bool unlocked) {
    DrawRectangle((int)(x + size * 0.18f), (int)(y + size * 0.08f),
                  (int)(size * 0.64f), (int)(size * 0.84f),
                  (Color){ 104, 54, 32, 255 });
    DrawRectangleLinesEx((Rectangle){ x + size * 0.18f, y + size * 0.08f,
                                      size * 0.64f, size * 0.84f },
                         fmaxf(1.0f, size * 0.05f), (Color){ 210, 149, 68, 255 });
    DrawCircle((int)(x + size * 0.68f), (int)(y + size * 0.54f),
               size * 0.055f, unlocked ? (Color){ 255, 220, 94, 255 } : GRAY);
    if (!unlocked) {
        DrawRectangleLinesEx((Rectangle){ x + size * 0.36f, y + size * 0.35f,
                                          size * 0.25f, size * 0.25f },
                             fmaxf(1.0f, size * 0.04f), (Color){ 218, 178, 91, 255 });
    }
}

void rendering_compute_layout(Game *game) {
    if (game == NULL || game->maze.rows <= 0 || game->maze.cols <= 0) return;

    /* Keep cells square and centered inside the inset dashed maze frame. */
    const float available_width = 1520.0f;
    const float available_height = 820.0f;
    float by_width = available_width / (float)game->maze.cols;
    float by_height = available_height / (float)game->maze.rows;
    game->cell_size = fminf(by_width, by_height);
    float maze_width = (float)game->maze.cols * game->cell_size;
    float maze_height = (float)game->maze.rows * game->cell_size;
    game->maze_origin_x = (float)SCREEN_WIDTH * 0.5f - maze_width * 0.5f;
    game->maze_origin_y = (float)SCREEN_HEIGHT * 0.5f - maze_height * 0.5f;
}

void rendering_draw_character_preview(CharacterType character, Vector2 center,
                                      float pixel_scale, float time_seconds,
                                      bool selected) {
    if (selected) {
        Color glow = (character == CHARACTER_LANCELOT) ? COLOR_GOLD : COLOR_BLUE;
        DrawRectangleRounded((Rectangle){ center.x - 84.0f * pixel_scale / 8.0f,
                                          center.y - 93.0f * pixel_scale / 8.0f,
                                          168.0f * pixel_scale / 8.0f,
                                          186.0f * pixel_scale / 8.0f },
                             0.08f, 8, (Color){ glow.r, glow.g, glow.b, 35 });
        DrawRectangleRoundedLinesEx((Rectangle){ center.x - 84.0f * pixel_scale / 8.0f,
                                                center.y - 93.0f * pixel_scale / 8.0f,
                                                168.0f * pixel_scale / 8.0f,
                                                186.0f * pixel_scale / 8.0f },
                                   0.08f, 8, 3.0f, glow);
    }
    if (character == CHARACTER_LANCELOT) {
        draw_lancelot(center, pixel_scale, time_seconds, false);
    } else {
        draw_archivist(center, pixel_scale, time_seconds, false);
    }
}

void rendering_draw_world(const Game *game, bool draw_entities,
                          bool draw_fog, int visible_carve_events) {
    if (game == NULL) return;
    BeginMode2D(game->camera);

    const float cell = game->cell_size;
    for (int row = 0; row < game->maze.rows; ++row) {
        for (int col = 0; col < game->maze.cols; ++col) {
            const MazeCell *maze_cell = &game->maze.cells[row][col];
            if (!maze_cell->valid) continue;

            float x = game->maze_origin_x + (float)col * cell;
            float y = game->maze_origin_y + (float)row * cell;
            DrawRectangle((int)x, (int)y, (int)ceilf(cell), (int)ceilf(cell),
                          COLOR_MAZE_FLOOR);

            for (int d = 0; d < 4; ++d) {
                Direction direction = (Direction)d;
                uint16_t event_order = maze_cell->edge_order[d];
                bool opened_in_animation = event_order > 0 &&
                                           event_order <= visible_carve_events;
                bool wall_present = (maze_cell->walls & (uint8_t)(1u << d)) != 0;
                if (!wall_present && !opened_in_animation) wall_present = true;
                if (wall_present) {
                    Vector2 start = { x, y };
                    Vector2 end = { x, y };
                    if (direction == DIR_UP) {
                        end.x += cell;
                    } else if (direction == DIR_RIGHT) {
                        start.x += cell;
                        end.x += cell;
                        end.y += cell;
                    } else if (direction == DIR_DOWN) {
                        start.y += cell;
                        end.x += cell;
                        end.y += cell;
                    } else if (direction == DIR_LEFT) {
                        end.y += cell;
                    }
                    DrawLineEx(start, end, fmaxf(1.0f, cell * 0.075f), COLOR_MAZE_WALL);
                } else if (maze_cell->connector_open & (uint8_t)(1u << d)) {
                    /* Cyan mark distinguishes the post-tree connection cuts. */
                    Vector2 center = { x + cell * 0.5f, y + cell * 0.5f };
                    Vector2 endpoint = {
                        center.x + (float)RAMIFY_DC[d] * cell * 0.28f,
                        center.y + (float)RAMIFY_DR[d] * cell * 0.28f
                    };
                    DrawLineEx(center, endpoint, fmaxf(1.0f, cell * 0.12f), COLOR_CONNECTOR);
                }
            }
        }
    }

    if (draw_entities) {
        bool fog_off = !draw_fog || !game->fog.enabled;
        int er = game->placement.exit_row;
        int ec = game->placement.exit_col;
        if (fog_off || fog_is_seen(&game->fog, er, ec)) {
            draw_exit_door(game->maze_origin_x + (float)ec * cell,
                           game->maze_origin_y + (float)er * cell,
                           cell, game->exit_unlocked);
        }

        int cr = game->placement.chest_row;
        int cc = game->placement.chest_col;
        if (fog_off || fog_is_seen(&game->fog, cr, cc)) {
            draw_chest(game->maze_origin_x + (float)cc * cell,
                       game->maze_origin_y + (float)cr * cell,
                       cell, game->chest_open);
        }

        for (int i = 0; i < ENEMY_COUNT; ++i) {
            const Enemy *enemy = &game->enemies[i];
            if (!fog_off && !fog_is_currently_visible(&game->fog,
                                                       enemy->row, enemy->col)) {
                continue;
            }
            Vector2 center = {
                game->maze_origin_x + (enemy->visual_col + 0.5f) * cell,
                game->maze_origin_y + (enemy->visual_row + 0.5f) * cell
            };
            draw_orc(center, cell * 0.052f, game->game_time,
                     enemy->moving || enemy->state == ENEMY_CHASING);
        }

        Vector2 player_center = {
            game->maze_origin_x + (game->player.visual_col + 0.5f) * cell,
            game->maze_origin_y + (game->player.visual_row + 0.5f) * cell
        };
        float pop_scale = 1.0f;
        if (game->player.respawn_pop_timer > 0.0f) {
            float t = 1.0f - game->player.respawn_pop_timer / 0.30f;
            pop_scale = 0.55f + 0.45f * t;
        }
        if (game->player.invulnerability_timer <= 0.0f ||
            ((int)(game->game_time * 12.0f) % 2) == 0) {
            float player_scale = cell * 0.052f * pop_scale;
            if (game->selected_character == CHARACTER_LANCELOT) {
                draw_lancelot(player_center, player_scale, game->game_time,
                              game->player.moving);
            } else {
                draw_archivist(player_center, player_scale, game->game_time,
                               game->player.moving);
            }
            if (game->player.respawn_pop_timer > 0.0f) {
                float ring_radius = cell * (0.25f + (0.30f - game->player.respawn_pop_timer) * 1.3f);
                Color ring = (game->selected_character == CHARACTER_LANCELOT) ?
                    (Color){ 255, 214, 94, 190 } : (Color){ 104, 190, 255, 190 };
                DrawCircleLines((int)player_center.x, (int)player_center.y,
                                ring_radius, ring);
            }
        }
    }

    if (draw_fog && game->fog.enabled) {
        /* Draw fog last so hidden enemies/entities cannot leak through. */
        for (int row = 0; row < game->maze.rows; ++row) {
            for (int col = 0; col < game->maze.cols; ++col) {
                if (!game->maze.cells[row][col].valid) continue;
                float x = game->maze_origin_x + (float)col * cell;
                float y = game->maze_origin_y + (float)row * cell;
                if (!fog_is_seen(&game->fog, row, col)) {
                    DrawRectangle((int)x, (int)y, (int)ceilf(cell),
                                  (int)ceilf(cell), BLACK);
                } else if (!fog_is_currently_visible(&game->fog, row, col)) {
                    DrawRectangle((int)x, (int)y, (int)ceilf(cell),
                                  (int)ceilf(cell), (Color){ 0, 0, 0, 150 });
                }
            }
        }
    }

    if (game->screen == SCREEN_GENERATING && game->visible_carve_events > 0) {
        int index = game->visible_carve_events - 1;
        if (index >= 0 && index < game->maze.event_count) {
            const MazeCarveEvent *event = &game->maze.events[index];
            float cx = game->maze_origin_x + ((float)event->col + 0.5f) * cell;
            float cy = game->maze_origin_y + ((float)event->row + 0.5f) * cell;
            DrawCircle((int)cx, (int)cy, fmaxf(2.0f, cell * 0.24f), RED);
            DrawCircleLines((int)cx, (int)cy, fmaxf(3.0f, cell * 0.31f), WHITE);
        }
    }

    EndMode2D();
}
