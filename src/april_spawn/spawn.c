// Assigned member: April  |  Task: Randomized player/enemy spawn point, exit, loot
#include <stdlib.h>
#include <string.h>
#include "spawn.h"
#include "enemy.h"

#define INDEX(r, c) ((r) * MAX_COLS + (c))

bool same_position(Position a, Position b)
{
    return a.r == b.r && a.c == b.c;
}

static int manhattan(Position a, Position b)
{
    return abs(a.r - b.r) + abs(a.c - b.c);
}

void bfs_distances(const Maze *m, const Position *sources, int source_count,
                   const bool *blocked, int *dist)
{
    static int queue[MAX_CELLS];
    int front = 0, rear = 0;
    int i, d;

    for (i = 0; i < MAX_CELLS; i++)
        dist[i] = -1;

    for (i = 0; i < source_count; i++) {
        int at = INDEX(sources[i].r, sources[i].c);

        if (dist[at] != -1)
            continue;
        dist[at] = 0;
        queue[rear++] = at;
    }

    while (front < rear) {
        int at = queue[front++];
        int r = at / MAX_COLS;
        int c = at % MAX_COLS;

        for (d = 0; d < 4; d++) {
            int next;

            if (maze_has_wall(m, r, c, (Direction)d))
                continue;

            next = INDEX(r + DR[d], c + DC[d]);
            if (dist[next] != -1 || (blocked != NULL && blocked[next]))
                continue;

            dist[next] = dist[at] + 1;
            queue[rear++] = next;
        }
    }
}

/* Cell with the largest distance; ties are broken randomly. */
static Position farthest_cell(const Maze *m, const int *dist)
{
    Position best = { 0, 0 };
    int best_dist = -1, ties = 0;
    int r, c;

    for (r = 0; r < m->rows; r++) {
        for (c = 0; c < m->cols; c++) {
            int d = dist[INDEX(r, c)];

            if (!m->inside[r][c] || d < best_dist)
                continue;

            if (d > best_dist) {
                best_dist = d;
                ties = 0;
            }
            ties++;
            if (rand() % ties == 0) {
                best.r = r;
                best.c = c;
            }
        }
    }
    return best;
}

/* Walk from `from` back to the BFS source, marking every cell passed. */
static void mark_path(const Maze *m, const int *dist, Position from, bool *mark)
{
    Position at = from;

    mark[INDEX(at.r, at.c)] = true;

    while (dist[INDEX(at.r, at.c)] > 0) {
        int d;

        for (d = 0; d < 4; d++) {
            Position next = { at.r + DR[d], at.c + DC[d] };

            if (!maze_has_wall(m, at.r, at.c, (Direction)d) &&
                dist[INDEX(next.r, next.c)] == dist[INDEX(at.r, at.c)] - 1) {
                at = next;
                break;
            }
        }
        mark[INDEX(at.r, at.c)] = true;
    }
}

static int mark_to_sources(const Maze *m, const bool *mark, Position *list)
{
    int r, c, count = 0;

    for (r = 0; r < m->rows; r++) {
        for (c = 0; c < m->cols; c++) {
            if (mark[INDEX(r, c)]) {
                list[count].r = r;
                list[count].c = c;
                count++;
            }
        }
    }
    return count;
}

/*
 * Enemy rules: on a side branch (never on the route), not near the spawn,
 * chest or door. `strictness` is relaxed if no cell qualifies.
 */
static bool enemy_cell_ok(const Game *g, Position p, int strictness,
                          const int *spawn_dist, const int *chest_dist,
                          const int *exit_dist)
{
    int at = INDEX(p.r, p.c);
    int side = g->route_dist[at];
    Position exit_pos = { g->exit_r, g->exit_c };
    int i;

    if (side < 1 || manhattan(p, g->spawn) <= 1)
        return false;
    if (same_position(p, g->chest) || same_position(p, exit_pos))
        return false;

    for (i = 0; i < g->enemy_count; i++)
        if (same_position(p, g->enemy[i].home))
            return false;

    if (strictness >= 2) {
        /* 2-3 cells off the route: close enough to hear you pass by */
        if (side < 2 || side > 3)
            return false;
        if (chest_dist[at] < ENEMY_LEASH + 3 || exit_dist[at] < ENEMY_LEASH + 3)
            return false;
        for (i = 0; i < g->enemy_count; i++) {
            Position other = g->enemy[i].home;
            if (manhattan(p, other) < 12)
                return false;
        }
    }
    if (strictness >= 1 && (side < 2 || spawn_dist[at] < 12))
        return false;

    return true;
}

