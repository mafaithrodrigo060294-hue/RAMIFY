// Jhon Ray
#include "player_movement.h"
#include "maze_generation.h"

#include <string.h>

static Direction read_direction_input(void) {
    /* Prefer a newly pressed key, then fall back to any key still held down. */
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) return DIR_UP;
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) return DIR_RIGHT;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) return DIR_DOWN;
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) return DIR_LEFT;

    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) return DIR_UP;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) return DIR_RIGHT;
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) return DIR_DOWN;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) return DIR_LEFT;
    return DIR_NONE;
}

static bool begin_step(Player *player, const Maze *maze, Direction direction,
                       float cells_per_second) {
    if (player == NULL || maze == NULL || direction == DIR_NONE ||
        cells_per_second <= 0.0f) return false;

    /* A movement step is an edge in the maze graph, not a pixel-space guess. */
    if (maze_has_wall(maze, player->row, player->col, direction)) return false;

    int target_row = player->row + RAMIFY_DR[direction];
    int target_col = player->col + RAMIFY_DC[direction];
    if (!maze_is_valid_cell(maze, target_row, target_col)) return false;

    player->target_row = target_row;
    player->target_col = target_col;
    player->move_progress = 0.0f;
    player->move_duration = 1.0f / cells_per_second;
    player->moving = true;
    player->facing = direction;
    return true;
}

void player_initialize(Player *player, int spawn_row, int spawn_col) {
    if (player == NULL) return;
    memset(player, 0, sizeof(*player));
    player->row = spawn_row;
    player->col = spawn_col;
    player->spawn_row = spawn_row;
    player->spawn_col = spawn_col;
    player->target_row = spawn_row;
    player->target_col = spawn_col;
    player->visual_row = (float)spawn_row;
    player->visual_col = (float)spawn_col;
    player->facing = DIR_DOWN;
    player->requested_direction = DIR_NONE;
}

bool player_update_movement(Player *player, const Maze *maze, float delta_time,
                            float cells_per_second,
                            int *entered_row, int *entered_col) {
    if (player == NULL || maze == NULL) return false;
    if (entered_row != NULL) *entered_row = player->row;
    if (entered_col != NULL) *entered_col = player->col;

    Direction input = read_direction_input();
    /* Direction intent is refreshed every frame, so the newest key wins. */
    player->requested_direction = input;

    if (player->invulnerability_timer > 0.0f) {
        player->invulnerability_timer -= delta_time;
        if (player->invulnerability_timer < 0.0f) player->invulnerability_timer = 0.0f;
    }
    if (player->respawn_pop_timer > 0.0f) {
        player->respawn_pop_timer -= delta_time;
        if (player->respawn_pop_timer < 0.0f) player->respawn_pop_timer = 0.0f;
    }

    bool entered_cell = false;
    if (player->moving) {
        player->move_progress += delta_time / player->move_duration;
        if (player->move_progress >= 1.0f) {
            player->row = player->target_row;
            player->col = player->target_col;
            player->visual_row = (float)player->row;
            player->visual_col = (float)player->col;
            player->move_progress = 0.0f;
            player->moving = false;
            entered_cell = true;
            if (entered_row != NULL) *entered_row = player->row;
            if (entered_col != NULL) *entered_col = player->col;
        } else {
            /* Smooth interpolation between cell centres, independent of FPS. */
            float t = player->move_progress;
            player->visual_row = (float)player->row +
                ((float)player->target_row - (float)player->row) * t;
            player->visual_col = (float)player->col +
                ((float)player->target_col - (float)player->col) * t;
        }
    }

    /*
     * A turn is applied at the first safe cell centre. The input direction is
     * updated immediately, but we never cut a diagonal through a maze wall.
     */
    if (!player->moving && player->requested_direction != DIR_NONE) {
        begin_step(player, maze, player->requested_direction, cells_per_second);
    }
    return entered_cell;
}

void player_respawn(Player *player) {
    if (player == NULL) return;
    player->row = player->spawn_row;
    player->col = player->spawn_col;
    player->target_row = player->spawn_row;
    player->target_col = player->spawn_col;
    player->visual_row = (float)player->spawn_row;
    player->visual_col = (float)player->spawn_col;
    player->moving = false;
    player->move_progress = 0.0f;
    player->requested_direction = DIR_NONE;
    player->invulnerability_timer = PLAYER_RESPAWN_PROTECT;
    player->respawn_pop_timer = 0.30f;
}
