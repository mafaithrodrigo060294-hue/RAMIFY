/*
 * RAMIFY - shared program entry point.
 *
 * This is a shared file, so it intentionally has no individual member name.
 * Keep main small: window setup, the game loop, and orderly shutdown belong
 * here. Feature logic lives in the modules under src/.
 */
#include "game.h"

int main(void) {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "RAMIFY - Binary Tree Maze Adventure");
    SetExitKey(KEY_NULL); /* ESC belongs to RAMIFY's pause/menu controls. */
    SetTargetFPS(60);

    Game game;
    if (!game_initialize(&game)) {
        CloseWindow();
        return 1;
    }

    while (!WindowShouldClose() && !game.should_close) {
        float delta_time = GetFrameTime();
        game_update(&game, delta_time);
        game_draw(&game);
    }

    game_shutdown(&game);
    CloseWindow();
    return 0;
}
