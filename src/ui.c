// Jhylle
#include "ui.h"

#include "audio.h"
#include "rendering.h"
#include "save_system.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static const Color UI_CYAN = { 65, 232, 239, 255 };
static const Color UI_GREEN = { 91, 151, 65, 255 };
static const Color UI_GREEN_LIGHT = { 148, 207, 105, 255 };
static const Color UI_GOLD = { 255, 196, 55, 255 };
static const Color UI_ORANGE = { 255, 130, 57, 255 };
static const Color UI_PURPLE = { 178, 85, 215, 255 };
static const Color UI_PINK = { 232, 103, 180, 255 };

static void draw_centered(const char *text, float y, int font_size, Color color) {
    int width = MeasureText(text, font_size);
    DrawText(text, (SCREEN_WIDTH - width) / 2, (int)y, font_size, color);
}

static void draw_panel(Rectangle rect, Color border_color) {
    DrawRectangle((int)rect.x, (int)rect.y, (int)rect.width,
                  (int)rect.height, (Color){ 4, 4, 7, 245 });
    DrawRectangleLinesEx(rect, 7.0f, border_color);
}

static void draw_pixel_button(Rectangle rect, const char *label, bool selected,
                              Color normal_color) {
    Color fill = selected ? UI_GREEN_LIGHT : normal_color;
    DrawRectangle((int)rect.x, (int)rect.y, (int)rect.width,
                  (int)rect.height, (Color){ 13, 18, 13, 255 });
    DrawRectangleLinesEx(rect, selected ? 5.0f : 3.0f, fill);
    DrawRectangle((int)(rect.x + 7), (int)(rect.y + 7),
                  (int)(rect.width - 14), (int)(rect.height - 14),
                  (Color){ 35, 66, 36, 255 });
    int size = 30;
    int text_width = MeasureText(label, size);
    DrawText(label, (int)(rect.x + (rect.width - text_width) * 0.5f),
             (int)(rect.y + (rect.height - size) * 0.5f), size, WHITE);
    if (selected) {
        DrawRectangleLinesEx((Rectangle){ rect.x - 8, rect.y - 8,
                                           rect.width + 16, rect.height + 16 },
                             2.0f, (Color){ 173, 229, 130, 180 });
    }
}

static void draw_gradient_logo(float y, int size) {
    const char *logo = "RAMIFY";
    const Color colors[6] = {
        { 166, 73, 217, 255 }, { 196, 93, 206, 255 },
        { 222, 109, 177, 255 }, { 245, 132, 127, 255 },
        { 255, 145, 91, 255 }, { 255, 165, 81, 255 }
    };
    int total_width = MeasureText(logo, size);
    float x = ((float)SCREEN_WIDTH - (float)total_width) * 0.5f;
    for (int i = 0; logo[i] != '\0'; ++i) {
        char one[2] = { logo[i], '\0' };
        DrawText(one, (int)x, (int)y, size, colors[i]);
        x += (float)MeasureText(one, size);
    }
}

static void draw_heart(float x, float y, float size, Color color) {
    DrawCircle((int)(x + size * 0.30f), (int)(y + size * 0.30f), size * 0.30f, color);
    DrawCircle((int)(x + size * 0.70f), (int)(y + size * 0.30f), size * 0.30f, color);
    DrawTriangle((Vector2){ x, y + size * 0.34f },
                 (Vector2){ x + size, y + size * 0.34f },
                 (Vector2){ x + size * 0.50f, y + size }, color);
}

static void draw_star(float cx, float cy, float radius) {
    Vector2 top = { cx, cy - radius };
    Vector2 right = { cx + radius, cy };
    Vector2 bottom = { cx, cy + radius };
    Vector2 left = { cx - radius, cy };
    Vector2 center = { cx, cy };
    DrawTriangle(top, (Vector2){ cx - radius * 0.25f, cy - radius * 0.12f },
                 (Vector2){ cx + radius * 0.25f, cy - radius * 0.12f }, UI_GOLD);
    DrawTriangle(right, (Vector2){ cx + radius * 0.12f, cy - radius * 0.25f },
                 (Vector2){ cx + radius * 0.12f, cy + radius * 0.25f }, UI_GOLD);
    DrawTriangle(bottom, (Vector2){ cx - radius * 0.25f, cy + radius * 0.12f },
                 (Vector2){ cx + radius * 0.25f, cy + radius * 0.12f }, UI_GOLD);
    DrawTriangle(left, (Vector2){ cx - radius * 0.12f, cy - radius * 0.25f },
                 (Vector2){ cx - radius * 0.12f, cy + radius * 0.25f }, UI_GOLD);
    DrawPoly(center, 4, radius * 0.42f, 45.0f, (Color){ 255, 230, 128, 255 });
}

