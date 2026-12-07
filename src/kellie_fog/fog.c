// Assigned member: Kellie  |  Task: Fog of war (player to radius)
#include <stddef.h>
#include <string.h>
#include "fog.h"

int player_radius(const Game *g)
{
    return g->character == CHAR_LANCELOT ? LANCELOT_RADIUS : ARCHIVIST_RADIUS;
}

void fog_reset(Game *g)
{
    memset(g->seen, 0, sizeof(g->seen));
}

/* Reveal everything within `radius` cells. Revealed cells stay revealed. */
void fog_update(Game *g, int radius)
{
    int r, c;

    for (r = 0; r < g->maze->rows; r++) {
        for (c = 0; c < g->maze->cols; c++) {
            int dr = r - g->player_r;
            int dc = c - g->player_c;

            /* Euclidean: compare squared distances to avoid sqrt */
            if (dr * dr + dc * dc <= radius * radius)
                g->seen[r][c] = true;
        }
    }
}

bool fog_is_visible(const Game *g, int r, int c)
{
    if (g == NULL || g->maze == NULL ||
        r < 0 || r >= g->maze->rows || c < 0 || c >= g->maze->cols)
        return false;

    return !g->fog_on || g->seen[r][c];
}

bool fog_in_light(const Game *g, int r, int c)
{
    int dr = r - g->player_r;
    int dc = c - g->player_c;
    int radius = player_radius(g);

    return !g->fog_on || dr * dr + dc * dc <= radius * radius;
}

void fog_draw(const Game *g, float strength)
{
    const Maze *m = g->maze;
    int s = g->cell;
    int edge = s / 7 < 2 ? 2 : s / 7;
    Color dark = { 0, 0, 0, 255 };
    Color dim = { 0, 0, 0, EXPLORED_DIM_ALPHA };
    int r, c;

    if (!g->fog_on || strength <= 0.0f)
        return;

    dark.a = (unsigned char)(255 * strength);
    dim.a = (unsigned char)(EXPLORED_DIM_ALPHA * strength);

    for (r = 0; r < m->rows; r++) {
        for (c = 0; c < m->cols; c++) {
            int x = g->maze_x + c * s;
            int y = g->maze_y + r * s;

            if (!m->inside[r][c])
                continue;

            if (!g->seen[r][c]) {
                /* also cover the outer wall line on the shape's edge */
                int left   = maze_inside(m, r, c - 1) ? 0 : edge;
                int right  = maze_inside(m, r, c + 1) ? 0 : edge;
                int top    = maze_inside(m, r - 1, c) ? 0 : edge;
                int bottom = maze_inside(m, r + 1, c) ? 0 : edge;

                DrawRectangle(x - left, y - top,
                              s + left + right, s + top + bottom, dark);
            } else if (!fog_in_light(g, r, c)) {
                DrawRectangle(x, y, s, s, dim);
            }
        }
    }
}

/* Lancelot: wide gold glow. Archivist: tighter blue glow. */
void fog_draw_light(const Game *g, Vector2 centre)
{
    Color glow = g->character == CHAR_LANCELOT
               ? (Color){ 255, 200, 40, 11 }
               : (Color){ 40, 140, 255, 14 };
    float radius = (float)(player_radius(g) * g->cell);
    int i;

    for (i = 6; i >= 1; i--)
        DrawCircleV(centre, radius * i / 6.0f, glow);
}
