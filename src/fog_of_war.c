// Kellie
#include "fog_of_war.h"

#include <string.h>

void fog_reset(FogState *fog) {
    if (fog == NULL) return;
    /* A new level starts with no explored cells, but the fog preference stays. */
    memset(fog->seen, 0, sizeof(fog->seen));
    memset(fog->visible, 0, sizeof(fog->visible));
}

int fog_radius_for_character(CharacterType character) {
    return (character == CHARACTER_ARCHIVIST) ? 4 : 6;
}

void fog_update(FogState *fog, const Maze *maze, int player_row,
                int player_col, int radius) {
    if (fog == NULL || maze == NULL || radius < 0) return;

    /* Current visibility is recalculated; the permanent seen[] map is not. */
    memset(fog->visible, 0, sizeof(fog->visible));
    int radius_squared = radius * radius;

    for (int row = 0; row < maze->rows; ++row) {
        for (int col = 0; col < maze->cols; ++col) {
            if (!maze->cells[row][col].valid) continue;

            int dr = row - player_row;
            int dc = col - player_col;

            /* Squared Euclidean distance avoids a square-root operation. */
            if (dr * dr + dc * dc <= radius_squared) {
                fog->visible[row][col] = true;
                fog->seen[row][col] = true;
            }
        }
    }
}

bool fog_is_seen(const FogState *fog, int row, int col) {
    if (fog == NULL || row < 0 || col < 0 || row >= MAX_ROWS || col >= MAX_COLS) {
        return false;
    }
    return fog->seen[row][col];
}

bool fog_is_currently_visible(const FogState *fog, int row, int col) {
    if (fog == NULL || row < 0 || col < 0 || row >= MAX_ROWS || col >= MAX_COLS) {
        return false;
    }
    return fog->visible[row][col];
}

void fog_toggle(FogState *fog) {
    if (fog != NULL) fog->enabled = !fog->enabled;
}
