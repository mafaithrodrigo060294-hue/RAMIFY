#include <stdbool.h>
#include <stddef.h>

typedef enum {
    DIR_UP = 0,
    DIR_RIGHT,
    DIR_DOWN,
    DIR_LEFT
} Direction;


typedef struct Maze Maze;

typedef struct Game {
    int player_r, player_c;     /* player position            */
    int exit_r,   exit_c;       /* exit position              */
    int enemy_r[2];             /* enemy rows    (enemy 0, 1) */
    int enemy_c[2];             /* enemy columns (enemy 0, 1) */
} Game;

/* Provided by the maze module: true if there is a wall on side `dir`
 * of the cell (r, c). */
bool maze_has_wall(const Maze *m, int r, int c, Direction dir);

/* Row/column offsets for each direction (indexed by Direction) */
static const int DR[4] = { -1, 0, 1, 0 };
static const int DC[4] = {  0, 1, 0, -1 };

/*
 * player_move
 * If there is a wall in direction `dir`, the move is blocked (return).
 * Otherwise update player_r / player_c by `dir`.
 */
void player_move(Game *g, const Maze *m, Direction dir)
{
    if (g == NULL || m == NULL) return;

    if (maze_has_wall(m, g->player_r, g->player_c, dir)) {
        return;                         /* blocked */
    }

    g->player_r += DR[dir];
    g->player_c += DC[dir];
}

/* True when the player is standing on the exit: player_r/c == exit_r/c */
bool player_reached_exit(const Game *g)
{
    return g->player_r == g->exit_r &&
           g->player_c == g->exit_c;
}

/* True when the player is on either enemy: player_r/c == enemy_r/c[0] or [1] */
bool player_hit_enemy(const Game *g)
{
    for (int i = 0; i < 2; i++) {
        if (g->player_r == g->enemy_r[i] &&
            g->player_c == g->enemy_c[i]) {
            return true;
        }
    }
    return false;
}




