// April
#include "spawn_point.h"
#include "maze_generation.h"

#include <stdlib.h>
#include <string.h>

typedef struct BFSWorkspace {
    int distance[MAX_CELLS];
    int parent[MAX_CELLS];
    int queue[MAX_CELLS];
} BFSWorkspace;

typedef struct RandomState {
    uint32_t value;
} RandomState;

static uint32_t random_next(RandomState *rng) {
    uint32_t x = (rng->value == 0u) ? 0x9E3779B9u : rng->value;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng->value = x;
    return x;
}

static bool bfs_run(const Maze *maze, int start_row, int start_col,
                    BFSWorkspace *work) {
    if (maze == NULL || work == NULL ||
        !maze_is_valid_cell(maze, start_row, start_col)) return false;

    for (int i = 0; i < MAX_CELLS; ++i) {
        work->distance[i] = -1;
        work->parent[i] = -1;
    }

    int head = 0;
    int tail = 0;
    int start = maze_index(start_row, start_col);
    work->distance[start] = 0;
    work->queue[tail++] = start;

    while (head < tail) {
        int current = work->queue[head++];
        int row = current / MAX_COLS;
        int col = current % MAX_COLS;

        for (int d = 0; d < 4; ++d) {
            int nr = row + RAMIFY_DR[d];
            int nc = col + RAMIFY_DC[d];
            if (!maze_is_valid_cell(maze, nr, nc)) continue;
            if (maze_has_wall(maze, row, col, (Direction)d)) continue;

            int next = maze_index(nr, nc);
            if (work->distance[next] >= 0) continue;

            work->distance[next] = work->distance[current] + 1;
            work->parent[next] = current;
            work->queue[tail++] = next;
        }
    }
    return true;
}

static int choose_random_farthest(const Maze *maze, const BFSWorkspace *work,
                                  RandomState *rng) {
    int farthest_distance = -1;
    int tie_count = 0;
    int chosen = -1;

    for (int r = 0; r < maze->rows; ++r) {
        for (int c = 0; c < maze->cols; ++c) {
            if (!maze->cells[r][c].valid) continue;
            int index = maze_index(r, c);
            int distance = work->distance[index];
            if (distance > farthest_distance) {
                farthest_distance = distance;
                tie_count = 1;
                chosen = index;
            } else if (distance == farthest_distance && distance >= 0) {
                tie_count++;
                if ((int)(random_next(rng) % (uint32_t)tie_count) == 0) {
                    chosen = index;
                }
            }
        }
    }
    return chosen;
}

int spawn_bfs_distance(const Maze *maze, int start_row, int start_col,
                       int target_row, int target_col) {
    BFSWorkspace work;
    if (!maze_is_valid_cell(maze, target_row, target_col) ||
        !bfs_run(maze, start_row, start_col, &work)) return -1;
    return work.distance[maze_index(target_row, target_col)];
}

bool spawn_bfs_next_step(const Maze *maze, int start_row, int start_col,
                         int target_row, int target_col,
                         int *next_row, int *next_col) {
    if (next_row == NULL || next_col == NULL ||
        !maze_is_valid_cell(maze, target_row, target_col)) return false;

    BFSWorkspace work;
    if (!bfs_run(maze, start_row, start_col, &work)) return false;

    int start = maze_index(start_row, start_col);
    int current = maze_index(target_row, target_col);
    if (work.distance[current] < 0 || current == start) return false;

    /* Walk backward from the target until its parent is the start cell. */
    while (work.parent[current] != start && work.parent[current] >= 0) {
        current = work.parent[current];
    }
    if (work.parent[current] != start) return false;

    *next_row = current / MAX_COLS;
    *next_col = current % MAX_COLS;
    return true;
}

static bool is_on_path(bool path[MAX_ROWS][MAX_COLS], int row, int col) {
    return path[row][col];
}

