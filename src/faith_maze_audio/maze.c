// Assigned member: Faith  |  Task: Maze generation (binary tree)
#include <stdlib.h>
#include <string.h>
#include "maze.h"

const int DR[4] = { -1, 0, 1,  0 };
const int DC[4] = {  0, 1, 0, -1 };

/* ---------------------------------------------------------------- */
/*  Small helpers                                                   */
/* ---------------------------------------------------------------- */
bool maze_inside(const Maze *m, int r, int c)
{
    return r >= 0 && r < m->rows && c >= 0 && c < m->cols && m->inside[r][c];
}

bool maze_has_wall(const Maze *m, int r, int c, Direction dir)
{
    if (!maze_inside(m, r, c))
        return true;
    return (m->walls[r][c] & (1 << dir)) != 0;
}

/* Remove the wall on both sides of the line between two cells. */
static void maze_open(Maze *m, int r, int c, Direction dir)
{
    int nr = r + DR[dir];
    int nc = c + DC[dir];
    int back = (dir + 2) % 4;

    m->walls[r][c]   &= (unsigned char)~(1 << dir);
    m->walls[nr][nc] &= (unsigned char)~(1 << back);
}

/* ---------------------------------------------------------------- */
/*  Binary tree operations                                          */
/* ---------------------------------------------------------------- */

/* Link `child` under the neighbour it carved into. */
void tree_attach(Maze *m, TreeNode *child, Direction carve)
{
    TreeNode *parent = &m->node[child->r + DR[carve]][child->c + DC[carve]];

    child->parent = parent;

    if (carve == DIR_RIGHT)
        parent->left = child;      /* child sits WEST of its parent  */
    else
        parent->right = child;     /* child sits SOUTH of its parent */

    maze_open(m, child->r, child->c, carve);
}

/* Climb parent links until the root. */
TreeNode *tree_find_root(TreeNode *node)
{
    while (node != NULL && node->parent != NULL)
        node = node->parent;
    return node;
}

/* Number of nodes in the subtree (post-order). */
int tree_size(const TreeNode *node)
{
    if (node == NULL)
        return 0;
    return 1 + tree_size(node->left) + tree_size(node->right);
}

/* Longest root-to-leaf chain, counted in nodes. */
int tree_height(const TreeNode *node)
{
    int lh, rh;

    if (node == NULL)
        return 0;

    lh = tree_height(node->left);
    rh = tree_height(node->right);
    return 1 + (lh > rh ? lh : rh);
}

/* Nodes with no children = dead ends of the tree. */
int tree_leaves(const TreeNode *node)
{
    if (node == NULL)
        return 0;
    if (node->left == NULL && node->right == NULL)
        return 1;
    return tree_leaves(node->left) + tree_leaves(node->right);
}

/* Pre-order traversal: stamp every node with its tree number. */
static void tree_label(TreeNode *node, int id)
{
    if (node == NULL)
        return;

    node->tree_id = id;
    tree_label(node->left, id);
    tree_label(node->right, id);
}

/* ---------------------------------------------------------------- */
/*  STEP 1: the binary tree algorithm                               */
/*  Visit every cell row by row. Carve NORTH or EAST (50/50).       */
/* ---------------------------------------------------------------- */
static void carve_binary_tree(Maze *m)
{
    int r, c;

    for (r = 0; r < m->rows; r++) {
        for (c = 0; c < m->cols; c++) {
            CarveStep step;

            if (!m->inside[r][c])
                continue;

            step.r = r;
            step.c = c;
            step.can_north = maze_inside(m, r - 1, c);
            step.can_east  = maze_inside(m, r, c + 1);
            step.choice = -1;

            /* CUSTOMIZE: change the 50/50 coin flip here to bias the maze. */
            if (step.can_north && step.can_east)
                step.choice = (rand() % 2 == 0) ? DIR_UP : DIR_RIGHT;
            else if (step.can_north)
                step.choice = DIR_UP;
            else if (step.can_east)
                step.choice = DIR_RIGHT;

            if (step.choice >= 0)
                tree_attach(m, &m->node[r][c], (Direction)step.choice);
            else
                m->roots[m->tree_count++] = &m->node[r][c];   /* new root */

            m->steps[m->step_count++] = step;
        }
    }
}

/* ---------------------------------------------------------------- */
/*  STEP 2: letters have curved/stepped edges, so the algorithm     */
/*  produces several trees (a "forest"). Join them with the fewest  */
/*  openings possible, so there is still exactly one route between   */
/*  any two cells.                                                  */
/* ---------------------------------------------------------------- */
static int set_find(int *set, int x)
{
    while (set[x] != x) {
        set[x] = set[set[x]];
        x = set[x];
    }
    return x;
}

static void join_forest(Maze *m)
{
    static Bridge candidate[MAX_CELLS * 2];
    static int set[MAX_CELLS];
    int count = 0;
    int r, c, i;

    for (i = 0; i < m->tree_count; i++) {
        tree_label(m->roots[i], i);
        set[i] = i;
    }

    /* every wall that separates two different trees */
    for (r = 0; r < m->rows; r++) {
        for (c = 0; c < m->cols; c++) {
            int d;

            if (!m->inside[r][c])
                continue;

            for (d = DIR_UP; d <= DIR_RIGHT; d++) {
                int nr = r + DR[d];
                int nc = c + DC[d];

                if (maze_inside(m, nr, nc) &&
                    m->node[r][c].tree_id != m->node[nr][nc].tree_id) {
                    candidate[count].r = r;
                    candidate[count].c = c;
                    candidate[count].dir = (Direction)d;
                    count++;
                }
            }
        }
    }

    /* shuffle so the openings are different every time */
    for (i = count - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Bridge tmp = candidate[i];
        candidate[i] = candidate[j];
        candidate[j] = tmp;
    }

    for (i = 0; i < count; i++) {
        Bridge b = candidate[i];
        int a_set = set_find(set, m->node[b.r][b.c].tree_id);
        int b_set = set_find(set, m->node[b.r + DR[b.dir]][b.c + DC[b.dir]].tree_id);

        if (a_set != b_set) {
            set[a_set] = b_set;
            maze_open(m, b.r, b.c, b.dir);
            m->bridges[m->bridge_count++] = b;
        }
    }
}

/* ---------------------------------------------------------------- */
Maze *maze_generate(const Shape *shape, unsigned int seed)
{
    Maze *m = (Maze *)calloc(1, sizeof(Maze));
    int r, c, i;

    if (m == NULL)
        return NULL;

    srand(seed);
    m->rows = shape->rows;
    m->cols = shape->cols;

    /* start as a full grid: every cell has all four walls */
    for (r = 0; r < m->rows; r++) {
        for (c = 0; c < m->cols; c++) {
            m->inside[r][c] = shape->inside[r][c];
            m->walls[r][c] = 0x0F;
            m->node[r][c].r = r;
            m->node[r][c].c = c;
        }
    }

    carve_binary_tree(m);
    join_forest(m);

    for (i = 0; i < m->tree_count; i++) {
        int h = tree_height(m->roots[i]);

        if (h > m->tallest_height)
            m->tallest_height = h;
        m->leaf_count += tree_leaves(m->roots[i]);
    }

    return m;
}

void maze_free(Maze *m)
{
    free(m);
}
