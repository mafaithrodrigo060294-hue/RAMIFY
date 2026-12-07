// Assigned member: Kellie  |  Task: Fog of war (player to radius) - camera zoom
#include "camera.h"

/* CELL = min(available width / cols, available height / rows) */
void view_layout(Game *g)
{
    int width = FRAME_W - 2 * FRAME_PAD;
    int height = FRAME_H - 2 * FRAME_PAD;
    int by_width = width / g->maze->cols;
    int by_height = height / g->maze->rows;

    g->cell = by_width < by_height ? by_width : by_height;
    g->maze_x = FRAME_X + (FRAME_W - g->maze->cols * g->cell) / 2;
    g->maze_y = FRAME_Y + (FRAME_H - g->maze->rows * g->cell) / 2;
}

/* Screen position of the centre of a cell (fractions allowed). */
Vector2 view_point(const Game *g, float row, float col)
{
    Vector2 p;

    p.x = g->maze_x + (col + 0.5f) * g->cell;
    p.y = g->maze_y + (row + 0.5f) * g->cell;
    return p;
}

/* amount 0 = whole maze, 1 = zoomed to max_zoom on the focus point */
Camera2D view_camera(const Game *g, Vector2 focus, float amount, float max_zoom)
{
    Camera2D camera;
    float e;

    (void)g;
    if (amount < 0.0f)
        amount = 0.0f;
    if (amount > 1.0f)
        amount = 1.0f;
    e = amount * amount * (3.0f - 2.0f * amount);      /* smooth start/stop */

    camera.offset.x = FRAME_X + FRAME_W / 2.0f;
    camera.offset.y = FRAME_Y + FRAME_H / 2.0f;
    camera.target.x = camera.offset.x + (focus.x - camera.offset.x) * e;
    camera.target.y = camera.offset.y + (focus.y - camera.offset.y) * e;
    camera.rotation = 0.0f;
    camera.zoom = 1.0f + (max_zoom - 1.0f) * e;
    return camera;
}
