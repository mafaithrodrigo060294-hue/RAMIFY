// Assigned member: ALL MEMBERS (shared)  |  Task: Game flow (which screen is showing)
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "audio.h"
#include "camera.h"
#include "enemy.h"
#include "fog.h"
#include "level.h"
#include "player.h"
#include "save.h"
#include "showcase.h"
#include "title_bg.h"
#include "ui.h"

typedef enum {
    OVERLAY_NONE, OVERLAY_PAUSE, OVERLAY_PROMPT, OVERLAY_SLOTS, OVERLAY_REPLAY
} Overlay;

static Game game;
static Screen screen;
static Overlay overlay;
static float timer, screen_clock;
static int selected, overlay_selected;
static bool leave_after_save, quit;
static SaveData saves;
static Carve carve, replay;
static const char *menu_toast;
static float menu_toast_time;

Game *app_game(void) { return &game; }
Screen app_screen(void) { return screen; }
bool app_should_quit(void) { return quit; }

static void go(Screen next)
{
    screen = next;
    overlay = OVERLAY_NONE;
    timer = 0.0f;
    selected = 0;
}

static void open_overlay(Overlay next)
{
    overlay = next;
    overlay_selected = 0;
}

static void begin_showcase(void)
{
    carve_start(&carve, game.maze, false);
    go(SCREEN_CARVE);
}

static void new_run(int level, int passed, CharacterType who)
{
    game.character = who;
    game.level = level;
    game.highest_passed = passed;
    game.hearts = MAX_HEARTS;
    game.fog_on = true;
    level_load(&game, false);
    begin_showcase();
}

void app_start_level(int level)
{
    new_run(level, level - 1, game.character);
}

void app_init(unsigned int seed)
{
    srand(seed);
    memset(&game, 0, sizeof(game));
    game.fog_on = true;
    quit = false;
    audio_init();
    go(SCREEN_TITLE);
}

void app_shutdown(void)
{
    audio_shutdown();
    title_bg_shutdown();
    maze_free(game.maze);
    game.maze = NULL;
}

static void to_title(void)
{
    go(SCREEN_TITLE);
}

static void update_overlay(float dt)
{
    int pick;

    if (overlay == OVERLAY_REPLAY) {
        carve_update(&replay, game.maze, dt);
        if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ESCAPE))
            overlay = OVERLAY_NONE;
        return;
    }

    if (overlay == OVERLAY_PAUSE) {
        pick = ui_menu_update(MENU_PAUSE, &overlay_selected);
        if (IsKeyPressed(KEY_ESCAPE) || pick == 0) {
            overlay = OVERLAY_NONE;
        } else if (pick == 1) {
            leave_after_save = false;
            save_read(&saves);
            open_overlay(OVERLAY_SLOTS);
        } else if (pick == 2) {
            level_retry(&game);
            begin_showcase();
        } else if (pick == 3) {
            open_overlay(OVERLAY_PROMPT);
        }
    } else if (overlay == OVERLAY_PROMPT) {
        pick = ui_menu_update(MENU_PROMPT, &overlay_selected);
        if (IsKeyPressed(KEY_ESCAPE) || pick == 2) {
            overlay = OVERLAY_NONE;              /* stay in the game */
        } else if (pick == 0) {
            leave_after_save = true;
            save_read(&saves);
            open_overlay(OVERLAY_SLOTS);
        } else if (pick == 1) {
            to_title();
        }
    } else if (overlay == OVERLAY_SLOTS) {
        pick = ui_menu_update(MENU_SAVES, &overlay_selected);
        if (IsKeyPressed(KEY_ESCAPE) || pick == SAVE_SLOTS) {
            open_overlay(leave_after_save ? OVERLAY_PROMPT : OVERLAY_PAUSE);
        } else if (pick >= 0) {
            int kept = save_store(pick, game.highest_passed, game.character);

            menu_toast = kept < 0 ? "SAVE FAILED"
                       : kept > game.highest_passed ? "SAVED - BEST LEVEL KEPT"
                       : "PROGRESS SAVED";
            menu_toast_time = 2.0f;
            if (leave_after_save)
                to_title();
            else
                open_overlay(OVERLAY_PAUSE);
        }
    }
}

