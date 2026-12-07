// Assigned member: Faith  |  Task: Maze generation (binary tree)
#ifndef MAZE_H
#define MAZE_H

#include <stdbool.h>
#include "config.h"

/* The four directions (same order as the movement module). */
typedef enum {
    DIR_UP = 0,
    DIR_RIGHT,
    DIR_DOWN,
    DIR_LEFT
} Direction;

extern const int DR[4];   /* row offset of each direction    */
extern const int DC[4];   /* column offset of each direction */

/* Which cells belong to the level's shape (a letter or a square). */
typedef struct {
    int  rows, cols;
    bool inside[MAX_ROWS][MAX_COLS];
} Shape;

/* ============================================================
   THE BINARY TREE
   Every maze cell is one node. A cell carves NORTH or EAST, and
   the neighbour it carves into becomes its PARENT. So a node can
   only ever receive two children:
       left  = the WEST  neighbour (it carved EAST  into this cell)
       right = the SOUTH neighbour (it carved NORTH into this cell)
   ============================================================ */
typedef struct TreeNode {
    int r, c;                  /* grid position                     */
    int tree_id;               /* which tree of the forest          */
    struct TreeNode *parent;   /* NULL for a root                   */
    struct TreeNode *left;
    struct TreeNode *right;
} TreeNode;

/* One step of the carving, kept so the animation can replay it. */
typedef struct {
    int  r, c;
    bool can_north, can_east;
    int  choice;               /* DIR_UP, DIR_RIGHT, or -1 (root)   */
} CarveStep;

/* An extra opening that joins two separate trees (letters only). */
typedef struct {
    int r, c;
    Direction dir;
} Bridge;

typedef struct Maze {
    int  rows, cols;
    bool inside[MAX_ROWS][MAX_COLS];
    unsigned char walls[MAX_ROWS][MAX_COLS];  /* bit (1 << dir) = wall */

    TreeNode  node[MAX_ROWS][MAX_COLS];       /* the binary tree nodes */
    TreeNode *roots[MAX_CELLS];
    int tree_count;

    CarveStep steps[MAX_CELLS];
    int step_count;

    Bridge bridges[MAX_CELLS];
    int bridge_count;

    int tallest_height;        /* height of the tallest tree        */
    int leaf_count;            /* nodes with no children            */
} Maze;

Maze *maze_generate(const Shape *shape, unsigned int seed);
void  maze_free(Maze *m);

bool maze_inside(const Maze *m, int r, int c);
bool maze_has_wall(const Maze *m, int r, int c, Direction dir);

/* Binary tree operations */
void      tree_attach(Maze *m, TreeNode *child, Direction carve);
TreeNode *tree_find_root(TreeNode *node);
int       tree_size(const TreeNode *node);
int       tree_height(const TreeNode *node);
int       tree_leaves(const TreeNode *node);

/* Shapes for each level (letters.c) */
void level_shape(int level, Shape *shape);
char level_letter(int level);          /* 0 for square levels */

/* Drawing (maze_draw.c). walls/carved are flat [r * MAX_COLS + c] arrays. */
void maze_draw(const Maze *m, const unsigned char *walls, const bool *carved,
               int x, int y, int cell);

#endif
