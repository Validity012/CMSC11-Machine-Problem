#ifndef SAVE_H
#define SAVE_H

#include <stdbool.h>

#define SAVE_MAX_SCORES 5

typedef struct {
    int level;
    int hearts;
    int lives;
    int bubbles;
    float elapsed;
    bool has_towel;
    bool has_toothpaste;
    bool has_soap;
} save_data_t;

typedef struct {
    float time;
    int bubbles;
} score_entry_t;

/* Default save and score files in the per-user data directory. */
bool save_exists(void);
bool save_is_valid(void);
bool save_write(const save_data_t *data);
bool save_read(save_data_t *data);
bool save_clear(void);
int scores_load(score_entry_t *entries, int max_entries);
bool scores_add(float time, int bubbles);

/* Use an explicit path instead of the default file. */
bool save_write_file(const char *path, const save_data_t *data);
bool save_read_file(const char *path, save_data_t *data);
bool scores_add_file(const char *path, float time, int bubbles);
int scores_load_file(const char *path, score_entry_t *entries, int max_entries);

#endif
