// Assigned member: Faith  |  Task: Maze generation (binary tree) - carving showcase
#include <stdio.h>
#include <string.h>
#include "showcase.h"
#include "camera.h"
#include "font.h"

static void apply_step(Carve *s, const Maze *m, int i)
{
    const CarveStep *st = &m->steps[i];
    int at = st->r * MAX_COLS + st->c;

    s->carved[at] = true;
    if (st->choice >= 0) {
        int next = (st->r + DR[st->choice]) * MAX_COLS + st->c + DC[st->choice];

        s->walls[at]   &= (unsigned char)~(1 << st->choice);
        s->walls[next] &= (unsigned char)~(1 << ((st->choice + 2) % 4));
    }
}

static void apply_bridge(Carve *s, const Bridge *b)
{
    int at = b->r * MAX_COLS + b->c;
    int next = (b->r + DR[b->dir]) * MAX_COLS + b->c + DC[b->dir];

    s->walls[at]   &= (unsigned char)~(1 << b->dir);
    s->walls[next] &= (unsigned char)~(1 << ((b->dir + 2) % 4));
}

/* Show exactly `steps` carve steps and `bridges` extra openings. */
static void show(Carve *s, const Maze *m, int steps, int bridges)
{
    if (steps > m->step_count) steps = m->step_count;
    if (bridges > m->bridge_count) bridges = m->bridge_count;
    if (steps < 0) steps = 0;
    if (bridges < 0) bridges = 0;

    if (steps < s->applied || bridges < s->bridges_applied) {   /* rewind */
        memset(s->walls, 0x0F, sizeof(s->walls));
        memset(s->carved, 0, sizeof(s->carved));
        s->applied = s->bridges_applied = 0;
    }
    while (s->applied < steps)
        apply_step(s, m, s->applied++);
    while (s->bridges_applied < bridges)
        apply_bridge(s, &m->bridges[s->bridges_applied++]);
}

void carve_start(Carve *s, const Maze *m, bool slow)
{
    memset(s, 0, sizeof(*s));
    memset(s->walls, 0x0F, sizeof(s->walls));
    s->slow = slow;
    s->tree_view = slow;
    s->speed = REPLAY_START_SPEED;
    s->current = -1;
    (void)m;
}

static void update_fast(Carve *s, const Maze *m, float dt)
{
    int total = m->step_count;
    int few = total < CARVE_SLOW_CELLS ? total : CARVE_SLOW_CELLS;
    float t;

    s->time += dt;
    t = s->time - CARVE_BLANK_TIME;
    s->current = -1;
    s->considering = false;

    if (t < 0)
        return;

    if (t < CARVE_SLOW_TIME) {                       /* first few cells */
        float p = t / CARVE_SLOW_TIME * few;
        int i = (int)p;
        bool done = p - i >= 0.5f;

        show(s, m, i + (done ? 1 : 0), 0);
        s->current = i;
        s->considering = !done;
        return;
    }
    t -= CARVE_SLOW_TIME;

    if (t < CARVE_FAST_TIME) {                       /* speed up */
        float u = t / CARVE_FAST_TIME;
        int n = few + (int)((total - few) * (0.25f * u + 0.75f * u * u));

        show(s, m, n, 0);
        s->current = n - 1;
        return;
    }
    t -= CARVE_FAST_TIME;

    if (t < CARVE_BRIDGE_TIME) {                     /* extra openings */
        show(s, m, total, (int)(m->bridge_count * t / CARVE_BRIDGE_TIME) + 1);
        return;
    }

    show(s, m, total, m->bridge_count);
    if (t >= CARVE_BRIDGE_TIME + CARVE_HOLD_TIME)
        s->finished = true;
}

