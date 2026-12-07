// Assigned member: Faith  |  Task: Audio - playback
#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

typedef enum { MUSIC_NONE = -1, MUSIC_TITLE, MUSIC_GAME, MUSIC_COUNT } MusicTrack;
typedef enum {
    SFX_RUN, SFX_LEVEL_COMPLETE, SFX_CAUGHT, SFX_KEY, SFX_DOOR,
    SFX_GAME_OVER, SFX_COUNT
} SoundEffect;

void audio_init(void);
void audio_shutdown(void);
void audio_update(void);                 /* call every frame */
void audio_music(MusicTrack track);
void audio_play(SoundEffect effect);
void audio_running(bool running);

#endif
