#include "audio.h"
#include "paths.h"
#include "raylib.h"

#include <stddef.h>

static bool audio_ready = false;
static bool music_loaded = false;
static bool sfx_loaded = false;
static Music music = { 0 };
static Sound sfx = { 0 };
static float music_volume = 0.8f;

void audio_init(void) {
    if (audio_ready) {
        return;
    }
    InitAudioDevice();
    audio_ready = IsAudioDeviceReady();
}

void audio_update(void) {
    if (audio_ready && music_loaded) {
        UpdateMusicStream(music);
    }
}

void audio_stop_music(void) {
    if (!music_loaded) {
        return;
    }
    StopMusicStream(music);
    UnloadMusicStream(music);
    music_loaded = false;
}

bool audio_play_music(const char *name) {
    if (!audio_ready || name == NULL) {
        return false;
    }

    audio_stop_music();
    music = LoadMusicStream(asset_path(name));
    if (music.stream.buffer == NULL) {
        return false;
    }
    music_loaded = true;
    SetMusicVolume(music, music_volume);
    PlayMusicStream(music);
    return true;
}

bool audio_play_sfx(const char *name) {
    if (!audio_ready || name == NULL) {
        return false;
    }

    if (sfx_loaded) {
        UnloadSound(sfx);
        sfx_loaded = false;
    }
    sfx = LoadSound(asset_path(name));
    if (sfx.frameCount == 0) {
        return false;
    }
    sfx_loaded = true;
    PlaySound(sfx);
    return true;
}

void audio_set_music_volume(float volume) {
    if (volume < 0.0f) {
        volume = 0.0f;
    } else if (volume > 1.0f) {
        volume = 1.0f;
    }
    music_volume = volume;
    if (music_loaded) {
        SetMusicVolume(music, music_volume);
    }
}

void audio_cleanup(void) {
    audio_stop_music();
    if (sfx_loaded) {
        UnloadSound(sfx);
        sfx_loaded = false;
    }
    if (audio_ready) {
        CloseAudioDevice();
        audio_ready = false;
    }
}
