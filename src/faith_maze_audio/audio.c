// Assigned member: Faith  |  Task: Audio - playback
#include "raylib.h"
#include "audio.h"
#include "sound_list.h"

static const char *const MUSIC_FILE[MUSIC_COUNT] = { SND_TITLE_MUSIC, SND_GAME_MUSIC };
static const char *const SFX_FILE[SFX_COUNT] = {
    SND_RUN, SND_LEVEL_COMPLETE, SND_CAUGHT, SND_KEY, SND_DOOR, SND_GAME_OVER
};

static Music music[MUSIC_COUNT];
static Sound sound[SFX_COUNT];
static bool music_ok[MUSIC_COUNT], sound_ok[SFX_COUNT];
static MusicTrack playing = MUSIC_NONE;

void audio_init(void)
{
    int i;

    for (i = 0; i < MUSIC_COUNT; i++) {
        if (!FileExists(MUSIC_FILE[i]))
            continue;
        music[i] = LoadMusicStream(MUSIC_FILE[i]);
        music_ok[i] = music[i].frameCount > 0;
        if (music_ok[i])
            SetMusicVolume(music[i], MUSIC_VOLUME);
    }
    for (i = 0; i < SFX_COUNT; i++) {
        if (!FileExists(SFX_FILE[i]))
            continue;
        sound[i] = LoadSound(SFX_FILE[i]);
        sound_ok[i] = sound[i].frameCount > 0;
        if (sound_ok[i])
            SetSoundVolume(sound[i], SFX_VOLUME);
    }
}

void audio_shutdown(void)
{
    int i;

    for (i = 0; i < MUSIC_COUNT; i++)
        if (music_ok[i]) UnloadMusicStream(music[i]);
    for (i = 0; i < SFX_COUNT; i++)
        if (sound_ok[i]) UnloadSound(sound[i]);
}

void audio_music(MusicTrack track)
{
    if (track == playing)
        return;
    if (playing != MUSIC_NONE && music_ok[playing])
        StopMusicStream(music[playing]);
    playing = track;
    if (playing != MUSIC_NONE && music_ok[playing])
        PlayMusicStream(music[playing]);
}

void audio_update(void)
{
    if (playing != MUSIC_NONE && music_ok[playing])
        UpdateMusicStream(music[playing]);
}

void audio_play(SoundEffect effect)
{
    if (sound_ok[effect])
        PlaySound(sound[effect]);
}

void audio_running(bool running)
{
    if (!sound_ok[SFX_RUN])
        return;
    if (running && !IsSoundPlaying(sound[SFX_RUN]))
        PlaySound(sound[SFX_RUN]);
    else if (!running && IsSoundPlaying(sound[SFX_RUN]))
        StopSound(sound[SFX_RUN]);
}
