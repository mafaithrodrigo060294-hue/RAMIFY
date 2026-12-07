// Assigned member: Cedrix  |  Task: Level reset / next level
#include <stdlib.h>
#include "level.h"
#include "camera.h"
#include "enemy.h"
#include "fog.h"
#include "player.h"
#include "spawn.h"

void level_toast(Game *g, const char *message)
{
    g->toast = message;
    g->toast_time = 2.2f;
}

void level_load(Game *g, bool advance)
{
    static Shape shape;

    if (advance)
        g->level++;                   /* move on BEFORE building the maze */

    maze_free(g->maze);                          /* free old maze       */
    level_shape(g->level, &shape);
    g->maze = maze_generate(&shape, (unsigned int)rand());  /* new seed */

    view_layout(g);
    place_entities(g);                           /* player, exit, enemies */
    player_reset(g);
    enemies_reset(g);

    g->has_key = false;
    g->chest_timer = 0.0f;
    g->toast = NULL;
    g->toast_time = 0.0f;

    if (REFILL_HEARTS_EACH_LEVEL || g->hearts <= 0)
        g->hearts = MAX_HEARTS;

    fog_reset(g);                                /* clear fog of war    */
    fog_update(g, player_radius(g));
}

void level_retry(Game *g)
{
    g->hearts = MAX_HEARTS;
    level_load(g, false);
}

void level_next(Game *g)
{
    level_load(g, true);
}

LevelEvent level_check_arrival(Game *g)
{
    Position here = { g->player_r, g->player_c };

    if (!g->has_key && same_position(here, g->chest)) {
        g->has_key = true;
        g->chest_timer = 0.0f;
        level_toast(g, "KEY FOUND! FIND THE DOOR");
        return LEVEL_GOT_KEY;
    }

    if (player_reached_exit(g)) {
        if (!g->has_key) {
            level_toast(g, "LOCKED! FIND THE KEY");
            return LEVEL_DOOR_LOCKED;
        }
        if (g->level > g->highest_passed)
            g->highest_passed = g->level;
        return LEVEL_WON;
    }

    return LEVEL_NOTHING;
}

/* Caught: lose a heart and go back to the spawn. Key and map are kept. */
bool level_lose_heart(Game *g)
{
    g->hearts--;
    if (g->hearts <= 0)
        return true;

    player_reset(g);
    enemies_reset(g);
    fog_update(g, player_radius(g));
    level_toast(g, "CAUGHT! BACK TO THE START");
    return false;
}
