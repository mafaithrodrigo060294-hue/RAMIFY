// Cedrix
#include "level.h"

#include "enemy_ai.h"
#include "fog_of_war.h"
#include "maze_generation.h"
#include "player_movement.h"
#include "rendering.h"
#include "spawn_point.h"

#include <time.h>

static uint32_t make_level_seed(int level_number, int attempt) {
    /*
     * Mix wall-clock time, raylib's high-resolution timer, level number,
     * retry count, and a process counter. The counter prevents two rapid
     * restarts from reusing the same seed within one wall-clock second.
     */
    static uint32_t request_counter = 0;
    uint64_t ticks = (uint64_t)time(NULL);
    uint64_t high_resolution_ticks = (uint64_t)(GetTime() * 1000000.0);
    request_counter++;

    uint32_t seed = (uint32_t)(ticks ^ (ticks >> 32));
    seed ^= (uint32_t)high_resolution_ticks;
    seed ^= (uint32_t)(high_resolution_ticks >> 32);
    seed ^= (uint32_t)level_number * 0x9E3779B9u;
    seed ^= (uint32_t)(attempt + 1) * 0x85EBCA6Bu;
    seed ^= request_counter * 0xC2B2AE35u;
    return seed ? seed : 0xA5A5A5A5u;
}

static void set_camera_for_whole_maze(Game *game) {
    Vector2 center = {
        game->maze_origin_x + (float)game->maze.cols * game->cell_size * 0.5f,
        game->maze_origin_y + (float)game->maze.rows * game->cell_size * 0.5f
    };
    game->camera.offset = (Vector2){ SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f };
    game->camera.target = center;
    game->camera.rotation = 0.0f;
    game->camera.zoom = 1.0f;
    game->camera_target_position = center;
    game->camera_target_zoom = 1.0f;
    game->camera_transition_elapsed = 0.0f;
    game->camera_transition_start_zoom = 1.0f;
    game->camera_transition_start_position = center;
}

bool level_start(Game *game, int level_number) {
    if (game == NULL || level_number < 1) return false;

    bool fog_was_enabled = game->fog.enabled;
    bool generated = false;
    Maze candidate_maze;
    SpawnResult selected_placement = { 0 };

    /*
     * Generate into a temporary maze. If all placement attempts fail, the
     * previous live level remains intact instead of being partially replaced.
     */
    for (int attempt = 0; attempt < 24 && !generated; ++attempt) {
        uint32_t seed = make_level_seed(level_number, attempt);
        if (!maze_generate(&candidate_maze, level_number, seed)) continue;
        if (!spawn_place_entities(&candidate_maze, &selected_placement,
                                  seed ^ 0x27D4EB2Du)) {
            continue;
        }
        generated = true;
    }
    if (!generated) return false;

    game->maze = candidate_maze;
    game->current_level = level_number;
    game->hearts = STARTING_HEARTS;
    game->chest_open = false;
    game->exit_unlocked = false;
    game->player.has_key = false;
    game->placement = selected_placement;

    player_initialize(&game->player, selected_placement.player_row,
                      selected_placement.player_col);
    enemy_initialize(game->enemies, &selected_placement);

    fog_reset(&game->fog);
    game->fog.enabled = fog_was_enabled;
    fog_update(&game->fog, &game->maze, game->player.row, game->player.col,
               fog_radius_for_character(game->selected_character));

    rendering_compute_layout(game);
    set_camera_for_whole_maze(game);

    game->notice_timer = 0.0f;
    game->running_sfx_timer = 0.0f;
    game->resume_after_carving = false;
    level_begin_carving(game, false, false);
    return true;
}

bool level_restart(Game *game) {
    if (game == NULL) return false;
    return level_start(game, game->current_level > 0 ? game->current_level : 1);
}

bool level_advance(Game *game) {
    if (game == NULL) return false;
    if (game->current_level > game->highest_cleared_level) {
        game->highest_cleared_level = game->current_level;
    }
    return level_start(game, game->current_level + 1);
}

