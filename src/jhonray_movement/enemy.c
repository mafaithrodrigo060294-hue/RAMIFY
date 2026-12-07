// Assigned member: Jhon Ray  |  Task: Player and enemy movement - enemy behaviour
#include <stdlib.h>
#include "enemy.h"
#include "spawn.h"

#define INDEX(r, c) ((r) * MAX_COLS + (c))

static void enemy_go_home(Enemy *e)
{
    e->cell = e->prev = e->home;
    e->t = 0.0f;
    e->moving = false;
    e->state = ENEMY_IDLE;
    e->wait = 0.5f;
    e->rest = 0.0f;
    e->facing = 1;
}

void enemy_init(Enemy *e, const Maze *m, Position home)
{
    e->home = home;
    bfs_distances(m, &home, 1, NULL, e->home_dist);
    enemy_go_home(e);
}

void enemies_reset(Game *g)
{
    int i;

    for (i = 0; i < g->enemy_count; i++) {
        enemy_go_home(&g->enemy[i]);
        g->enemy_r[i] = g->enemy[i].cell.r;
        g->enemy_c[i] = g->enemy[i].cell.c;
    }
    for (; i < MAX_ENEMIES; i++)
        g->enemy_r[i] = g->enemy_c[i] = -100;
}

void enemy_grid_pos(const Enemy *e, float *row, float *col)
{
    float t = e->moving ? e->t : 1.0f;

    *row = e->prev.r + (e->cell.r - e->prev.r) * t;
    *col = e->prev.c + (e->cell.c - e->prev.c) * t;
}

static void enemy_step(Enemy *e, int dir, float speed, float carry)
{
    e->prev = e->cell;
    e->cell.r += DR[dir];
    e->cell.c += DC[dir];
    e->speed = speed;
    e->t = carry;
    e->moving = true;
    if (dir == DIR_LEFT)
        e->facing = -1;
    else if (dir == DIR_RIGHT)
        e->facing = 1;
}

/* Direction whose neighbour has distance one less in `dist`, or -1. */
static int downhill(const Maze *m, Position at, const int *dist)
{
    int d;

    for (d = 0; d < 4; d++) {
        if (!maze_has_wall(m, at.r, at.c, (Direction)d) &&
            dist[INDEX(at.r + DR[d], at.c + DC[d])] ==
                dist[INDEX(at.r, at.c)] - 1)
            return d;
    }
    return -1;
}

static void enemy_patrol(Game *g, Enemy *e)
{
    int home_side = g->route_dist[INDEX(e->home.r, e->home.c)];
    int min_side = home_side < 2 ? home_side : 2;   /* stay off the route */
    int options[4], count = 0, d;

    for (d = 0; d < 4; d++) {
        int at;

        if (maze_has_wall(g->maze, e->cell.r, e->cell.c, (Direction)d))
            continue;
        at = INDEX(e->cell.r + DR[d], e->cell.c + DC[d]);
        if (e->home_dist[at] <= ENEMY_PATROL_RANGE &&
            g->route_dist[at] >= min_side)
            options[count++] = d;
    }

    if (count > 0) {
        enemy_step(e, options[rand() % count], ENEMY_PATROL_SPEED, 0.0f);
        e->state = ENEMY_PATROL;
    }
    e->wait = 0.4f + (rand() % 100) / 100.0f;
}

void enemies_update(Game *g, float dt)
{
    static int player_dist[MAX_CELLS];
    Position player = { g->player_r, g->player_c };
    int i;

    bfs_distances(g->maze, &player, 1, NULL, player_dist);

    for (i = 0; i < g->enemy_count; i++) {
        Enemy *e = &g->enemy[i];
        float carry = 0.0f;
        int distance, dir;

        if (e->rest > 0.0f)
            e->rest -= dt;

        if (e->moving) {
            e->t += dt * e->speed;
            if (e->t < 1.0f)
                continue;
            carry = e->t - 1.0f;
            e->moving = false;
            e->prev = e->cell;
        }

        distance = player_dist[INDEX(e->cell.r, e->cell.c)];

        if (e->state != ENEMY_RETURN && e->rest <= 0.0f &&
            distance <= ENEMY_TRIGGER_DIST)
            e->state = ENEMY_CHASE;

        if (e->state == ENEMY_CHASE) {
            dir = distance > 0 ? downhill(g->maze, e->cell, player_dist) : -1;

            if (dir >= 0 &&
                e->home_dist[INDEX(e->cell.r + DR[dir], e->cell.c + DC[dir])]
                    <= ENEMY_LEASH)
                enemy_step(e, dir, ENEMY_CHASE_SPEED, carry);
            else if (distance > 0)
                e->state = ENEMY_RETURN;        /* end of the leash */
        }

        if (e->state == ENEMY_RETURN && !e->moving) {
            dir = downhill(g->maze, e->cell, e->home_dist);
            if (dir >= 0) {
                enemy_step(e, dir, ENEMY_CHASE_SPEED, carry);
            } else {
                e->state = ENEMY_IDLE;
                e->rest = ENEMY_REST_TIME;
                e->wait = ENEMY_REST_TIME;
            }
        }

        if ((e->state == ENEMY_IDLE || e->state == ENEMY_PATROL) && !e->moving) {
            e->state = ENEMY_IDLE;
            e->wait -= dt;
            if (e->wait <= 0.0f)
                enemy_patrol(g, e);
        }

        g->enemy_r[i] = e->cell.r;
        g->enemy_c[i] = e->cell.c;
    }
}
