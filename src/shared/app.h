// Assigned member: ALL MEMBERS (shared)  |  Task: Game flow (which screen is showing)
#ifndef APP_H
#define APP_H

#include "game.h"

typedef enum {
    SCREEN_TITLE, SCREEN_CHARACTER, SCREEN_SAVES, SCREEN_GALLERY,
    SCREEN_CARVE, SCREEN_REVEAL, SCREEN_PLAY, SCREEN_CAUGHT,
    SCREEN_ZOOM_OUT, SCREEN_WIN, SCREEN_LOSE
} Screen;

void   app_init(unsigned int seed);
void   app_update(float dt);
void   app_draw(void);
void   app_shutdown(void);
bool   app_should_quit(void);

/* used by testing tools */
Game  *app_game(void);
Screen app_screen(void);
void   app_start_level(int level);

#endif