/* Slow replay: UP/DOWN speed, ENTER hold, LEFT/RIGHT step, Z zoom. */
static void update_slow(Carve *s, const Maze *m, float dt)
{
    float end = (float)(m->step_count + m->bridge_count);
    int i;

    if (IsKeyPressed(KEY_UP) && s->speed < 512)  s->speed *= 2;
    if (IsKeyPressed(KEY_DOWN) && s->speed > 0.5f) s->speed /= 2;
    if (IsKeyPressed(KEY_ENTER)) s->hold = !s->hold;
    if (IsKeyPressed(KEY_Z))     s->zoom = !s->zoom;
    if (IsKeyPressed(KEY_RIGHT)) { s->hold = true; s->progress = (float)((int)s->progress + 1); }
    if (IsKeyPressed(KEY_LEFT))  { s->hold = true; s->progress = (float)((int)s->progress - 1); }

    if (!s->hold)
        s->progress += dt * s->speed;
    if (s->progress < 0) s->progress = 0;
    if (s->progress > end) s->progress = end;

    i = (int)s->progress;
    if (i < m->step_count) {
        bool done = s->progress - i >= 0.5f;

        show(s, m, i + (done ? 1 : 0), 0);
        s->current = i;
        s->considering = !done;
    } else {
        show(s, m, m->step_count, i - m->step_count);
        s->current = -1;
        s->considering = false;
    }
    s->finished = s->progress >= end;
}

void carve_update(Carve *s, const Maze *m, float dt)
{
    if (IsKeyPressed(KEY_T))
        s->tree_view = !s->tree_view;

    if (s->slow)
        update_slow(s, m, dt);
    else
        update_fast(s, m, dt);
}

static Vector2 centre_of(const Game *g, const TreeNode *n)
{
    return view_point(g, (float)n->r, (float)n->c);
}

/* The binary tree itself: a line from every child up to its parent. */
static void draw_tree(const Carve *s, const Game *g)
{
    const Maze *m = g->maze;
    float thick = g->cell > 8 ? g->cell / 6.0f : 1.5f;
    int i;

    for (i = 0; i < s->applied; i++) {
        const CarveStep *st = &m->steps[i];
        const TreeNode *n = &m->node[st->r][st->c];

        if (n->parent != NULL) {
            DrawLineEx(centre_of(g, n), centre_of(g, n->parent), thick,
                       n->parent->left == n ? COL_TREE_LEFT : COL_TREE_RIGHT);
        } else {
            Vector2 p = centre_of(g, n);

            DrawCircleV(p, g->cell * 0.38f, BLACK);
            DrawCircleV(p, g->cell * 0.22f, WHITE);
        }
    }
}

static void outline(const Game *g, int r, int c, Color color)
{
    int x = g->maze_x + c * g->cell, y = g->maze_y + r * g->cell;
    int s = g->cell;

    DrawRectangle(x, y, s, 2, color);
    DrawRectangle(x, y + s - 2, s, 2, color);
    DrawRectangle(x, y, 2, s, color);
    DrawRectangle(x + s - 2, y, 2, s, color);
}

void carve_draw(const Carve *s, const Game *g)
{
    const Maze *m = g->maze;
    const CarveStep *st = NULL;
    Camera2D camera;
    Vector2 focus = { 0, 0 };
    Color pick = { 0, 150, 60, 255 };
    int i;

    if (s->current >= 0 && s->current < m->step_count) {
        st = &m->steps[s->current];
        focus = view_point(g, (float)st->r, (float)st->c);
    }
    camera = view_camera(g, focus, s->zoom && st != NULL ? 1.0f : 0.0f, 3.0f);

    BeginScissorMode(FRAME_X + 3, FRAME_Y + 3, FRAME_W - 6, FRAME_H - 6);
    BeginMode2D(camera);

    maze_draw(m, s->walls, s->carved, g->maze_x, g->maze_y, g->cell);

    for (i = 0; i < s->bridges_applied; i++) {           /* extra openings */
        const Bridge *b = &m->bridges[i];
        Vector2 a = view_point(g, (float)b->r, (float)b->c);
        Vector2 z = view_point(g, (float)(b->r + DR[b->dir]),
                                  (float)(b->c + DC[b->dir]));

        DrawLineEx(a, z, g->cell * 0.55f, COL_BRIDGE);
    }

    if (s->tree_view)
        draw_tree(s, g);

    if (st != NULL) {
        if (s->considering) {                 /* both options */
            if (st->can_north) outline(g, st->r - 1, st->c, pick);
            if (st->can_east)  outline(g, st->r, st->c + 1, pick);
        } else if (st->choice >= 0) {         /* the chosen parent */
            outline(g, st->r + DR[st->choice], st->c + DC[st->choice], pick);
        }
        DrawCircleV(focus, g->cell * 0.45f, COL_CURSOR);
    }

    EndMode2D();
    EndScissorMode();
}

