#ifndef RAMIFY_AUDIO_H
#define RAMIFY_AUDIO_H

#include "common.h"

void audio_initialize(void);
void audio_shutdown(void);
void audio_set_title_music(void);
void audio_set_gameplay_music(void);
void audio_update(float delta_time, bool player_is_moving);
void audio_play_key_pickup(void);
void audio_play_chest_open(void);
void audio_play_door_open(void);
void audio_play_player_hit(void);
void audio_play_enemy_chase(void);
void audio_play_level_complete(void);
void audio_play_game_over(void);
void audio_play_ui_confirm(void);
void audio_play_ui_back(void);

#endif /* RAMIFY_AUDIO_H */
