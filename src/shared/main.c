// Assigned member: ALL MEMBERS (shared)  |  Task: Program start and main loop
#include <time.h>
#include "raylib.h"
#include "app.h"

int main(void)
{
    RenderTexture2D target = { 0 };
    float scale, fit_h;
    int monitor;

    InitWindow(SCREEN_W, SCREEN_H, "RAMIFY");
    ChangeDirectory(GetApplicationDirectory());   /* so assets/ is found */
    SetExitKey(KEY_NULL);                         /* Esc pauses instead  */
    SetTargetFPS(TARGET_FPS);
    InitAudioDevice();

    /* shrink the window only if the screen is too small (e.g. 1366x768) */
    monitor = GetCurrentMonitor();
    scale = (float)(GetMonitorWidth(monitor) - 20) / SCREEN_W;
    fit_h = (float)(GetMonitorHeight(monitor) - 100) / SCREEN_H;
    if (fit_h < scale)
        scale = fit_h;
    if (scale > 0.0f && scale < 1.0f) {
        SetWindowSize((int)(SCREEN_W * scale), (int)(SCREEN_H * scale));
        SetWindowPosition(10, 40);
        SetMouseScale(1.0f / scale, 1.0f / scale);
        target = LoadRenderTexture(SCREEN_W, SCREEN_H);
        SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
    } else {
        scale = 1.0f;
    }

    app_init((unsigned int)time(NULL));

    while (!WindowShouldClose() && !app_should_quit()) {
        app_update(GetFrameTime());

        if (scale < 1.0f) {
            Rectangle from = { 0, 0, (float)SCREEN_W, -(float)SCREEN_H };
            Rectangle to = { 0, 0, SCREEN_W * scale, SCREEN_H * scale };

            BeginTextureMode(target);
            app_draw();
            EndTextureMode();
            BeginDrawing();
            DrawTexturePro(target.texture, from, to, (Vector2){ 0, 0 }, 0.0f, WHITE);
            EndDrawing();
        } else {
            BeginDrawing();
            app_draw();
            EndDrawing();
        }
    }

    app_shutdown();
    if (target.id != 0)
        UnloadRenderTexture(target);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
