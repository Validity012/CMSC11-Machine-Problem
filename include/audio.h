#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

/* Initialize the raylib audio device. Safe to call once after the window opens. */
void audio_init(void);

/* Feed the music stream once per frame. */
void audio_update(void);

/* Release the current music, sound effect, and audio device. */
void audio_cleanup(void);

/* Load and loop a music asset such as "music/theme.ogg". */
bool audio_play_music(const char *name);

/* Stop and unload the current music. */
void audio_stop_music(void);

/* Load and play a one-shot sound effect asset. */
bool audio_play_sfx(const char *name);

/* Set music volume from 0.0 to 1.0. */
void audio_set_music_volume(float volume);

#endif