/* Esc/star pauses, R replays the carving, M toggles the fog. */
static bool in_level_keys(void)
{
    if (IsKeyPressed(KEY_ESCAPE) || ui_star_clicked()) {
        open_overlay(OVERLAY_PAUSE);
        return true;
    }
    if (IsKeyPressed(KEY_R)) {
        carve_start(&replay, game.maze, true);
        open_overlay(OVERLAY_REPLAY);
        return true;
    }
    if (IsKeyPressed(FOG_TOGGLE_KEY))
        game.fog_on = !game.fog_on;
    return false;
}

static void update_play(float dt)
{
    if (in_level_keys())
        return;

    if (game.has_key)
        game.chest_timer += dt;

    if (player_update(&game, dt)) {
        LevelEvent event = level_check_arrival(&game);

        if (event == LEVEL_GOT_KEY)
            audio_play(SFX_KEY);
        if (event == LEVEL_WON) {
            audio_play(SFX_DOOR);
            audio_play(SFX_LEVEL_COMPLETE);
            game.moving = false;
            game.prev_r = game.player_r;
            game.prev_c = game.player_c;
            game.toast_time = 0.0f;
            go(SCREEN_ZOOM_OUT);
            return;
        }
    }

    enemies_update(&game, dt);

    if (!game.god_mode && player_hit_enemy(&game)) {
        audio_play(SFX_CAUGHT);
        go(SCREEN_CAUGHT);
    }
}

void app_update(float dt)
{
    int pick;

    if (dt > 0.05f)
        dt = 0.05f;
    game.clock += dt;
    screen_clock += dt;
    if (menu_toast_time > 0)
        menu_toast_time -= dt;

    audio_music(screen <= SCREEN_GALLERY ? MUSIC_TITLE : MUSIC_GAME);
    audio_update();
    audio_running(screen == SCREEN_PLAY && overlay == OVERLAY_NONE && game.moving);

    if (overlay != OVERLAY_NONE) {
        update_overlay(dt);
        return;
    }

    timer += dt;
    if (game.toast_time > 0)
        game.toast_time -= dt;

    switch (screen) {
    case SCREEN_TITLE:
        title_bg_update(dt);
        pick = ui_menu_update(MENU_TITLE, &selected);
        if (pick == 0) {
            go(SCREEN_CHARACTER);
        } else if (pick == 1) {
            quit = true;
        } else if (pick == 2) {
            save_read(&saves);
            go(SCREEN_SAVES);
        } else if (IsKeyPressed(KEY_G)) {
            go(SCREEN_GALLERY);
        }
        break;

    case SCREEN_CHARACTER:
        pick = ui_menu_update(MENU_CHARACTER, &selected);
        if (IsKeyPressed(KEY_ESCAPE))
            go(SCREEN_TITLE);
        else if (pick == 2)
            new_run(1, 0, (CharacterType)selected);
        break;

    case SCREEN_SAVES:
        pick = ui_menu_update(MENU_SAVES, &selected);
        if (IsKeyPressed(KEY_ESCAPE) || pick == SAVE_SLOTS) {
            go(SCREEN_TITLE);
        } else if (pick >= 0 && saves.slot[pick].used) {
            int passed = saves.slot[pick].level_passed;

            new_run(passed + 1, passed, (CharacterType)saves.slot[pick].character);
        }
        break;

    case SCREEN_GALLERY:
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_G))
            go(SCREEN_TITLE);
        break;

    case SCREEN_CARVE:
        if (in_level_keys())
            break;
        carve_update(&carve, game.maze, dt);
        if (carve.finished || IsKeyPressed(KEY_SPACE))
            go(SCREEN_REVEAL);
        break;

    case SCREEN_REVEAL:                         /* fog closes, then zoom */
        if (in_level_keys())
            break;
        if (timer >= FOG_CLOSE_TIME + ZOOM_TIME || IsKeyPressed(KEY_SPACE))
            go(SCREEN_PLAY);
        break;

    case SCREEN_PLAY:
        update_play(dt);
        break;

    case SCREEN_CAUGHT:
        if (timer >= CAUGHT_TIME) {
            if (level_lose_heart(&game)) {
                audio_play(SFX_GAME_OVER);
                go(SCREEN_LOSE);
            } else {
                go(SCREEN_PLAY);
            }
        }
        break;

    case SCREEN_ZOOM_OUT:
        if (timer >= ZOOM_TIME + 0.6f)
            go(SCREEN_WIN);
        break;

    case SCREEN_WIN:
        pick = ui_menu_update(MENU_WIN, &selected);
        if (pick == 0) {
            level_next(&game);
            begin_showcase();
        } else if (pick == 1) {
            open_overlay(OVERLAY_PROMPT);
        }
        break;

    case SCREEN_LOSE:
        pick = ui_menu_update(MENU_LOSE, &selected);
        if (pick == 0) {
            level_retry(&game);
            begin_showcase();
        } else if (pick == 1) {
            to_title();
        }
        break;
    }
}