bool place_entities(Game *g)
{
    static int spawn_dist[MAX_CELLS], chest_dist[MAX_CELLS], exit_dist[MAX_CELLS];
    static int first[MAX_CELLS];
    static bool route[MAX_CELLS], blocked[MAX_CELLS];
    static Position list[MAX_CELLS];
    const Maze *m = g->maze;
    Position start = { 0, 0 }, end_a, end_b, exit_pos;
    int count, r, c, attempt;

    /* ---- 1. the two cells farthest apart = spawn and exit ---- */
    for (r = 0; r < m->rows; r++)
        for (c = 0; c < m->cols; c++)
            if (m->inside[r][c]) {
                start.r = r;
                start.c = c;
            }

    bfs_distances(m, &start, 1, NULL, first);
    end_a = farthest_cell(m, first);
    bfs_distances(m, &end_a, 1, NULL, first);
    end_b = farthest_cell(m, first);

    if (rand() % 2 == 0) {          /* random which end you start at */
        g->spawn = end_a;
        exit_pos = end_b;
    } else {
        g->spawn = end_b;
        exit_pos = end_a;
    }
    g->exit_r = exit_pos.r;
    g->exit_c = exit_pos.c;

    /* ---- 2. chest with the key: down the longest side branch ---- */
    bfs_distances(m, &g->spawn, 1, NULL, spawn_dist);
    memset(route, 0, sizeof(route));
    mark_path(m, spawn_dist, exit_pos, route);

    count = mark_to_sources(m, route, list);
    bfs_distances(m, list, count, NULL, first);
    g->chest = farthest_cell(m, first);
    g->chest_variant = rand() % 3;

    /* the full route is spawn -> chest -> exit */
    mark_path(m, spawn_dist, g->chest, route);
    count = mark_to_sources(m, route, list);
    bfs_distances(m, list, count, NULL, g->route_dist);

    bfs_distances(m, &g->chest, 1, NULL, chest_dist);
    bfs_distances(m, &exit_pos, 1, NULL, exit_dist);
    g->route_length = spawn_dist[INDEX(g->chest.r, g->chest.c)] +
                      chest_dist[INDEX(exit_pos.r, exit_pos.c)];

    /* ---- 3. two enemies, validated so the way is never blocked ---- */
    for (attempt = 0; attempt < 50; attempt++) {
        int strictness;

        g->enemy_count = 0;

        while (g->enemy_count < MAX_ENEMIES) {
            int found = 0;

            for (strictness = 2; strictness >= 0 && found == 0; strictness--) {
                for (r = 0; r < m->rows; r++) {
                    for (c = 0; c < m->cols; c++) {
                        Position p = { r, c };

                        if (m->inside[r][c] &&
                            enemy_cell_ok(g, p, strictness, spawn_dist,
                                          chest_dist, exit_dist))
                            list[found++] = p;
                    }
                }
            }
            if (found == 0)
                break;

            enemy_init(&g->enemy[g->enemy_count], m, list[rand() % found]);
            g->enemy_count++;
        }

        /* BFS check: treat enemy homes as walls and reach key then exit */
        memset(blocked, 0, sizeof(blocked));
        for (c = 0; c < g->enemy_count; c++)
            blocked[INDEX(g->enemy[c].home.r, g->enemy[c].home.c)] = true;

        bfs_distances(m, &g->spawn, 1, blocked, first);
        if (first[INDEX(g->chest.r, g->chest.c)] >= 0 &&
            first[INDEX(exit_pos.r, exit_pos.c)] >= 0)
            return true;
    }

    g->enemy_count = 0;             /* never ship a blocked level */
    return false;
}
