// Assigned member: ALL MEMBERS (shared)  |  Task: Game settings - customize the game here
#ifndef CONFIG_H
#define CONFIG_H

#include "raylib.h"

/* ============================================================
   CUSTOMIZE: almost every number in the game lives in this file.
   Change a value, save, rebuild. No other file needs editing.
   ============================================================ */

/* ---- Window (about the size of a ten-inch tablet) ---------- */
#define SCREEN_W   1280
#define SCREEN_H   800
#define TARGET_FPS 60

/* ---- Dashed border that surrounds the maze ----------------- */
#define FRAME_X   170
#define FRAME_Y   20
#define FRAME_W   940
#define FRAME_H   760
#define FRAME_PAD 12        /* gap between the border and the maze */

/* ---- Largest maze the arrays can hold ---------------------- */
#define MAX_ROWS  64
#define MAX_COLS  64
#define MAX_CELLS (MAX_ROWS * MAX_COLS)

/* ---- Levels ------------------------------------------------ */
#define LEVEL_WORD        "HELLOWORLD"  /* one letter per level (H E L O W R D are drawn) */
#define LETTER_COLS       50            /* letter bounding box, in cells */
#define LETTER_ROWS       56
#define SQUARE_START_SIZE 40            /* size of the first square level */
#define SQUARE_GROWTH     2             /* cells added per square level   */
#define SQUARE_MAX_SIZE   56            /* never larger than MAX_ROWS     */

/* ---- Camera ------------------------------------------------ */
#define ZOOM_CLOSEUP   2.0f             /* close-up while playing         */
#define ZOOM_TIME      0.8f             /* seconds to zoom in or out      */
#define FOG_CLOSE_TIME 0.35f            /* seconds for the fog to close   */

/* ---- Carving showcase (these add up to 5.7 seconds) -------- */
#define CARVE_BLANK_TIME  0.5f          /* empty grid                     */
#define CARVE_SLOW_TIME   1.5f          /* first few cells, slowly        */
#define CARVE_SLOW_CELLS  8
#define CARVE_FAST_TIME   2.7f          /* the rest, speeding up          */
#define CARVE_BRIDGE_TIME 0.5f          /* extra connecting openings      */
#define CARVE_HOLD_TIME   0.5f          /* finished maze                  */
#define REPLAY_START_SPEED 2.0f         /* slow replay (R): cells per second */

/* ---- Characters -------------------------------------------- */
#define CHARACTER_SIZE   1.0f           /* in the maze: 1.0 fits one cell */
#define LANCELOT_SPEED   6.0f           /* cells per second               */
#define ARCHIVIST_SPEED  9.0f           /* 1.5x Lancelot                  */
#define LANCELOT_RADIUS  6              /* light radius in cells          */
#define ARCHIVIST_RADIUS 4

/* ---- Enemies ----------------------------------------------- */
#define MAX_ENEMIES        2
#define ENEMY_CHASE_SPEED  5.0f
#define ENEMY_PATROL_SPEED 2.0f
#define ENEMY_TRIGGER_DIST 3            /* chase starts this many path cells away */
#define ENEMY_LEASH        7            /* gives up this far from its spawn       */
#define ENEMY_PATROL_RANGE 2            /* idle wandering distance                */
#define ENEMY_REST_TIME    1.0f         /* breather after returning home          */

/* ---- Rules ------------------------------------------------- */
#define MAX_HEARTS               3
#define REFILL_HEARTS_EACH_LEVEL 1      /* 0 = hearts carry over to the next level */
#define CAUGHT_TIME              1.0f   /* attack animation before respawning      */

/* ---- Saving ------------------------------------------------ */
#define SAVE_SLOTS 3
#define SAVE_FILE  "ramify_save.dat"

/* ---- Fog --------------------------------------------------- */
#define EXPLORED_DIM_ALPHA 60           /* 0 = explored paths are not dimmed at all */
#define FOG_TOGGLE_KEY     KEY_M

/* ---- Colours  (red, green, blue, alpha) -------------------- */
#define COL_FLOOR        ((Color){255, 214, 128, 255})  /* carved path        */
#define COL_UNCARVED     ((Color){176, 142, 102, 255})  /* grid before carving*/
#define COL_WALL         ((Color){226,  78,  30, 255})  /* orange-red walls   */
#define COL_BORDER       ((Color){175, 255, 250, 255})  /* dashed border      */
#define COL_BRIDGE       ((Color){ 40, 190, 255, 255})  /* extra openings     */
#define COL_CURSOR       ((Color){235,  20,  30, 255})  /* carving red dot    */
#define COL_TREE_LEFT    ((Color){130,  60, 220, 255})  /* left child link    */
#define COL_TREE_RIGHT   ((Color){  0, 130, 110, 255})  /* right child link   */
#define COL_TITLE_A      ((Color){140,  82, 255, 255})  /* RAMIFY gradient    */
#define COL_TITLE_B      ((Color){255, 145,  77, 255})

#endif
