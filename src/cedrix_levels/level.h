// Assigned member: Cedrix  |  Task: Level reset / next level
#ifndef LEVEL_H
#define LEVEL_H

#include "game.h"

typedef enum {
    LEVEL_NOTHING,
    LEVEL_GOT_KEY,
    LEVEL_DOOR_LOCKED,
    LEVEL_WON
} LevelEvent;

void       level_load(Game *g, bool advance);   /* build a fresh maze */
void       level_retry(Game *g);                /* same level, full hearts */
void       level_next(Game *g);
LevelEvent level_check_arrival(Game *g);        /* call after each step */
bool       level_lose_heart(Game *g);           /* true = game over */
void       level_toast(Game *g, const char *message);

#endif
