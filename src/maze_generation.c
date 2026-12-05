// Faith
#include "maze_generation.h"

#include <stdlib.h>
#include <string.h>

/* The 5x7 bitmap is expanded to 50 columns by 49 rows (10x7 cells per dot). */
static const char *const LETTER_H[7] = {
    "10001", "10001", "10001", "11111", "10001", "10001", "10001"
};
static const char *const LETTER_E[7] = {
    "11111", "10000", "10000", "11110", "10000", "10000", "11111"
};
static const char *const LETTER_L[7] = {
    "10000", "10000", "10000", "10000", "10000", "10000", "11111"
};
static const char *const LETTER_O[7] = {
    "01110", "11011", "10001", "10001", "10001", "11011", "01110"
};
static const char *const LETTER_W[7] = {
    "10001", "10001", "10001", "11111", "01010", "01010", "01010"
};
static const char *const LETTER_R[7] = {
    "11111", "10001", "10001", "11111", "10110", "10010", "10011"
};
static const char *const LETTER_D[7] = {
    "11111", "10001", "10001", "10001", "10001", "10001", "11111"
};

static uint32_t rng_next(uint32_t *state) {
    /* xorshift32 gives a small deterministic RNG for repeatable level seeds. */
    uint32_t x = (*state == 0u) ? 0xA341316Cu : *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static const char *const *letter_pattern(char letter) {
    switch (letter) {
        case 'H': return LETTER_H;
        case 'E': return LETTER_E;
        case 'L': return LETTER_L;
        case 'O': return LETTER_O;
        case 'W': return LETTER_W;
        case 'R': return LETTER_R;
        case 'D': return LETTER_D;
        default:  return LETTER_H;
    }
}

static void dsu_initialize(int parent[MAX_CELLS], uint8_t rank[MAX_CELLS],
                           const Maze *maze) {
    for (int i = 0; i < MAX_CELLS; ++i) {
        parent[i] = -1;
        rank[i] = 0;
    }
    for (int r = 0; r < maze->rows; ++r) {
        for (int c = 0; c < maze->cols; ++c) {
            if (maze->cells[r][c].valid) {
                int index = maze_index(r, c);
                parent[index] = index;
            }
        }
    }
}

static int dsu_find(int parent[MAX_CELLS], int item) {
    if (parent[item] != item) {
        parent[item] = dsu_find(parent, parent[item]);
    }
    return parent[item];
}

static bool dsu_union(int parent[MAX_CELLS], uint8_t rank[MAX_CELLS],
                      int a, int b) {
    int root_a = dsu_find(parent, a);
    int root_b = dsu_find(parent, b);
    if (root_a == root_b) return false;

    if (rank[root_a] < rank[root_b]) {
        parent[root_a] = root_b;
    } else if (rank[root_a] > rank[root_b]) {
        parent[root_b] = root_a;
    } else {
        parent[root_b] = root_a;
        rank[root_a]++;
    }
    return true;
}

static void open_edge(Maze *maze, int row, int col, Direction direction,
                      bool connector, uint16_t order) {
    int next_row = row + RAMIFY_DR[direction];
    int next_col = col + RAMIFY_DC[direction];
    Direction opposite = (Direction)((direction + 2) % 4);
    MazeCell *cell = &maze->cells[row][col];
    MazeCell *neighbor = &maze->cells[next_row][next_col];

    cell->walls &= (uint8_t)~(1u << direction);
    neighbor->walls &= (uint8_t)~(1u << opposite);
    cell->edge_order[direction] = order;
    neighbor->edge_order[opposite] = order;

    if (connector) {
        cell->connector_open |= (uint8_t)(1u << direction);
        neighbor->connector_open |= (uint8_t)(1u << opposite);
    } else {
        cell->binary_open |= (uint8_t)(1u << direction);
        neighbor->binary_open |= (uint8_t)(1u << opposite);
    }
    maze->edge_count++;
}

typedef struct ConnectionCandidate {
    uint8_t row;
    uint8_t col;
    uint8_t direction;
} ConnectionCandidate;

static void build_letter_mask(Maze *maze, char letter) {
    const char *const *pattern = letter_pattern(letter);
    maze->rows = 49;
    maze->cols = 50;
    maze->level_letter = letter;

    for (int glyph_row = 0; glyph_row < 7; ++glyph_row) {
        for (int glyph_col = 0; glyph_col < 5; ++glyph_col) {
            if (pattern[glyph_row][glyph_col] != '1') continue;

            /* Each source pixel becomes a 10x7-cell block; strokes stay thick. */
            for (int y = 0; y < 7; ++y) {
                for (int x = 0; x < 10; ++x) {
                    int row = glyph_row * 7 + y;
                    int col = glyph_col * 10 + x;
                    maze->cells[row][col].valid = true;
                    maze->cells[row][col].walls = WALL_ALL;
                    maze->cells[row][col].parent_index = -1;
                    maze->valid_cell_count++;
                }
            }
        }
    }
}

static void build_square_mask(Maze *maze) {
    maze->rows = DEFAULT_SQUARE_SIZE;
    maze->cols = DEFAULT_SQUARE_SIZE;
    maze->level_letter = '\0';
    for (int r = 0; r < maze->rows; ++r) {
        for (int c = 0; c < maze->cols; ++c) {
            maze->cells[r][c].valid = true;
            maze->cells[r][c].walls = WALL_ALL;
            maze->cells[r][c].parent_index = -1;
            maze->valid_cell_count++;
        }
    }
}

static bool build_binary_forest(Maze *maze, uint32_t *rng) {
    for (int r = 0; r < maze->rows; ++r) {
        for (int c = 0; c < maze->cols; ++c) {
            MazeCell *cell = &maze->cells[r][c];
            if (!cell->valid) continue;

            bool north = maze_is_valid_cell(maze, r - 1, c);
            bool east = maze_is_valid_cell(maze, r, c + 1);
            Direction chosen = DIR_NONE;

            if (north && east) {
                chosen = (rng_next(rng) & 1u) ? DIR_UP : DIR_RIGHT;
            } else if (north) {
                chosen = DIR_UP;
            } else if (east) {
                chosen = DIR_RIGHT;
            }

            /* Record every visited cell, including cells that cannot carve. */
            MazeCarveEvent *event = &maze->events[maze->event_count++];
            event->row = (uint8_t)r;
            event->col = (uint8_t)c;
            event->direction = (int8_t)chosen;
            event->connector = 0;

            if (chosen != DIR_NONE) {
                int nr = r + RAMIFY_DR[chosen];
                int nc = c + RAMIFY_DC[chosen];
                cell->parent_index = (int16_t)maze_index(nr, nc);
                open_edge(maze, r, c, chosen, false,
                          (uint16_t)maze->event_count);
            }
        }
    }
    maze->binary_event_count = maze->event_count;
    return true;
}

static bool connect_forest_without_cycles(Maze *maze, uint32_t *rng) {
    int dsu_parent[MAX_CELLS];
    uint8_t dsu_rank[MAX_CELLS];
    ConnectionCandidate candidates[MAX_CELLS * 2];
    int candidate_count = 0;

    dsu_initialize(dsu_parent, dsu_rank, maze);

    /* Rebuild the disjoint sets from the binary-tree edges already selected. */
    for (int r = 0; r < maze->rows; ++r) {
        for (int c = 0; c < maze->cols; ++c) {
            const MazeCell *cell = &maze->cells[r][c];
            if (!cell->valid) continue;
            if (maze_is_open(maze, r, c, DIR_RIGHT)) {
                dsu_union(dsu_parent, dsu_rank, maze_index(r, c),
                          maze_index(r, c + 1));
            }
            if (maze_is_open(maze, r, c, DIR_DOWN)) {
                dsu_union(dsu_parent, dsu_rank, maze_index(r, c),
                          maze_index(r + 1, c));
            }
        }
    }

    /* Candidate edges are all valid east/south adjacencies not already open. */
    for (int r = 0; r < maze->rows; ++r) {
        for (int c = 0; c < maze->cols; ++c) {
            if (!maze->cells[r][c].valid) continue;
            if (maze_is_valid_cell(maze, r, c + 1) &&
                !maze_is_open(maze, r, c, DIR_RIGHT)) {
                candidates[candidate_count++] = (ConnectionCandidate){
                    (uint8_t)r, (uint8_t)c, DIR_RIGHT
                };
            }
            if (maze_is_valid_cell(maze, r + 1, c) &&
                !maze_is_open(maze, r, c, DIR_DOWN)) {
                candidates[candidate_count++] = (ConnectionCandidate){
                    (uint8_t)r, (uint8_t)c, DIR_DOWN
                };
            }
        }
    }

    /* Shuffle candidates so the extra joins are not always in the same place. */
    for (int i = candidate_count - 1; i > 0; --i) {
        int j = (int)(rng_next(rng) % (uint32_t)(i + 1));
        ConnectionCandidate swap = candidates[i];
        candidates[i] = candidates[j];
        candidates[j] = swap;
    }

    bool root_seen[MAX_CELLS] = { false };
    int components = 0;
    for (int r = 0; r < maze->rows; ++r) {
        for (int c = 0; c < maze->cols; ++c) {
            if (!maze->cells[r][c].valid) continue;
            int root = dsu_find(dsu_parent, maze_index(r, c));
            if (!root_seen[root]) {
                root_seen[root] = true;
                components++;
            }
        }
    }

    for (int i = 0; i < candidate_count && components > 1; ++i) {
        ConnectionCandidate candidate = candidates[i];
        int row = candidate.row;
        int col = candidate.col;
        Direction direction = (Direction)candidate.direction;
        int nr = row + RAMIFY_DR[direction];
        int nc = col + RAMIFY_DC[direction];
        int a = maze_index(row, col);
        int b = maze_index(nr, nc);

        /* Only join different components. This is the no-cycle guarantee. */
        if (dsu_union(dsu_parent, dsu_rank, a, b)) {
            open_edge(maze, row, col, direction, true,
                      (uint16_t)(maze->event_count + 1));
            MazeCarveEvent *event = &maze->events[maze->event_count++];
            event->row = (uint8_t)row;
            event->col = (uint8_t)col;
            event->direction = (int8_t)direction;
            event->connector = 1;
            components--;
            maze->connector_event_count++;
        }
    }

    return components == 1;
}

bool maze_in_bounds(const Maze *maze, int row, int col) {
    return maze != NULL && row >= 0 && col >= 0 &&
           row < maze->rows && col < maze->cols;
}

bool maze_is_valid_cell(const Maze *maze, int row, int col) {
    return maze_in_bounds(maze, row, col) && maze->cells[row][col].valid;
}

bool maze_has_wall(const Maze *maze, int row, int col, Direction direction) {
    if (!maze_is_valid_cell(maze, row, col) || direction < DIR_UP ||
        direction > DIR_LEFT) return true;

    int nr = row + RAMIFY_DR[direction];
    int nc = col + RAMIFY_DC[direction];
    if (!maze_is_valid_cell(maze, nr, nc)) return true;
    return (maze->cells[row][col].walls & (uint8_t)(1u << direction)) != 0;
}

bool maze_is_open(const Maze *maze, int row, int col, Direction direction) {
    return !maze_has_wall(maze, row, col, direction);
}

int maze_count_open_edges(const Maze *maze) {
    if (maze == NULL) return 0;
    int edges = 0;
    for (int r = 0; r < maze->rows; ++r) {
        for (int c = 0; c < maze->cols; ++c) {
            if (!maze->cells[r][c].valid) continue;
            if (maze_is_open(maze, r, c, DIR_RIGHT)) edges++;
            if (maze_is_open(maze, r, c, DIR_DOWN)) edges++;
        }
    }
    return edges;
}

bool maze_validate_tree(const Maze *maze) {
    if (maze == NULL || maze->valid_cell_count <= 0) return false;
    if (maze_count_open_edges(maze) != maze->valid_cell_count - 1) return false;

    bool visited[MAX_ROWS][MAX_COLS] = {{ false }};
    int queue[MAX_CELLS];
    int head = 0, tail = 0;
    int start_index = -1;

    for (int r = 0; r < maze->rows && start_index < 0; ++r) {
        for (int c = 0; c < maze->cols; ++c) {
            if (maze->cells[r][c].valid) {
                start_index = maze_index(r, c);
                break;
            }
        }
    }
    if (start_index < 0) return false;

    queue[tail++] = start_index;
    visited[start_index / MAX_COLS][start_index % MAX_COLS] = true;
    int reached = 0;
    while (head < tail) {
        int index = queue[head++];
        int row = index / MAX_COLS;
        int col = index % MAX_COLS;
        reached++;
        for (int d = 0; d < 4; ++d) {
            Direction direction = (Direction)d;
            int nr = row + RAMIFY_DR[d];
            int nc = col + RAMIFY_DC[d];
            if (!maze_is_valid_cell(maze, nr, nc) ||
                maze_has_wall(maze, row, col, direction) ||
                visited[nr][nc]) continue;
            visited[nr][nc] = true;
            queue[tail++] = maze_index(nr, nc);
        }
    }
    return reached == maze->valid_cell_count;
}

bool maze_generate(Maze *maze, int level_number, uint32_t seed) {
    if (maze == NULL || level_number < 1) return false;

    memset(maze, 0, sizeof(*maze));
    maze->level_number = level_number;
    maze->seed = (seed == 0u) ? 0xC0FFEEu : seed;

    if (level_number <= LETTER_LEVEL_COUNT) {
        static const char letters[LETTER_LEVEL_COUNT + 1] = "HELLOWORLD";
        build_letter_mask(maze, letters[level_number - 1]);
    } else {
        build_square_mask(maze);
    }

    if (!maze_dimensions_valid(maze->rows, maze->cols) ||
        maze->valid_cell_count < 2) return false;

    uint32_t rng = maze->seed;
    build_binary_forest(maze, &rng);
    if (!connect_forest_without_cycles(maze, &rng)) return false;

    /* A valid connected tree has exactly N-1 edges and no unreachable cells. */
    return maze_validate_tree(maze);
}
