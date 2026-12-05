#include "game.h"

#include "audio.h"
#include "enemy_ai.h"
#include "fog_of_war.h"
#include "level.h"
#include "player_movement.h"
#include "rendering.h"
#include "save_system.h"
#include "spawn_point.h"
#include "ui.h"

#include <stdio.h>
#include <string.h>

static bool screen_has_world(GameScreen screen) {
    return screen == SCREEN_GENERATING || screen == SCREEN_CAMERA_IN ||
           screen == SCREEN_PLAYING || screen == SCREEN_PAUSED ||
           screen == SCREEN_RETURN_PROMPT || screen == SCREEN_CAMERA_OUT ||
           screen == SCREEN_WIN || screen == SCREEN_LOSE;
}

static void game_notice(Game *game, const char *message) {
    if (game == NULL || message == NULL) return;
    snprintf(game->notice_text, sizeof(game->notice_text), "%s", message);
    game->notice_timer = 2.5f;
}

static void game_open_save_slots(Game *game, bool save_mode,
                                 bool return_to_title_after_save) {
    game->screen_before_save_slots = game->screen;
    game->save_menu_mode = save_mode;
    game->return_to_title_after_save = return_to_title_after_save;
    game->ui_selection = 0;
    game->screen = SCREEN_SAVE_SLOTS;
}

static bool game_load_selected_slot(Game *game, int slot) {
    SaveData data = { 0 };
    if (!save_system_load_slot(slot, &data)) return false;

    game->selected_character = data.character;
    game->highest_cleared_level = data.highest_cleared_level;
    int next_level = data.highest_cleared_level + 1;
    if (next_level < 1) next_level = 1;
    if (!level_start(game, next_level)) return false;
    audio_set_gameplay_music();
    return true;
}

static void game_process_ui_action(Game *game, UIAction action) {
    if (game == NULL || action == UI_ACTION_NONE) return;

    switch (game->screen) {
        case SCREEN_TITLE:
            if (action == UI_ACTION_START) {
                game->selected_character = CHARACTER_LANCELOT;
                game->screen = SCREEN_CHARACTER_SELECT;
            } else if (action == UI_ACTION_OPEN_SAVES) {
                game_open_save_slots(game, false, false);
            } else if (action == UI_ACTION_EXIT) {
                game->should_close = true;
            }
            break;

        case SCREEN_CHARACTER_SELECT:
            if (action == UI_ACTION_CONFIRM_CHARACTER) {
                game->highest_cleared_level = 0;
                if (!level_start(game, 1)) {
                    game_notice(game, "Could not generate a valid level. Please try again.");
                    game->screen = SCREEN_CHARACTER_SELECT;
                } else {
                    audio_set_gameplay_music();
                }
            } else if (action == UI_ACTION_PROMPT_CANCEL) {
                game->screen = SCREEN_TITLE;
                audio_set_title_music();
            }
            break;

        case SCREEN_SAVE_SLOTS:
            if (action == UI_ACTION_PROMPT_CANCEL) {
                game->screen = game->screen_before_save_slots;
            } else if (action == UI_ACTION_SLOT_CHOSEN) {
                if (game->save_menu_mode) {
                    if (save_system_save_slot(game->selected_save_slot,
                                              game->highest_cleared_level,
                                              game->selected_character)) {
                        game_notice(game, "PROGRESS SAVED.");
                        if (game->return_to_title_after_save) {
                            game->screen = SCREEN_TITLE;
                            audio_set_title_music();
                        } else {
                            game->screen = SCREEN_PAUSED;
                        }
                    } else {
                        game_notice(game, "SAVE FAILED. CHECK THE SAVES FOLDER.");
                    }
                } else if (!game_load_selected_slot(game, game->selected_save_slot)) {
                    game_notice(game, "THIS SAVE SLOT IS EMPTY OR INVALID.");
                }
            }
            break;

        case SCREEN_PAUSED:
            if (action == UI_ACTION_RESUME) {
                game->screen = SCREEN_PLAYING;
            } else if (action == UI_ACTION_SAVE) {
                game_open_save_slots(game, true, false);
            } else if (action == UI_ACTION_RESTART) {
                if (!level_restart(game)) game_notice(game, "LEVEL RESTART FAILED.");
            } else if (action == UI_ACTION_RETURN_TO_TITLE) {
                game->screen_before_prompt = SCREEN_PAUSED;
                game->ui_selection = 0;
                game->screen = SCREEN_RETURN_PROMPT;
            }
            break;

        case SCREEN_RETURN_PROMPT:
            if (action == UI_ACTION_PROMPT_YES) {
                game_open_save_slots(game, true, true);
            } else if (action == UI_ACTION_PROMPT_NO) {
                game->screen = SCREEN_TITLE;
                audio_set_title_music();
            } else if (action == UI_ACTION_PROMPT_CANCEL) {
                game->screen = game->screen_before_prompt;
            }
            break;

        case SCREEN_WIN:
            if (action == UI_ACTION_NEXT_LEVEL) {
                if (!level_advance(game)) {
                    game_notice(game, "NEXT LEVEL GENERATION FAILED.");
                } else {
                    audio_set_gameplay_music();
                }
            }
            break;

        case SCREEN_LOSE:
            if (action == UI_ACTION_LOSE_RESTART) {
                if (!level_restart(game)) game_notice(game, "LEVEL RESTART FAILED.");
            } else if (action == UI_ACTION_LOSE_TITLE) {
                game->screen_before_prompt = SCREEN_LOSE;
                game->ui_selection = 0;
                game->screen = SCREEN_RETURN_PROMPT;
            }
            break;

        default:
            break;
    }
}

