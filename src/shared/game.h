// Assigned member: ALL MEMBERS (shared)  |  Task: Game data shared by every module
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include "raylib.h"
#include "config.h"
#include "maze.h"

typedef struct {
    int r, c;
} Position;

typedef enum {
    CHAR_LANCELOT = 0,
    CHAR_ARCHIVIST = 1
} CharacterType;

typedef enum {
    ENEMY_IDLE,
    ENEMY_PATROL,
    ENEMY_CHASE,
    ENEMY_RETURN
} EnemyState;

typedef struct {
    Position home, cell, prev;
    float t;                    /* 0..1 progress between prev and cell */
    bool  moving;
    float speed;                /* cells per second of the current step */
    EnemyState state;
    float wait;                 /* pause before the next patrol step    */
    float rest;                 /* ignores the player while above zero  */
    int   facing;               /* -1 left, 1 right                     */
    int   home_dist[MAX_CELLS]; /* path distance from home to each cell */
} Enemy;

typedef struct Game {
    /* positions (names kept from the original movement module) */
    int player_r, player_c;
    int exit_r,   exit_c;
    int enemy_r[MAX_ENEMIES];
    int enemy_c[MAX_ENEMIES];

    /* player animation */
    int   prev_r, prev_c;
    float move_t;
    bool  moving;
    int   tap_dir;              /* last pressed direction, -1 = none    */
    int   held_dir;             /* most recently pressed direction      */

    /* things in the maze */
    Position spawn;
    Position chest;
    int   chest_variant;        /* 0 red, 1 gold, 2 brown               */
    float chest_timer;          /* time since it was opened             */
    bool  has_key;
    Enemy enemy[MAX_ENEMIES];
    int   enemy_count;
    int   route_dist[MAX_CELLS];/* distance from the spawn-key-exit route */
    int   route_length;         /* steps of the shortest full solution    */

    /* fog */
    bool seen[MAX_ROWS][MAX_COLS];
    bool fog_on;

    /* progress */
    int level;
    int highest_passed;
    int hearts;
    CharacterType character;

    Maze *maze;

    /* where the maze is drawn */
    int cell, maze_x, maze_y;

    float clock;                /* animation time */
    const char *toast;          /* short message on screen */
    float toast_time;
    bool god_mode;              /* only used by testing tools */
} Game;

#endif