bool spawn_place_entities(const Maze *maze, SpawnResult *result, uint32_t seed) {
    if (maze == NULL || result == NULL || maze->valid_cell_count < 5) return false;
    memset(result, 0, sizeof(*result));

    RandomState rng = { seed ? seed : 0x51A7E123u };
    BFSWorkspace bfs_from_any;
    int first_row = -1, first_col = -1;
    for (int r = 0; r < maze->rows && first_row < 0; ++r) {
        for (int c = 0; c < maze->cols; ++c) {
            if (maze->cells[r][c].valid) {
                first_row = r;
                first_col = c;
                break;
            }
        }
    }
    if (first_row < 0 || !bfs_run(maze, first_row, first_col, &bfs_from_any)) {
        return false;
    }

    /* Two BFS runs find the diameter endpoints of a connected tree. */
    int endpoint_a = choose_random_farthest(maze, &bfs_from_any, &rng);
    if (endpoint_a < 0) return false;
    int a_row = endpoint_a / MAX_COLS;
    int a_col = endpoint_a % MAX_COLS;

    BFSWorkspace from_a;
    if (!bfs_run(maze, a_row, a_col, &from_a)) return false;
    int endpoint_b = choose_random_farthest(maze, &from_a, &rng);
    if (endpoint_b < 0) return false;
    int b_row = endpoint_b / MAX_COLS;
    int b_col = endpoint_b % MAX_COLS;
    int diameter = from_a.distance[endpoint_b];

    /* Mark the unique A-to-B diameter path using BFS parent pointers. */
    bool main_path[MAX_ROWS][MAX_COLS] = {{ false }};
    int trace = endpoint_b;
    while (trace >= 0) {
        int tr = trace / MAX_COLS;
        int tc = trace % MAX_COLS;
        main_path[tr][tc] = true;
        if (trace == endpoint_a) break;
        trace = from_a.parent[trace];
    }

    BFSWorkspace from_b;
    if (!bfs_run(maze, b_row, b_col, &from_b)) return false;

    result->player_row = a_row;
    result->player_col = a_col;
    result->exit_row = b_row;
    result->exit_col = b_col;
    result->diameter_length = diameter;

    /*
     * The key is mandatory, so maximize d(A,C)+d(C,B). On a tree, a cell h
     * steps off the diameter adds a 2h detour. Side-branch cells naturally
     * score above cells on the diameter path.
     */
    int best_score = -1;
    int chest_candidates[MAX_CELLS];
    int chest_count = 0;
    for (int r = 0; r < maze->rows; ++r) {
        for (int c = 0; c < maze->cols; ++c) {
            if (!maze->cells[r][c].valid || (r == a_row && c == a_col) ||
                (r == b_row && c == b_col)) continue;
            int index = maze_index(r, c);
            if (from_a.distance[index] < 0 || from_b.distance[index] < 0) continue;

            int score = from_a.distance[index] + from_b.distance[index];
            if (score > best_score) {
                best_score = score;
                chest_count = 0;
                chest_candidates[chest_count++] = index;
            } else if (score == best_score) {
                chest_candidates[chest_count++] = index;
            }
        }
    }
    if (chest_count == 0) return false;

    int chest_index = chest_candidates[random_next(&rng) % (uint32_t)chest_count];
    result->chest_row = chest_index / MAX_COLS;
    result->chest_col = chest_index % MAX_COLS;
    result->chest_detour_cells = (best_score - diameter) / 2;

    /* Enemies prefer separate branches, then fall back to other free cells. */
    int enemy_candidates[MAX_CELLS];
    int enemy_count = 0;
    int fallback_candidates[MAX_CELLS];
    int fallback_count = 0;

    for (int r = 0; r < maze->rows; ++r) {
        for (int c = 0; c < maze->cols; ++c) {
            if (!maze->cells[r][c].valid || is_on_path(main_path, r, c) ||
                (r == result->chest_row && c == result->chest_col) ||
                (r == a_row && c == a_col) || (r == b_row && c == b_col)) {
                continue;
            }
            int manhattan = abs(r - a_row) + abs(c - a_col);
            if (manhattan <= 1) continue;
            int index = maze_index(r, c);
            enemy_candidates[enemy_count++] = index;
        }
    }

    /* If a letter has no usable side branch, retain playability as a fallback. */
    if (enemy_count < ENEMY_COUNT) {
        for (int r = 0; r < maze->rows; ++r) {
            for (int c = 0; c < maze->cols; ++c) {
                if (!maze->cells[r][c].valid ||
                    (r == result->chest_row && c == result->chest_col) ||
                    (r == a_row && c == a_col) || (r == b_row && c == b_col)) {
                    continue;
                }
                if (abs(r - a_row) + abs(c - a_col) <= 1) continue;
                fallback_candidates[fallback_count++] = maze_index(r, c);
            }
        }
        if (fallback_count > enemy_count) {
            memcpy(enemy_candidates, fallback_candidates,
                   (size_t)fallback_count * sizeof(enemy_candidates[0]));
            enemy_count = fallback_count;
        }
    }
    if (enemy_count < ENEMY_COUNT) return false;

    /* Randomly select two unique positions with no reserved-cell collisions. */
    for (int i = enemy_count - 1; i > 0; --i) {
        int j = (int)(random_next(&rng) % (uint32_t)(i + 1));
        int swap = enemy_candidates[i];
        enemy_candidates[i] = enemy_candidates[j];
        enemy_candidates[j] = swap;
    }
    for (int i = 0; i < ENEMY_COUNT; ++i) {
        result->enemy_rows[i] = enemy_candidates[i] / MAX_COLS;
        result->enemy_cols[i] = enemy_candidates[i] % MAX_COLS;
    }

    /* Final guard: every objective position must be a distinct valid cell. */
    if (!maze_is_valid_cell(maze, result->player_row, result->player_col) ||
        !maze_is_valid_cell(maze, result->exit_row, result->exit_col) ||
        !maze_is_valid_cell(maze, result->chest_row, result->chest_col)) return false;
    for (int i = 0; i < ENEMY_COUNT; ++i) {
        if (!maze_is_valid_cell(maze, result->enemy_rows[i], result->enemy_cols[i])) {
            return false;
        }
        if ((result->enemy_rows[i] == result->enemy_rows[1 - i]) &&
            (result->enemy_cols[i] == result->enemy_cols[1 - i])) return false;
    }
    return true;
}