static void game_start_camera_in(Game *game) {
    game->screen = SCREEN_CAMERA_IN;
    game->camera_transition_elapsed = 0.0f;
}

static void game_start_camera_out(Game *game) {
    game->screen = SCREEN_CAMERA_OUT;
    game->camera_transition_elapsed = 0.0f;
    game->ui_selection = 0;
}

static void game_start_slow_replay(Game *game) {
    Vector2 center = {
        game->maze_origin_x + (float)game->maze.cols * game->cell_size * 0.5f,
        game->maze_origin_y + (float)game->maze.rows * game->cell_size * 0.5f
    };
    game->camera.target = center;
    game->camera.zoom = 1.0f;
    game->camera_target_position = center;
    game->camera_target_zoom = 1.0f;
    level_begin_carving(game, true, true);
}

static void game_handle_player_entered_cell(Game *game, int row, int col) {
    if (row == game->placement.chest_row && col == game->placement.chest_col &&
        !game->chest_open) {
        game->chest_open = true;
        game->player.has_key = true;
        game->exit_unlocked = true;
        audio_play_chest_open();
        audio_play_key_pickup();
        game_notice(game, "KEY FOUND! THE EXIT IS NOW UNLOCKED.");
    }
}

static void game_respawn_after_hit(Game *game) {
    game->hearts--;
    audio_play_player_hit();
    if (game->hearts <= 0) {
        game->hearts = 0;
        game->screen = SCREEN_LOSE;
        game->ui_selection = 0;
        audio_play_game_over();
        return;
    }

    /* Keep the key and explored cells, but reset the player and enemies. */
    player_respawn(&game->player);
    enemy_reset_to_spawn(game->enemies);
    fog_update(&game->fog, &game->maze, game->player.row, game->player.col,
               fog_radius_for_character(game->selected_character));
    game_notice(game, "CAUGHT! YOU LOST A HEART.");
}

static bool game_check_enemy_collision(const Game *game,
                                       int old_player_row, int old_player_col,
                                       const int old_enemy_rows[ENEMY_COUNT],
                                       const int old_enemy_cols[ENEMY_COUNT]) {
    if (game->player.invulnerability_timer > 0.0f) return false;

    for (int i = 0; i < ENEMY_COUNT; ++i) {
        const Enemy *enemy = &game->enemies[i];
        bool same_cell = game->player.row == enemy->row &&
                         game->player.col == enemy->col;
        bool crossed_cells = old_player_row == enemy->row &&
                             old_player_col == enemy->col &&
                             game->player.row == old_enemy_rows[i] &&
                             game->player.col == old_enemy_cols[i];
        if (same_cell || crossed_cells) return true;
    }
    return false;
}