static void draw_title_background(float time_seconds) {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, BLACK);
    /* Center-out fragments are a decorative, separate layer behind the title. */
    Vector2 center = { SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f };
    for (int i = 0; i < 26; ++i) {
        float angle = (float)i * 0.24166097f;
        float distance = 90.0f + fmodf(time_seconds * 115.0f + (float)(i * 67), 850.0f);
        float x = center.x + cosf(angle) * distance;
        float y = center.y + sinf(angle) * distance * 0.62f;
        float length = 25.0f + (float)(i % 5) * 13.0f;
        Color fragment = (i % 3 == 0) ? UI_CYAN :
                         (i % 3 == 1) ? UI_ORANGE : (Color){ 126, 114, 81, 255 };
        fragment.a = 128; /* 50% opacity as requested. */
        DrawLineEx((Vector2){ x, y },
                  (Vector2){ x + cosf(angle + 0.45f) * length,
                             y + sinf(angle + 0.45f) * length },
                  7.0f, fragment);
        if ((i % 2) == 0) {
            DrawRectangle((int)x, (int)y, 16 + (i % 4) * 4,
                          10 + (i % 3) * 5, fragment);
        }
    }
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 16; ++col) {
            float wave = sinf(time_seconds * 1.7f + (float)(row * 3 + col) * 0.35f);
            if (wave > 0.48f) {
                Color tile = (Color){ 119, 110, 78, 128 };
                DrawRectangle(210 + col * 96, 170 + row * 92, 48, 34, tile);
            }
        }
    }
}

static void draw_close_button(float center_x, float center_y, bool selected) {
    /* The red circular X sits below and between START and MENU, like the board. */
    float radius = selected ? 39.0f : 33.0f;
    DrawCircle((int)center_x, (int)center_y, radius + 5.0f,
               (Color){ 70, 18, 23, 255 });
    DrawCircle((int)center_x, (int)center_y, radius,
               (Color){ 222, 36, 49, 255 });
    DrawCircleLines((int)center_x, (int)center_y, radius,
                    selected ? (Color){ 255, 195, 138, 255 } : WHITE);
    DrawLineEx((Vector2){ center_x - 12.0f, center_y - 12.0f },
               (Vector2){ center_x + 12.0f, center_y + 12.0f },
               8.0f, WHITE);
    DrawLineEx((Vector2){ center_x + 12.0f, center_y - 12.0f },
               (Vector2){ center_x - 12.0f, center_y + 12.0f },
               8.0f, WHITE);
    DrawText("EXIT", (int)center_x - 20, (int)center_y + 47, 16,
             (Color){ 175, 175, 175, 255 });
}

static void draw_menu_selection_hint(const char *text) {
    int width = MeasureText(text, 19);
    DrawText(text, (SCREEN_WIDTH - width) / 2, 925, 19,
             (Color){ 145, 145, 145, 255 });
}

