#include "enemy_ai.h"
#include "spawn_point.h"
#include "maze_generation.h"

#include <string.h>

static bool enemy_begin_step(Enemy *enemy, const Maze *maze,
                             int target_row, int target_col) {
    if (enemy == NULL || maze == NULL ||
        !maze_is_valid_cell(maze, target_row, target_col)) return false;
    if (spawn_bfs_distance(maze, enemy->row, enemy->col,
                           target_row, target_col) != 1) return false;

    enemy->target_row = target_row;
    enemy->target_col = target_col;
    enemy->move_progress = 0.0f;
    enemy->move_duration = 1.0f / ENEMY_SPEED;
    enemy->moving = true;
    if (target_row < enemy->row) enemy->facing = DIR_UP;
    else if (target_row > enemy->row) enemy->facing = DIR_DOWN;
    else if (target_col > enemy->col) enemy->facing = DIR_RIGHT;
    else enemy->facing = DIR_LEFT;
    return true;
}

void enemy_initialize(Enemy enemies[ENEMY_COUNT], const SpawnResult *placement) {
    if (enemies == NULL || placement == NULL) return;
    memset(enemies, 0, sizeof(Enemy) * ENEMY_COUNT);
    for (int i = 0; i < ENEMY_COUNT; ++i) {
        enemies[i].row = placement->enemy_rows[i];
        enemies[i].col = placement->enemy_cols[i];
        enemies[i].spawn_row = placement->enemy_rows[i];
        enemies[i].spawn_col = placement->enemy_cols[i];
        enemies[i].target_row = placement->enemy_rows[i];
        enemies[i].target_col = placement->enemy_cols[i];
        enemies[i].visual_row = (float)placement->enemy_rows[i];
        enemies[i].visual_col = (float)placement->enemy_cols[i];
        enemies[i].state = ENEMY_IDLE;
        enemies[i].facing = DIR_DOWN;
    }
}

void enemy_reset_to_spawn(Enemy enemies[ENEMY_COUNT]) {
    if (enemies == NULL) return;
    for (int i = 0; i < ENEMY_COUNT; ++i) {
        Enemy *enemy = &enemies[i];
        enemy->row = enemy->spawn_row;
        enemy->col = enemy->spawn_col;
        enemy->target_row = enemy->spawn_row;
        enemy->target_col = enemy->spawn_col;
        enemy->visual_row = (float)enemy->spawn_row;
        enemy->visual_col = (float)enemy->spawn_col;
        enemy->move_progress = 0.0f;
        enemy->moving = false;
        enemy->decision_timer = 0.0f;
        enemy->state = ENEMY_IDLE;
    }
}

void enemy_update_all(Enemy enemies[ENEMY_COUNT], const Maze *maze,
                      int player_row, int player_col, float delta_time) {
    if (enemies == NULL || maze == NULL) return;

    for (int i = 0; i < ENEMY_COUNT; ++i) {
        Enemy *enemy = &enemies[i];

        if (enemy->moving) {
            enemy->move_progress += delta_time / enemy->move_duration;
            if (enemy->move_progress >= 1.0f) {
                enemy->row = enemy->target_row;
                enemy->col = enemy->target_col;
                enemy->visual_row = (float)enemy->row;
                enemy->visual_col = (float)enemy->col;
                enemy->move_progress = 0.0f;
                enemy->moving = false;
                enemy->decision_timer = 0.0f;
            } else {
                float t = enemy->move_progress;
                enemy->visual_row = (float)enemy->row +
                    ((float)enemy->target_row - (float)enemy->row) * t;
                enemy->visual_col = (float)enemy->col +
                    ((float)enemy->target_col - (float)enemy->col) * t;
            }
            continue;
        }

        enemy->decision_timer -= delta_time;
        if (enemy->decision_timer > 0.0f) continue;
        enemy->decision_timer = 0.12f;

        int distance_to_player = spawn_bfs_distance(
            maze, enemy->row, enemy->col, player_row, player_col);
        int distance_from_home = spawn_bfs_distance(
            maze, enemy->spawn_row, enemy->spawn_col, enemy->row, enemy->col);

        if (enemy->state == ENEMY_IDLE && distance_to_player >= 0 &&
            distance_to_player <= 3) {
            enemy->state = ENEMY_CHASING;
        }

        if (enemy->state == ENEMY_CHASING) {
            /* A chase is limited to seven path cells from the enemy's home. */
            if (distance_from_home >= 7) {
                enemy->state = ENEMY_RETURNING;
            } else {
                int next_row = enemy->row;
                int next_col = enemy->col;
                if (spawn_bfs_next_step(maze, enemy->row, enemy->col,
                                        player_row, player_col,
                                        &next_row, &next_col)) {
                    int next_home_distance = spawn_bfs_distance(
                        maze, enemy->spawn_row, enemy->spawn_col,
                        next_row, next_col);
                    if (next_home_distance >= 0 && next_home_distance <= 7) {
                        enemy_begin_step(enemy, maze, next_row, next_col);
                    } else {
                        enemy->state = ENEMY_RETURNING;
                    }
                } else {
                    enemy->state = ENEMY_RETURNING;
                }
            }
        }

        if (enemy->state == ENEMY_RETURNING) {
            if (enemy->row == enemy->spawn_row && enemy->col == enemy->spawn_col) {
                enemy->state = ENEMY_IDLE;
            } else {
                int next_row = enemy->row;
                int next_col = enemy->col;
                if (spawn_bfs_next_step(maze, enemy->row, enemy->col,
                                        enemy->spawn_row, enemy->spawn_col,
                                        &next_row, &next_col)) {
                    enemy_begin_step(enemy, maze, next_row, next_col);
                } else {
                    enemy->state = ENEMY_IDLE;
                }
            }
        }
    }
}