static void game_update_playing(Game *game, float delta_time) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        game->screen = SCREEN_PAUSED;
        game->ui_selection = 0;
        return;
    }
    if (IsKeyPressed(KEY_M)) fog_toggle(&game->fog);
    if (IsKeyPressed(KEY_R)) {
        game_start_slow_replay(game);
        return;
    }

    int old_player_row = game->player.row;
    int old_player_col = game->player.col;
    int old_enemy_rows[ENEMY_COUNT];
    int old_enemy_cols[ENEMY_COUNT];
    for (int i = 0; i < ENEMY_COUNT; ++i) {
        old_enemy_rows[i] = game->enemies[i].row;
        old_enemy_cols[i] = game->enemies[i].col;
    }

    float speed = PLAYER_BASE_SPEED;
    if (game->selected_character == CHARACTER_ARCHIVIST) {
        speed *= ARCHIVIST_SPEED_MULT;
    }

    int entered_row = game->player.row;
    int entered_col = game->player.col;
    bool entered_cell = player_update_movement(&game->player, &game->maze,
                                               delta_time, speed,
                                               &entered_row, &entered_col);
    if (entered_cell) {
        game_handle_player_entered_cell(game, entered_row, entered_col);
        fog_update(&game->fog, &game->maze, game->player.row, game->player.col,
                   fog_radius_for_character(game->selected_character));
    }

    EnemyState enemy_states_before[ENEMY_COUNT];
    for (int i = 0; i < ENEMY_COUNT; ++i) {
        enemy_states_before[i] = game->enemies[i].state;
    }
    enemy_update_all(game->enemies, &game->maze,
                     game->player.row, game->player.col, delta_time);
    for (int i = 0; i < ENEMY_COUNT; ++i) {
        if (enemy_states_before[i] != ENEMY_CHASING &&
            game->enemies[i].state == ENEMY_CHASING) {
            audio_play_enemy_chase();
        }
    }

    if (game_check_enemy_collision(game, old_player_row, old_player_col,
                                   old_enemy_rows, old_enemy_cols)) {
        game_respawn_after_hit(game);
        if (game->screen != SCREEN_PLAYING) return;
    }

    /* The exit is only a win target after the chest key has been collected. */
    if (game->player.has_key &&
        game->player.row == game->placement.exit_row &&
        game->player.col == game->placement.exit_col) {
        if (game->current_level > game->highest_cleared_level) {
            game->highest_cleared_level = game->current_level;
        }
        audio_play_door_open();
        audio_play_level_complete();
        game_start_camera_out(game);
    }
}

bool game_initialize(Game *game) {
    if (game == NULL) return false;
    memset(game, 0, sizeof(*game));
    game->screen = SCREEN_TITLE;
    game->selected_character = CHARACTER_LANCELOT;
    game->current_level = 1;
    game->hearts = STARTING_HEARTS;
    game->fog.enabled = true;
    game->ui_selection = 0;
    game->selected_save_slot = 0;
    save_system_initialize();
    audio_initialize();
    audio_set_title_music();
    return true;
}

void game_update(Game *game, float delta_time) {
    if (game == NULL) return;
    if (delta_time < 0.0f) delta_time = 0.0f;
    if (delta_time > 0.10f) delta_time = 0.10f; /* Avoid giant steps after a stall. */

    /* Pause overlays freeze world idle/run animation timing as well as AI. */
    if (game->screen != SCREEN_PAUSED && game->screen != SCREEN_RETURN_PROMPT) {
        game->game_time += delta_time;
    }
    if (game->notice_timer > 0.0f) game->notice_timer -= delta_time;

    if (game->screen == SCREEN_GENERATING) {
        if (IsKeyPressed(KEY_SPACE)) {
            game->visible_carve_events = game->maze.event_count;
            game->carve_elapsed = game->carve_duration;
        }
        if (level_update_carving(game, delta_time)) {
            game->visible_carve_events = game->maze.event_count;
            game_start_camera_in(game);
        }
    } else if (game->screen == SCREEN_CAMERA_IN) {
        if (level_update_camera(game, delta_time, true)) {
            game->screen = SCREEN_PLAYING;
            fog_update(&game->fog, &game->maze, game->player.row, game->player.col,
                       fog_radius_for_character(game->selected_character));
            game->resume_after_carving = false;
        }
    } else if (game->screen == SCREEN_CAMERA_OUT) {
        if (level_update_camera(game, delta_time, false)) {
            game->screen = SCREEN_WIN;
            game->ui_selection = 0;
        }
    } else if (game->screen == SCREEN_PLAYING) {
        game_update_playing(game, delta_time);
    } else {
        UIAction action = ui_handle_input(game);
        game_process_ui_action(game, action);
    }

    bool moving = (game->screen == SCREEN_PLAYING && game->player.moving);
    audio_update(delta_time, moving);
}

void game_draw(const Game *game) {
    if (game == NULL) return;
    BeginDrawing();
    ClearBackground(BLACK);

    if (screen_has_world(game->screen)) {
        bool generation = game->screen == SCREEN_GENERATING;
        rendering_draw_world(game, !generation, !generation,
                             generation ? game->visible_carve_events : game->maze.event_count);

        if (!generation) ui_draw_hud(game);
        if (generation) ui_draw_generation_status(game);
        ui_draw_screen(game);
    } else {
        ui_draw_screen(game);
    }

    EndDrawing();
}

void game_shutdown(Game *game) {
    (void)game;
    audio_shutdown();
}