UIAction ui_handle_input(Game *game) {
    if (game == NULL) return UI_ACTION_NONE;

    switch (game->screen) {
        case SCREEN_TITLE:
            if (IsKeyPressed(KEY_UP) && game->ui_selection > 0) game->ui_selection--;
            if (IsKeyPressed(KEY_DOWN) && game->ui_selection < 2) game->ui_selection++;
            if (IsKeyPressed(KEY_ENTER)) {
                audio_play_ui_confirm();
                if (game->ui_selection == 0) return UI_ACTION_START;
                if (game->ui_selection == 1) return UI_ACTION_OPEN_SAVES;
                return UI_ACTION_EXIT;
            }
            break;

        case SCREEN_CHARACTER_SELECT:
            if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
                game->selected_character = CHARACTER_LANCELOT;
                audio_play_ui_confirm();
            }
            if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
                game->selected_character = CHARACTER_ARCHIVIST;
                audio_play_ui_confirm();
            }
            if (IsKeyPressed(KEY_ENTER)) return UI_ACTION_CONFIRM_CHARACTER;
            if (IsKeyPressed(KEY_ESCAPE)) {
                audio_play_ui_back();
                return UI_ACTION_PROMPT_CANCEL;
            }
            break;

        case SCREEN_SAVE_SLOTS:
            if (IsKeyPressed(KEY_UP) && game->ui_selection > 0) game->ui_selection--;
            if (IsKeyPressed(KEY_DOWN) && game->ui_selection < SAVE_SLOT_COUNT - 1) {
                game->ui_selection++;
            }
            if (IsKeyPressed(KEY_ENTER)) {
                audio_play_ui_confirm();
                game->selected_save_slot = game->ui_selection;
                return UI_ACTION_SLOT_CHOSEN;
            }
            if (IsKeyPressed(KEY_ESCAPE)) {
                audio_play_ui_back();
                return UI_ACTION_PROMPT_CANCEL;
            }
            break;

        case SCREEN_PAUSED:
            if (IsKeyPressed(KEY_UP) && game->ui_selection > 0) game->ui_selection--;
            if (IsKeyPressed(KEY_DOWN) && game->ui_selection < 3) game->ui_selection++;
            if (IsKeyPressed(KEY_ESCAPE)) return UI_ACTION_RESUME;
            if (IsKeyPressed(KEY_ENTER)) {
                audio_play_ui_confirm();
                if (game->ui_selection == 0) return UI_ACTION_RESUME;
                if (game->ui_selection == 1) return UI_ACTION_SAVE;
                if (game->ui_selection == 2) return UI_ACTION_RESTART;
                return UI_ACTION_RETURN_TO_TITLE;
            }
            break;

        case SCREEN_RETURN_PROMPT:
            if (IsKeyPressed(KEY_UP) && game->ui_selection > 0) game->ui_selection--;
            if (IsKeyPressed(KEY_DOWN) && game->ui_selection < 2) game->ui_selection++;
            if (IsKeyPressed(KEY_ESCAPE)) return UI_ACTION_PROMPT_CANCEL;
            if (IsKeyPressed(KEY_ENTER)) {
                audio_play_ui_confirm();
                if (game->ui_selection == 0) return UI_ACTION_PROMPT_YES;
                if (game->ui_selection == 1) return UI_ACTION_PROMPT_NO;
                return UI_ACTION_PROMPT_CANCEL;
            }
            break;

        case SCREEN_WIN:
            if (IsKeyPressed(KEY_ENTER)) return UI_ACTION_NEXT_LEVEL;
            break;

        case SCREEN_LOSE:
            if (IsKeyPressed(KEY_UP) && game->ui_selection > 0) game->ui_selection--;
            if (IsKeyPressed(KEY_DOWN) && game->ui_selection < 1) game->ui_selection++;
            if (IsKeyPressed(KEY_ENTER)) {
                if (game->ui_selection == 0) return UI_ACTION_LOSE_RESTART;
                return UI_ACTION_LOSE_TITLE;
            }
            break;

        default:
            break;
    }
    return UI_ACTION_NONE;
}

void ui_draw_hud(const Game *game) {
    if (game == NULL) return;

    /* Dashed cyan border mirrors the original in-game concept-board panel. */
    const float left = 150.0f, top = 110.0f, right = 1770.0f, bottom = 970.0f;
    for (float x = left; x < right; x += 34.0f) {
        DrawLineEx((Vector2){ x, top }, (Vector2){ fminf(x + 19.0f, right), top },
                   3.0f, UI_CYAN);
        DrawLineEx((Vector2){ x, bottom }, (Vector2){ fminf(x + 19.0f, right), bottom },
                   3.0f, UI_CYAN);
    }
    for (float y = top; y < bottom; y += 34.0f) {
        DrawLineEx((Vector2){ left, y }, (Vector2){ left, fminf(y + 19.0f, bottom) },
                   3.0f, UI_CYAN);
        DrawLineEx((Vector2){ right, y }, (Vector2){ right, fminf(y + 19.0f, bottom) },
                   3.0f, UI_CYAN);
    }

    draw_star(78.0f, 73.0f, 27.0f);
    DrawText("ESC", 52, 105, 17, (Color){ 170, 170, 170, 255 });

    DrawText("LEVEL", 1745, 44, 22, (Color){ 249, 226, 142, 255 });
    char level_text[24];
    snprintf(level_text, sizeof(level_text), "%02d", game->current_level);
    DrawText(level_text, 1760, 70, 42, WHITE);

    /* The RAMIFY wordmark stays at the lower-left margin. */
    DrawText("RAMIFY", 50, 1015, 27, UI_PURPLE);

    /* A dim key means locked; a bright key means the chest key was collected. */
    Color key_color = game->player.has_key ? UI_GOLD : (Color){ 85, 85, 85, 255 };
    DrawCircle(1725, 1000, 9, key_color);
    DrawRectangle(1722, 1007, 6, 22, key_color);
    DrawRectangle(1727, 1021, 8, 5, key_color);
    DrawText("KEY", 1710, 1035, 15, key_color);

    for (int i = 0; i < STARTING_HEARTS; ++i) {
        Color heart_color = (i < game->hearts) ? RED : (Color){ 65, 35, 39, 255 };
        draw_heart(1782.0f + (float)i * 38.0f, 1001.0f, 29.0f, heart_color);
    }
}

