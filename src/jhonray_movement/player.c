// Assigned member: Jhon Ray  |  Task: Player and enemy movement - player
#include <stddef.h>
#include "player.h"
#include "enemy.h"
#include "fog.h"

/* CUSTOMIZE: change the movement keys here (up, right, down, left). */
static const int KEYS[4][2] = {
    { KEY_UP,    KEY_W },
    { KEY_RIGHT, KEY_D },
    { KEY_DOWN,  KEY_S },
    { KEY_LEFT,  KEY_A }
};

float player_speed(const Game *g)
{
    return g->character == CHAR_LANCELOT ? LANCELOT_SPEED : ARCHIVIST_SPEED;
}

void player_reset(Game *g)
{
    g->player_r = g->prev_r = g->spawn.r;
    g->player_c = g->prev_c = g->spawn.c;
    g->move_t = 0.0f;
    g->moving = false;
    g->tap_dir = -1;
    g->held_dir = -1;
}

/*
 * If there is a wall in direction `dir`, the move is blocked (return).
 * Otherwise update player_r / player_c by `dir`.
 */
void player_move(Game *g, const Maze *m, Direction dir)
{
    if (g == NULL || m == NULL)
        return;

    if (maze_has_wall(m, g->player_r, g->player_c, dir))
        return;                         /* blocked */

    g->player_r += DR[dir];
    g->player_c += DC[dir];
}

static bool key_down(int d)
{
    return IsKeyDown(KEYS[d][0]) || IsKeyDown(KEYS[d][1]);
}

static bool can_go(const Game *g, int d)
{
    return d >= 0 && !maze_has_wall(g->maze, g->player_r, g->player_c,
                                    (Direction)d);
}

static int choose_direction(const Game *g)
{
    int d;

    if (can_go(g, g->tap_dir))
        return g->tap_dir;
    if (g->held_dir >= 0 && key_down(g->held_dir) && can_go(g, g->held_dir))
        return g->held_dir;
    for (d = 0; d < 4; d++)
        if (key_down(d) && can_go(g, d))
            return d;
    return -1;
}

bool player_update(Game *g, float dt)
{
    bool arrived = false;
    float carry = 0.0f;
    int d, dir;

    for (d = 0; d < 4; d++)
        if (IsKeyPressed(KEYS[d][0]) || IsKeyPressed(KEYS[d][1]))
            g->tap_dir = g->held_dir = d;

    if (g->moving) {
        g->move_t += dt * player_speed(g);
        if (g->move_t < 1.0f)
            return false;
        carry = g->move_t - 1.0f;       /* keeps the speed constant */
        g->moving = false;
        g->prev_r = g->player_r;
        g->prev_c = g->player_c;
        arrived = true;
    }

    dir = choose_direction(g);
    g->tap_dir = -1;

    if (dir >= 0) {
        g->prev_r = g->player_r;
        g->prev_c = g->player_c;
        player_move(g, g->maze, (Direction)dir);
        g->moving = true;
        g->move_t = carry;
        fog_update(g, player_radius(g));   /* reveal around the new cell */
    }

    return arrived;
}

void player_grid_pos(const Game *g, float *row, float *col)
{
    float t = g->moving ? g->move_t : 1.0f;

    if (t > 1.0f)
        t = 1.0f;
    *row = g->prev_r + (g->player_r - g->prev_r) * t;
    *col = g->prev_c + (g->player_c - g->prev_c) * t;
}

/* True when the player is standing on the exit */
bool player_reached_exit(const Game *g)
{
    return g->player_r == g->exit_r &&
           g->player_c == g->exit_c;
}

/*
 * True when the player touches an enemy. Distances are measured between
 * the animated positions so two characters cannot slip past each other.
 */
bool player_hit_enemy(const Game *g)
{
    float pr, pc;
    int i;

    player_grid_pos(g, &pr, &pc);

    for (i = 0; i < g->enemy_count; i++) {
        float er, ec;

        enemy_grid_pos(&g->enemy[i], &er, &ec);
        if ((pr - er) * (pr - er) + (pc - ec) * (pc - ec) < 0.36f)
            return true;
    }
    return false;
}
