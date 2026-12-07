// Assigned member: Faith  |  Task: Maze generation (binary tree) - maze drawing
#include <stddef.h>
#include "maze.h"

/*
 * Draws floors first, then walls on the grid lines.
 * `walls`  : wall bits currently shown (lets the animation show progress)
 * `carved` : cells already visited, or NULL to show everything carved
 * CUSTOMIZE colours in config.h.
 */
void maze_draw(const Maze *m, const unsigned char *walls, const bool *carved,
               int x, int y, int cell)
{
    int w = cell / 7;
    int r, c;

    if (w < 2)
        w = 2;

    for (r = 0; r < m->rows; r++) {
        for (c = 0; c < m->cols; c++) {
            bool done;

            if (!m->inside[r][c])
                continue;

            done = carved == NULL || carved[r * MAX_COLS + c];
            DrawRectangle(x + c * cell, y + r * cell, cell, cell,
                          done ? COL_FLOOR : COL_UNCARVED);
        }
    }

    for (r = 0; r < m->rows; r++) {
        for (c = 0; c < m->cols; c++) {
            int px = x + c * cell - w / 2;
            int py = y + r * cell - w / 2;
            unsigned char bits;

            if (!m->inside[r][c])
                continue;

            bits = walls[r * MAX_COLS + c];

            if (bits & (1 << DIR_UP))
                DrawRectangle(px, py, cell + w, w, COL_WALL);
            if (bits & (1 << DIR_LEFT))
                DrawRectangle(px, py, w, cell + w, COL_WALL);

            /* bottom/right lines are only needed on the outer edge */
            if (!maze_inside(m, r + 1, c))
                DrawRectangle(px, py + cell, cell + w, w, COL_WALL);
            if (!maze_inside(m, r, c + 1))
                DrawRectangle(px + cell, py, w, cell + w, COL_WALL);
        }
    }
}
