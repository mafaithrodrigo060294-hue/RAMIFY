#include "audio.h"
#include "audio_config.h"

#include <stdio.h>
#include <string.h>

typedef struct AudioBank {
    bool initialized;
    bool title_loaded;
    bool gameplay_loaded;
    bool sound_loaded[10];
    bool title_active;
    float running_timer;
    Music title_music;
    Music gameplay_music;
    Sound sounds[10];
} AudioBank;

static AudioBank audio_bank;

static const char *const sound_paths[10] = {
    RAMIFY_SFX_RUNNING,
    RAMIFY_SFX_KEY_PICKUP,
    RAMIFY_SFX_CHEST_OPEN,
    RAMIFY_SFX_ENEMY_CHASE,
    RAMIFY_SFX_PLAYER_HIT,
    RAMIFY_SFX_DOOR_OPEN,
    RAMIFY_SFX_LEVEL_COMPLETE,
    RAMIFY_SFX_GAME_OVER,
    RAMIFY_SFX_UI_CONFIRM,
    RAMIFY_SFX_UI_BACK
};

enum {
    SOUND_RUNNING = 0,
    SOUND_KEY_PICKUP,
    SOUND_CHEST_OPEN,
    SOUND_ENEMY_CHASE,
    SOUND_PLAYER_HIT,
    SOUND_DOOR_OPEN,
    SOUND_LEVEL_COMPLETE,
    SOUND_GAME_OVER,
    SOUND_UI_CONFIRM,
    SOUND_UI_BACK
};

static bool audio_path_is_set(const char *path) {
    return path != NULL && path[0] != '\0';
}

static bool file_is_available(const char *path) {
    if (!audio_path_is_set(path)) return false;
    FILE *file = fopen(path, "rb");
    if (file == NULL) return false;
    fclose(file);
    return true;
}

static void play_sound_index(int index) {
    if (audio_bank.initialized && index >= 0 && index < 10 &&
        audio_bank.sound_loaded[index]) {
        PlaySound(audio_bank.sounds[index]);
    }
}

void audio_initialize(void) {
    memset(&audio_bank, 0, sizeof(audio_bank));
    if (!IsAudioDeviceReady()) InitAudioDevice();
    audio_bank.initialized = IsAudioDeviceReady();
    if (!audio_bank.initialized) return;

    if (file_is_available(RAMIFY_MUSIC_TITLE)) {
        audio_bank.title_music = LoadMusicStream(RAMIFY_MUSIC_TITLE);
        audio_bank.title_music.looping = true;
        audio_bank.title_loaded = true;
    }
    if (file_is_available(RAMIFY_MUSIC_GAMEPLAY)) {
        audio_bank.gameplay_music = LoadMusicStream(RAMIFY_MUSIC_GAMEPLAY);
        audio_bank.gameplay_music.looping = true;
        audio_bank.gameplay_loaded = true;
    }
    for (int i = 0; i < 10; ++i) {
        if (file_is_available(sound_paths[i])) {
            audio_bank.sounds[i] = LoadSound(sound_paths[i]);
            audio_bank.sound_loaded[i] = true;
        }
    }
}

void audio_shutdown(void) {
    if (!audio_bank.initialized) return;
    if (audio_bank.title_loaded) UnloadMusicStream(audio_bank.title_music);
    if (audio_bank.gameplay_loaded) UnloadMusicStream(audio_bank.gameplay_music);
    for (int i = 0; i < 10; ++i) {
        if (audio_bank.sound_loaded[i]) UnloadSound(audio_bank.sounds[i]);
    }
    CloseAudioDevice();
    memset(&audio_bank, 0, sizeof(audio_bank));
}

void audio_set_title_music(void) {
    if (!audio_bank.initialized) return;
    if (audio_bank.gameplay_loaded) StopMusicStream(audio_bank.gameplay_music);
    audio_bank.title_active = true;
    if (audio_bank.title_loaded && !IsMusicStreamPlaying(audio_bank.title_music)) {
        PlayMusicStream(audio_bank.title_music);
    }
}

void audio_set_gameplay_music(void) {
    if (!audio_bank.initialized) return;
    if (audio_bank.title_loaded) StopMusicStream(audio_bank.title_music);
    audio_bank.title_active = false;
    if (audio_bank.gameplay_loaded && !IsMusicStreamPlaying(audio_bank.gameplay_music)) {
        PlayMusicStream(audio_bank.gameplay_music);
    }
}

void audio_update(float delta_time, bool player_is_moving) {
    if (!audio_bank.initialized) return;
    if (audio_bank.title_active && audio_bank.title_loaded) {
        UpdateMusicStream(audio_bank.title_music);
    } else if (audio_bank.gameplay_loaded) {
        UpdateMusicStream(audio_bank.gameplay_music);
    }

    /* Short running clips are retriggered at a modest interval while moving. */
    if (player_is_moving && audio_bank.sound_loaded[SOUND_RUNNING]) {
        audio_bank.running_timer -= delta_time;
        if (audio_bank.running_timer <= 0.0f) {
            play_sound_index(SOUND_RUNNING);
            audio_bank.running_timer = 0.30f;
        }
    } else {
        audio_bank.running_timer = 0.0f;
    }
}

void audio_play_key_pickup(void)       { play_sound_index(SOUND_KEY_PICKUP); }
void audio_play_chest_open(void)       { play_sound_index(SOUND_CHEST_OPEN); }
void audio_play_door_open(void)        { play_sound_index(SOUND_DOOR_OPEN); }
void audio_play_player_hit(void)       { play_sound_index(SOUND_PLAYER_HIT); }
void audio_play_enemy_chase(void)      { play_sound_index(SOUND_ENEMY_CHASE); }
void audio_play_level_complete(void)   { play_sound_index(SOUND_LEVEL_COMPLETE); }
void audio_play_game_over(void)        { play_sound_index(SOUND_GAME_OVER); }
void audio_play_ui_confirm(void)       { play_sound_index(SOUND_UI_CONFIRM); }
void audio_play_ui_back(void)          { play_sound_index(SOUND_UI_BACK); }