void level_begin_carving(Game *game, bool slow_replay, bool return_to_play) {
    if (game == NULL) return;
    game->screen = SCREEN_GENERATING;
    game->slow_carve_replay = slow_replay;
    game->resume_after_carving = return_to_play;
    game->carve_elapsed = 0.0f;
    game->visible_carve_events = 0;
    game->carve_duration = slow_replay ? 18.0f : 5.7f;
    game->camera_transition_start_zoom = game->camera.zoom;
    game->camera_transition_start_position = game->camera.target;
}

bool level_update_carving(Game *game, float delta_time) {
    if (game == NULL) return true;
    game->carve_elapsed += delta_time;

    const int binary_count = game->maze.binary_event_count;
    const int connector_count = game->maze.connector_event_count;
    const int first_count = (binary_count < 8) ? binary_count : 8;

    float blank_time = game->slow_carve_replay ? 0.75f : 0.5f;
    float first_time = game->slow_carve_replay ? 4.0f : 1.5f;
    float remainder_time = game->slow_carve_replay ? 11.0f : 2.7f;
    float connector_time = game->slow_carve_replay ? 1.5f : 0.5f;
    float hold_time = game->slow_carve_replay ? 0.75f : 0.5f;

    int visible = 0;
    float elapsed = game->carve_elapsed;

    if (elapsed <= blank_time) {
        visible = 0;
    } else if (elapsed <= blank_time + first_time) {
        float t = (elapsed - blank_time) / first_time;
        visible = (int)(t * (float)first_count);
    } else if (elapsed <= blank_time + first_time + remainder_time) {
        int remaining = binary_count - first_count;
        float t = (elapsed - blank_time - first_time) / remainder_time;
        visible = first_count + (int)(t * (float)remaining);
    } else if (elapsed <= blank_time + first_time + remainder_time + connector_time) {
        float t = (elapsed - blank_time - first_time - remainder_time) / connector_time;
        visible = binary_count + (int)(t * (float)connector_count);
    } else {
        visible = game->maze.event_count;
    }

    if (visible < 0) visible = 0;
    if (visible > game->maze.event_count) visible = game->maze.event_count;
    game->visible_carve_events = visible;

    return elapsed >= blank_time + first_time + remainder_time + connector_time + hold_time;
}

bool level_update_camera(Game *game, float delta_time, bool zooming_in) {
    if (game == NULL) return true;

    if (game->camera_transition_elapsed == 0.0f) {
        game->camera_transition_start_zoom = game->camera.zoom;
        game->camera_transition_start_position = game->camera.target;
        if (zooming_in) {
            game->camera_target_position = (Vector2){
                game->maze_origin_x + ((float)game->player.col + 0.5f) * game->cell_size,
                game->maze_origin_y + ((float)game->player.row + 0.5f) * game->cell_size
            };
            game->camera_target_zoom = CAMERA_GAME_ZOOM;
        } else {
            game->camera_target_position = (Vector2){
                game->maze_origin_x + (float)game->maze.cols * game->cell_size * 0.5f,
                game->maze_origin_y + (float)game->maze.rows * game->cell_size * 0.5f
            };
            game->camera_target_zoom = 1.0f;
        }
    }

    game->camera_transition_elapsed += delta_time;
    float t = game->camera_transition_elapsed * CAMERA_TRANSITION_SPEED;
    if (t > 1.0f) t = 1.0f;
    float eased = t * t * (3.0f - 2.0f * t);

    game->camera.zoom = game->camera_transition_start_zoom +
        (game->camera_target_zoom - game->camera_transition_start_zoom) * eased;
    game->camera.target.x = game->camera_transition_start_position.x +
        (game->camera_target_position.x - game->camera_transition_start_position.x) * eased;
    game->camera.target.y = game->camera_transition_start_position.y +
        (game->camera_target_position.y - game->camera_transition_start_position.y) * eased;

    return t >= 1.0f;
}
