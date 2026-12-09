#include "audio.h"
#include "paths.h"
#include "raylib.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define AUDIO_NAME_MAX 64
#define AUDIO_SFX_CACHE_MAX 8

typedef struct {
    char name[AUDIO_NAME_MAX];
    Sound sound;
} sfx_entry_t;

static bool audio_ready = false;
static bool music_loaded = false;
static bool muted = false;
static Music music = { 0 };
static char current_music[AUDIO_NAME_MAX] = { 0 };
static char missing_music[AUDIO_NAME_MAX] = { 0 };
static sfx_entry_t sfx_cache[AUDIO_SFX_CACHE_MAX];
static int sfx_count = 0;
static float music_volume = 0.8f;

/* Keep the fixed-size name fields from silently truncating a lookup key. */
static bool audio_name_fits(const char *name) {
    return name != NULL && strlen(name) < AUDIO_NAME_MAX;
}

void audio_init(void) {
    if (audio_ready) {
        return;
    }
    InitAudioDevice();
    audio_ready = IsAudioDeviceReady();
    if (audio_ready) {
        SetMasterVolume(muted ? 0.0f : 1.0f);
    }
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
    current_music[0] = '\0';
}

bool audio_play_music(const char *name) {
    if (!audio_ready || !audio_name_fits(name)) {
        return false;
    }
    if (music_loaded && strcmp(current_music, name) == 0) {
        return true;
    }
    if (missing_music[0] != '\0' && strcmp(missing_music, name) == 0) {
        return false;
    }

    Music next = LoadMusicStream(asset_path(name));
    if (next.ctxData == NULL) {
        snprintf(missing_music, sizeof missing_music, "%s", name);
        return false;
    }

    audio_stop_music();
    missing_music[0] = '\0';
    music = next;
    music_loaded = true;
    snprintf(current_music, sizeof current_music, "%s", name);
    SetMusicVolume(music, music_volume);
    PlayMusicStream(music);
    return true;
}

bool audio_play_sfx(const char *name) {
    if (!audio_ready || !audio_name_fits(name)) {
        return false;
    }

    sfx_entry_t *entry = NULL;
    for (int i = 0; i < sfx_count; i++) {
        if (strcmp(sfx_cache[i].name, name) == 0) {
            entry = &sfx_cache[i];
            break;
        }
    }
    if (entry == NULL) {
        if (sfx_count >= AUDIO_SFX_CACHE_MAX) {
            return false;
        }
        Sound loaded = LoadSound(asset_path(name));
        if (loaded.frameCount == 0) {
            return false;
        }
        entry = &sfx_cache[sfx_count++];
        snprintf(entry->name, sizeof entry->name, "%s", name);
        entry->sound = loaded;
    }

    PlaySound(entry->sound);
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

void audio_toggle_mute(void) {
    muted = !muted;
    if (audio_ready) {
        SetMasterVolume(muted ? 0.0f : 1.0f);
    }
}

bool audio_is_muted(void) {
    return muted;
}

void audio_cleanup(void) {
    audio_stop_music();
    for (int i = 0; i < sfx_count; i++) {
        UnloadSound(sfx_cache[i].sound);
    }
    sfx_count = 0;
    if (audio_ready) {
        CloseAudioDevice();
        audio_ready = false;
    }
}