static void line(const char *text, int x, int *y, Color color)
{
    px_text(text, (float)x, (float)*y, 2, color);
    *y += 24;
}

static void legend(const char *text, int x, int *y, Color color)
{
    DrawRectangle(x, *y, 14, 14, color);
    px_text(text, (float)(x + 22), (float)*y, 2, WHITE);
    *y += 24;
}

void carve_draw_panel(const Carve *s, const Maze *m)
{
    char text[32];
    int y = 140, x = 14, rx = FRAME_X + FRAME_W + 14;
    Color head = { 255, 214, 128, 255 };

    line("BINARY TREE", x, &y, head);
    line(s->slow ? "SLOW REPLAY" : "CARVING", x, &y, head);
    y += 12;

    if (s->current >= 0 && s->current < m->step_count) {
        const CarveStep *st = &m->steps[s->current];

        snprintf(text, sizeof(text), "ROW %d", st->r);
        line(text, x, &y, WHITE);
        snprintf(text, sizeof(text), "COL %d", st->c);
        line(text, x, &y, WHITE);
        line(st->can_north ? "NORTH: YES" : "NORTH: NO", x, &y, WHITE);
        line(st->can_east ? "EAST:  YES" : "EAST:  NO", x, &y, WHITE);
        y += 12;
        if (s->considering) {
            line(st->can_north && st->can_east ? "COIN FLIP.." : "CHECKING..",
                 x, &y, GRAY);
        } else if (st->choice == DIR_UP) {
            line("CARVE NORTH", x, &y, COL_TREE_RIGHT);
            line("RIGHT CHILD", x, &y, COL_TREE_RIGHT);
        } else if (st->choice == DIR_RIGHT) {
            line("CARVE EAST", x, &y, COL_TREE_LEFT);
            line("LEFT CHILD", x, &y, COL_TREE_LEFT);
        } else {
            line("NEW ROOT", x, &y, WHITE);
        }
    }

    y = 480;
    if (s->slow) {
        snprintf(text, sizeof(text), "SPEED %.1f", s->speed);
        line(text, x, &y, head);
        line("SPACE EXIT", x, &y, GRAY);
        line(s->hold ? "ENTER PLAY" : "ENTER HOLD", x, &y, GRAY);
        line("< > STEP", x, &y, GRAY);
        line("UP/DN SPEED", x, &y, GRAY);
        line("T TREE", x, &y, GRAY);
        line("Z ZOOM", x, &y, GRAY);
    } else {
        line("SPACE SKIP", x, &y, GRAY);
        line("R REPLAY", x, &y, GRAY);
        line("T TREE", x, &y, GRAY);
    }

    y = 160;
    snprintf(text, sizeof(text), "NODES %d", s->applied);
    line(text, rx, &y, WHITE);
    snprintf(text, sizeof(text), "TREES %d", m->tree_count);
    line(text, rx, &y, WHITE);
    snprintf(text, sizeof(text), "BRIDGES %d", m->bridge_count);
    line(text, rx, &y, WHITE);
    snprintf(text, sizeof(text), "HEIGHT %d", m->tallest_height);
    line(text, rx, &y, WHITE);
    snprintf(text, sizeof(text), "LEAVES %d", m->leaf_count);
    line(text, rx, &y, WHITE);

    y = 330;
    legend("LEFT", rx, &y, COL_TREE_LEFT);
    legend("RIGHT", rx, &y, COL_TREE_RIGHT);
    legend("BRIDGE", rx, &y, COL_BRIDGE);
    legend("CURSOR", rx, &y, COL_CURSOR);
}