/* zoom: 0 = whole maze, 1 = close-up.  fog: 0 = none, 1 = full */
static void draw_world(float zoom, float fog)
{
    Camera2D camera;
    float r, c;

    player_grid_pos(&game, &r, &c);
    camera = view_camera(&game, view_point(&game, r, c), zoom, ZOOM_CLOSEUP);

    BeginScissorMode(FRAME_X + 3, FRAME_Y + 3, FRAME_W - 6, FRAME_H - 6);
    BeginMode2D(camera);
    maze_draw(game.maze, &game.maze->walls[0][0], NULL,
              game.maze_x, game.maze_y, game.cell);
    ui_draw_entities(&game, fog, screen == SCREEN_CAUGHT);
    EndMode2D();
    EndScissorMode();

    ui_draw_hud(&game);
}

void app_draw(void)
{
    float t;

    ClearBackground(BLACK);

    if (overlay == OVERLAY_REPLAY) {
        carve_draw(&replay, &game);
        ui_draw_hud(&game);
        carve_draw_panel(&replay, game.maze);
        return;
    }

    switch (screen) {
    case SCREEN_TITLE:     ui_draw_title(selected); break;
    case SCREEN_CHARACTER: ui_draw_character(selected, screen_clock); break;
    case SCREEN_SAVES:     ui_draw_saves(&saves, selected, "SAVED GAMES"); break;
    case SCREEN_GALLERY:   ui_draw_gallery(screen_clock); break;
    case SCREEN_CARVE:
        carve_draw(&carve, &game);
        ui_draw_hud(&game);
        carve_draw_panel(&carve, game.maze);
        break;
    case SCREEN_REVEAL:
        t = (timer - FOG_CLOSE_TIME) / ZOOM_TIME;
        draw_world(t, timer < FOG_CLOSE_TIME ? timer / FOG_CLOSE_TIME : 1.0f);
        break;
    case SCREEN_PLAY:
        draw_world(1.0f, 1.0f);
        break;
    case SCREEN_CAUGHT:
        draw_world(1.0f, 1.0f);
        DrawRectangle(FRAME_X, FRAME_Y, FRAME_W, FRAME_H,
                      Fade((Color){ 220, 0, 20, 255 }, 0.35f * (1.0f - timer / CAUGHT_TIME)));
        break;
    case SCREEN_ZOOM_OUT:
        t = 1.0f - timer / ZOOM_TIME;
        draw_world(t, t > 0 ? t * 0.99f : 0.0f);
        break;
    case SCREEN_WIN:
        draw_world(0.0f, 0.0f);
        ui_draw_win(&game, selected);
        break;
    case SCREEN_LOSE:
        ui_draw_lose(&game, selected);
        break;
    }

    if (overlay == OVERLAY_PAUSE)
        ui_draw_pause(overlay_selected);
    else if (overlay == OVERLAY_PROMPT)
        ui_draw_prompt(overlay_selected);
    else if (overlay == OVERLAY_SLOTS) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 0, 0, 0, 235 });
        ui_draw_saves(&saves, overlay_selected, "SAVE TO WHICH SLOT?");
    }

    if (menu_toast_time > 0 && menu_toast != NULL)
        ui_draw_toast(menu_toast);
    else if (overlay == OVERLAY_NONE && screen == SCREEN_PLAY &&
             game.toast_time > 0 && game.toast != NULL)
        ui_draw_toast(game.toast);
}
