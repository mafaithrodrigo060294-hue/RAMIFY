/* Shared verification test; no individual member owns this test file. */
#include "maze_generation.h"
#include "spawn_point.h"

#include <stdio.h>
#include <stdlib.h>

static bool position_matches(int row_a, int col_a, int row_b, int col_b) {
    return row_a == row_b && col_a == col_b;
}

static int mark_main_path(const Maze *maze, const SpawnResult *placement,
                          bool on_path[MAX_ROWS][MAX_COLS]) {
    int parent[MAX_CELLS];
    int queue[MAX_CELLS];
    int distance[MAX_CELLS];
    for (int i = 0; i < MAX_CELLS; ++i) {
        parent[i] = -1;
        distance[i] = -1;
    }

    int start = maze_index(placement->player_row, placement->player_col);
    int target = maze_index(placement->exit_row, placement->exit_col);
    int head = 0, tail = 0;
    queue[tail++] = start;
    distance[start] = 0;

    while (head < tail) {
        int current = queue[head++];
        int row = current / MAX_COLS;
        int col = current % MAX_COLS;
        if (current == target) break;
        for (int d = 0; d < 4; ++d) {
            int nr = row + RAMIFY_DR[d];
            int nc = col + RAMIFY_DC[d];
            if (!maze_is_valid_cell(maze, nr, nc) ||
                maze_has_wall(maze, row, col, (Direction)d)) continue;
            int next = maze_index(nr, nc);
            if (distance[next] >= 0) continue;
            distance[next] = distance[current] + 1;
            parent[next] = current;
            queue[tail++] = next;
        }
    }

    if (distance[target] < 0) return -1;
    int current = target;
    while (current >= 0) {
        int row = current / MAX_COLS;
        int col = current % MAX_COLS;
        on_path[row][col] = true;
        if (current == start) break;
        current = parent[current];
    }
    return distance[target];
}

int main(void) {
    int passed = 0;

    /* Test every HELLOWORLD letter and a square maze across many seeds. */
    for (int level = 1; level <= 11; ++level) {
        for (uint32_t seed = 1; seed <= 200; ++seed) {
            Maze maze;
            SpawnResult placement;
            uint32_t maze_seed = seed * 7919u + (uint32_t)level * 31u;
            if (!maze_generate(&maze, level, maze_seed)) {
                fprintf(stderr, "FAIL: maze generation (level %d, seed %u)\n",
                        level, seed);
                return 1;
            }
            if (!maze_validate_tree(&maze) ||
                maze_count_open_edges(&maze) != maze.valid_cell_count - 1) {
                fprintf(stderr, "FAIL: connected/no-cycle tree check (level %d, seed %u)\n",
                        level, seed);
                return 2;
            }
            if (!spawn_place_entities(&maze, &placement, maze_seed ^ 0xA5A5A5A5u)) {
                fprintf(stderr, "FAIL: placement (level %d, seed %u)\n", level, seed);
                return 3;
            }

            bool on_path[MAX_ROWS][MAX_COLS] = {{ false }};
            int diameter = mark_main_path(&maze, &placement, on_path);
            if (diameter != placement.diameter_length || diameter <= 0) {
                fprintf(stderr, "FAIL: BFS diameter (level %d, seed %u)\n", level, seed);
                return 4;
            }
            if (position_matches(placement.player_row, placement.player_col,
                                 placement.exit_row, placement.exit_col) ||
                position_matches(placement.chest_row, placement.chest_col,
                                 placement.player_row, placement.player_col) ||
                position_matches(placement.chest_row, placement.chest_col,
                                 placement.exit_row, placement.exit_col)) {
                fprintf(stderr, "FAIL: reserved-cell collision (level %d, seed %u)\n",
                        level, seed);
                return 5;
            }
            if (placement.chest_detour_cells <= 0) {
                fprintf(stderr, "FAIL: no key detour found (level %d, seed %u)\n",
                        level, seed);
                return 6;
            }

            for (int enemy = 0; enemy < ENEMY_COUNT; ++enemy) {
                int er = placement.enemy_rows[enemy];
                int ec = placement.enemy_cols[enemy];
                int manhattan = abs(er - placement.player_row) +
                                abs(ec - placement.player_col);
                if (!maze_is_valid_cell(&maze, er, ec) || manhattan <= 1 ||
                    on_path[er][ec] ||
                    position_matches(er, ec, placement.chest_row, placement.chest_col) ||
                    position_matches(er, ec, placement.exit_row, placement.exit_col)) {
                    fprintf(stderr, "FAIL: enemy branch placement (level %d, seed %u)\n",
                            level, seed);
                    return 7;
                }
            }
            if (position_matches(placement.enemy_rows[0], placement.enemy_cols[0],
                                 placement.enemy_rows[1], placement.enemy_cols[1])) {
                fprintf(stderr, "FAIL: enemy overlap (level %d, seed %u)\n", level, seed);
                return 8;
            }

            int next_row = -1, next_col = -1;
            if (!spawn_bfs_next_step(&maze, placement.player_row, placement.player_col,
                                     placement.exit_row, placement.exit_col,
                                     &next_row, &next_col) ||
                spawn_bfs_distance(&maze, next_row, next_col,
                                   placement.exit_row, placement.exit_col) != diameter - 1) {
                fprintf(stderr, "FAIL: BFS next-step path (level %d, seed %u)\n", level, seed);
                return 9;
            }
            passed++;
        }
    }

    printf("PASS: %d seeded maze and placement scenarios.\n", passed);
    printf("Checks: connected tree, N-1 edges, BFS diameter, key detour, side-branch enemies.\n");
    return 0;
}
