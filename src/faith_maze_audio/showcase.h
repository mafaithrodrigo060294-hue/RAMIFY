// Assigned member: Faith  |  Task: Maze generation (binary tree) - carving showcase
#ifndef SHOWCASE_H
#define SHOWCASE_H

#include "game.h"

typedef struct {
    unsigned char walls[MAX_CELLS];   /* walls as currently shown */
    bool  carved[MAX_CELLS];
    int   applied, bridges_applied;
    int   current;                    /* step under the cursor, -1 = none */
    bool  considering;                /* showing the choice before carving */
    float time;                       /* fast mode: seconds   */
    float progress;                   /* slow mode: in cells  */
    float speed;
    bool  slow, hold, tree_view, zoom, finished;
} Carve;

void carve_start(Carve *s, const Maze *m, bool slow);
void carve_update(Carve *s, const Maze *m, float dt);
void carve_draw(const Carve *s, const Game *g);          /* the maze area  */
void carve_draw_panel(const Carve *s, const Maze *m);    /* text in margins */

#endif