void ui_draw_generation_status(const Game *game) {
    if (game == NULL) return;
    const char *title = game->slow_carve_replay ?
        "BINARY TREE - DEFENSE REPLAY" : "BINARY TREE MAZE GENERATION";
    draw_centered(title, 32.0f, 28, UI_CYAN);

    char progress[100];
    snprintf(progress, sizeof(progress), "VISITED CELLS / CONNECTIONS: %d / %d",
             game->visible_carve_events, game->maze.event_count);
    draw_centered(progress, 1005.0f, 20, (Color){ 205, 205, 205, 255 });
    DrawText("NORTH / EAST CHOICE  |  CYAN = EXTRA TREE CONNECTION", 55, 1037,
             17, (Color){ 185, 185, 185, 255 });
    DrawText("SPACE: SKIP     R: REPLAY SLOWLY", 1470, 1037,
             17, (Color){ 185, 185, 185, 255 });
}

void ui_draw_screen(const Game *game) {
    if (game == NULL) return;

    switch (game->screen) {
        case SCREEN_TITLE: {
            draw_title_background(game->game_time);
            draw_star(76.0f, 72.0f, 22.0f);
            draw_gradient_logo(250.0f, 106);
            draw_centered("MAZE ADVENTURE", 360.0f, 25, UI_CYAN);
            /* START and MENU are side-by-side; the red X is centred below. */
            draw_pixel_button((Rectangle){ 585.0f, 500.0f, 320.0f, 88.0f },
                              "START", game->ui_selection == 0, UI_GREEN);
            draw_pixel_button((Rectangle){ 1015.0f, 500.0f, 320.0f, 88.0f },
                              "MENU", game->ui_selection == 1, UI_GREEN);
            draw_close_button(960.0f, 690.0f, game->ui_selection == 2);
            draw_menu_selection_hint("UP / DOWN: SELECT     ENTER: CONFIRM");
            break;
        }

        case SCREEN_CHARACTER_SELECT: {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, BLACK);
            draw_gradient_logo(70.0f, 62);
            draw_centered("CHOOSE YOUR CHARACTER", 190.0f, 42, WHITE);
            DrawRectangle(330, 285, 500, 470, (Color){ 12, 13, 15, 255 });
            DrawRectangle(1090, 285, 500, 470, (Color){ 12, 13, 15, 255 });
            DrawRectangleRoundedLinesEx((Rectangle){ 330, 285, 500, 470 }, 0.02f, 4,
                game->selected_character == CHARACTER_LANCELOT ? 7.0f : 2.0f,
                game->selected_character == CHARACTER_LANCELOT ? UI_CYAN : DARKGRAY);
            DrawRectangleRoundedLinesEx((Rectangle){ 1090, 285, 500, 470 }, 0.02f, 4,
                game->selected_character == CHARACTER_ARCHIVIST ? 7.0f : 2.0f,
                game->selected_character == CHARACTER_ARCHIVIST ? UI_CYAN : DARKGRAY);
            rendering_draw_character_preview(CHARACTER_LANCELOT,
                (Vector2){ 580, 500 }, 8.0f, game->game_time,
                game->selected_character == CHARACTER_LANCELOT);
            rendering_draw_character_preview(CHARACTER_ARCHIVIST,
                (Vector2){ 1340, 500 }, 8.0f, game->game_time,
                game->selected_character == CHARACTER_ARCHIVIST);
            draw_centered(game->selected_character == CHARACTER_LANCELOT ?
                          "SIRE LANCELOT" : "THE ARCHIVIST", 800.0f, 30, WHITE);
            draw_centered("LEFT / RIGHT OR A / D: SELECT     ENTER: CONFIRM",
                          910.0f, 20, (Color){ 160, 160, 160, 255 });
            draw_centered("ESC: BACK", 955.0f, 18, (Color){ 120, 120, 120, 255 });
            break;
        }

        case SCREEN_SAVE_SLOTS: {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, BLACK);
            draw_gradient_logo(115.0f, 70);
            draw_centered(game->save_menu_mode ? "CHOOSE A SLOT TO SAVE" :
                          "SAVED GAMES", 240.0f, 38, WHITE);
            for (int i = 0; i < SAVE_SLOT_COUNT; ++i) {
                Rectangle slot = { 440.0f, 340.0f + (float)i * 175.0f, 1040.0f, 130.0f };
                DrawRectangle((int)slot.x, (int)slot.y, (int)slot.width,
                              (int)slot.height, (Color){ 12, 13, 16, 255 });
                DrawRectangleLinesEx(slot, game->ui_selection == i ? 5.0f : 2.0f,
                                     game->ui_selection == i ? UI_GOLD : DARKGRAY);
                char slot_label[40];
                snprintf(slot_label, sizeof(slot_label), "SAVE SLOT %d", i + 1);
                DrawText(slot_label, (int)slot.x + 35, (int)slot.y + 18, 28, WHITE);

                SaveData data = { 0 };
                bool occupied = save_system_load_slot(i, &data);
                if (occupied) {
                    char detail[100];
                    snprintf(detail, sizeof(detail), "HIGHEST CLEARED: LEVEL %d   |   %s",
                             data.highest_cleared_level,
                             data.character == CHARACTER_ARCHIVIST ?
                             "THE ARCHIVIST" : "SIRE LANCELOT");
                    DrawText(detail, (int)slot.x + 35, (int)slot.y + 69, 22,
                             (Color){ 183, 211, 167, 255 });
                } else {
                    DrawText(game->save_menu_mode ? "EMPTY / CAN BE USED" : "EMPTY SLOT",
                             (int)slot.x + 35, (int)slot.y + 69, 22, GRAY);
                }
            }
            draw_centered("UP / DOWN: SELECT     ENTER: CONFIRM     ESC: BACK",
                          930.0f, 19, (Color){ 150, 150, 150, 255 });
            break;
        }

        case SCREEN_PAUSED: {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 190 });
            Rectangle panel = { 610, 215, 700, 650 };
            draw_panel(panel, UI_GOLD);
            draw_centered("PAUSED", 265.0f, 55, WHITE);
            const char *labels[4] = { "RESUME", "SAVE", "RESTART", "RETURN TO TITLE" };
            for (int i = 0; i < 4; ++i) {
                draw_pixel_button((Rectangle){ 760, 370 + i * 108, 400, 76 },
                                  labels[i], game->ui_selection == i, UI_GREEN);
            }
            draw_centered("UP / DOWN: SELECT     ENTER: CONFIRM     ESC: RESUME",
                          905.0f, 17, (Color){ 165, 165, 165, 255 });
            break;
        }

        case SCREEN_RETURN_PROMPT: {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 190 });
            Rectangle panel = { 610, 300, 700, 480 };
            draw_panel(panel, UI_GOLD);
            draw_centered("SAVE PROGRESS?", 360.0f, 42, WHITE);
            const char *labels[3] = { "YES", "NO", "CANCEL" };
            for (int i = 0; i < 3; ++i) {
                draw_pixel_button((Rectangle){ 760, 470 + i * 88, 400, 62 },
                                  labels[i], game->ui_selection == i,
                                  i == 0 ? UI_GREEN : (Color){ 68, 75, 67, 255 });
            }
            draw_centered("YES WILL ASK WHICH SAVE SLOT TO USE", 835.0f, 17,
                          (Color){ 155, 155, 155, 255 });
            break;
        }

        case SCREEN_WIN: {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 210 });
            draw_gradient_logo(280.0f, 62);
            draw_centered("YOU WON!", 420.0f, 84, UI_GOLD);
            draw_centered("THE MAZE HAS BEEN COMPLETED", 540.0f, 27, WHITE);
            draw_pixel_button((Rectangle){ 680, 660, 560, 100 },
                              "NEXT LEVEL", true, UI_GREEN);
            draw_centered("PRESS ENTER TO CONTINUE", 820.0f, 20,
                          (Color){ 160, 160, 160, 255 });
            break;
        }

        case SCREEN_LOSE: {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 220 });
            draw_centered("YOU LOST", 330.0f, 88, (Color){ 240, 74, 77, 255 });
            draw_centered("ALL THREE HEARTS HAVE BEEN USED", 450.0f, 27, WHITE);
            draw_pixel_button((Rectangle){ 700, 570, 520, 82 }, "RESTART",
                              game->ui_selection == 0, UI_GREEN);
            draw_pixel_button((Rectangle){ 700, 690, 520, 82 }, "RETURN TO TITLE",
                              game->ui_selection == 1, UI_GREEN);
            draw_centered("UP / DOWN: SELECT     ENTER: CONFIRM", 850.0f, 19,
                          (Color){ 155, 155, 155, 255 });
            break;
        }

        default:
            break;
    }

    if (game->notice_timer > 0.0f && game->notice_text[0] != '\0') {
        int width = MeasureText(game->notice_text, 22);
        DrawText(game->notice_text, (SCREEN_WIDTH - width) / 2, 1000, 22,
                 (Color){ 255, 224, 130, 255 });
    }
}
