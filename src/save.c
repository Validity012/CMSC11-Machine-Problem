#include "save.h"
#include "campaign.h"
#include "raylib.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <windows.h>
#else
#include <sys/stat.h>
#endif

#define SAVE_NAME "lee_save.txt"
#define SCORES_NAME "lee_scores.txt"
#define PATH_SIZE 4096
#define LINE_SIZE 128

typedef enum {
    LINE_END,
    LINE_VALID,
    LINE_INVALID
} line_result_t;

enum {
    FIELD_LEVEL,
    FIELD_HEARTS,
    FIELD_LIVES,
    FIELD_BUBBLES,
    FIELD_ELAPSED,
    FIELD_TOWEL,
    FIELD_TOOTHPASTE,
    FIELD_SOAP,
    FIELD_COUNT
};

/* Read one line, consuming it even if it is too long or contains a NUL. */
static line_result_t read_line(FILE *file, char line[LINE_SIZE])
{
    size_t length = 0;
    bool valid = true;
    int ch;
    while ((ch = fgetc(file)) != EOF && ch != '\n') {
        if (ch == '\0' || length == LINE_SIZE - 1) {
            valid = false;
        } else {
            line[length++] = (char)ch;
        }
    }
    if (ch == EOF && length == 0 && valid) {
        return LINE_END;
    }
    line[length] = '\0';
    return valid ? LINE_VALID : LINE_INVALID;
}

/* Return the first character after any whitespace. */
static const char *skip_space(const char *text)
{
    while (isspace((unsigned char)*text)) {
        text++;
    }
    return text;
}

/* Parse an integer and report where the next token starts. */
static bool parse_int(const char *text, char **end, int *value)
{
    errno = 0;
    const long number = strtol(text, end, 10);
    if (text == *end || errno == ERANGE || number < INT_MIN || number > INT_MAX) {
        return false;
    }
    *value = (int)number;
    return true;
}

/* Parse a finite time and report where the next token starts. */
static bool parse_time(const char *text, char **end, float *value)
{
    const float number = strtof(text, end);
    if (text == *end || !isfinite(number)) {
        return false;
    }
    *value = number;
    return true;
}

static bool replace_file(const char *temp_path, const char *path);

/* Write all eight save fields using enough digits to round-trip a float. */
bool save_write_file(const char *path, const save_data_t *data)
{
    char temp_path[PATH_SIZE + sizeof ".tmp"];
    const int length = snprintf(temp_path, sizeof temp_path, "%s.tmp", path);
    if (length < 0 || length >= (int)sizeof temp_path) {
        return false;
    }

    FILE *file = fopen(temp_path, "wb");
    if (file == NULL) {
        return false;
    }
    const bool written = fprintf(file,
        "level=%d\nhearts=%d\nlives=%d\nbubbles=%d\nelapsed=%.9g\n"
        "towel=%d\ntoothpaste=%d\nsoap=%d\n",
        data->level, data->hearts, data->lives, data->bubbles, data->elapsed,
        data->has_towel, data->has_toothpaste, data->has_soap) >= 0;
    if (fclose(file) != 0 || !written || !replace_file(temp_path, path)) {
        remove(temp_path);
        return false;
    }
    return true;
}

/* Parse and clamp one field, rejecting unknown and duplicate keys. */
static bool read_save_field(char *line, save_data_t *saved, unsigned int *seen)
{
    static const char *const keys[FIELD_COUNT] = {
        "level", "hearts", "lives", "bubbles", "elapsed", "towel", "toothpaste", "soap"
    };
    char *value = strchr(line, '=');
    if (value == NULL) {
        return false;
    }
    *value++ = '\0';

    unsigned int field = 0;
    while (field < FIELD_COUNT && strcmp(line, keys[field]) != 0) {
        field++;
    }
    if (field == FIELD_COUNT || (*seen & (1u << field)) != 0) {
        return false;
    }

    char *end;
    if (field == FIELD_ELAPSED) {
        float elapsed;
        if (!parse_time(value, &end, &elapsed) || *skip_space(end) != '\0') {
            return false;
        }
        saved->elapsed = elapsed < 0.0f ? 0.0f : elapsed;
    } else {
        int number;
        if (!parse_int(value, &end, &number) || *skip_space(end) != '\0') {
            return false;
        }
        if (field >= FIELD_TOWEL && number != 0 && number != 1) {
            return false;
        }
        switch (field) {
            case FIELD_LEVEL: saved->level = number < 1 ? 1 : number; break;
            case FIELD_HEARTS: saved->hearts = number < 0 ? 0 : (number > 3 ? 3 : number); break;
            case FIELD_LIVES: saved->lives = number < 0 ? 0 : number; break;
            case FIELD_BUBBLES: saved->bubbles = number < 0 ? 0 : number; break;
            case FIELD_TOWEL: saved->has_towel = number == 1; break;
            case FIELD_TOOTHPASTE: saved->has_toothpaste = number == 1; break;
            case FIELD_SOAP: saved->has_soap = number == 1; break;
        }
    }
    *seen |= 1u << field;
    return true;
}

/* Commit the parsed save to the caller only after the whole file is valid. */
bool save_read_file(const char *path, save_data_t *data)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return false;
    }

    save_data_t saved = { 0 };
    char line[LINE_SIZE];
    unsigned int seen = 0;
    line_result_t result;
    while ((result = read_line(file, line)) == LINE_VALID) {
        if (!read_save_field(line, &saved, &seen)) {
            break;
        }
    }
    const unsigned int all_fields = (1u << FIELD_COUNT) - 1u;
    const bool valid = result == LINE_END && !ferror(file) && seen == all_fields &&
                       saved.lives > 0 && saved.level <= CAMPAIGN_LEVEL_COUNT;
    if (fclose(file) != 0 || !valid) {
        return false;
    }
    *data = saved;
    return true;
}

/* Parse a nonnegative time and bubble count separated by whitespace. */
static bool parse_score(const char *line, score_entry_t *score)
{
    char *end;
    return parse_time(line, &end, &score->time) && score->time >= 0.0f &&
           isspace((unsigned char)*end) &&
           parse_int(end, &end, &score->bubbles) && score->bubbles >= 0 &&
           *skip_space(end) == '\0';
}

/* Insert a run into the ranked list, discarding the worst when full. */
static void insert_score(score_entry_t *entries, int capacity, int *count,
                         score_entry_t score)
{
    int index = 0;
    while (index < *count &&
           (entries[index].time < score.time ||
            (entries[index].time == score.time && entries[index].bubbles >= score.bubbles))) {
        index++;
    }
    if (index == capacity) {
        return;
    }
    if (*count < capacity) {
        (*count)++;
    }
    for (int i = *count - 1; i > index; i--) {
        entries[i] = entries[i - 1];
    }
    entries[index] = score;
}

/* Read the best runs, distinguishing a missing file from an I/O failure. */
static int read_scores(const char *path, score_entry_t *entries, int capacity)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return errno == ENOENT ? 0 : -1;
    }

    int count = 0;
    char line[LINE_SIZE];
    line_result_t result;
    while ((result = read_line(file, line)) != LINE_END) {
        score_entry_t score;
        if (result == LINE_VALID && parse_score(line, &score)) {
            insert_score(entries, capacity, &count, score);
        }
    }
    const bool read_ok = !ferror(file);
    return fclose(file) == 0 && read_ok ? count : -1;
}

/* Read up to max_entries of the five best runs. */
int scores_load_file(const char *path, score_entry_t *entries, int max_entries)
{
    if (max_entries <= 0) {
        return 0;
    }
    const int capacity = max_entries < SAVE_MAX_SCORES ? max_entries : SAVE_MAX_SCORES;
    const int count = read_scores(path, entries, capacity);
    return count < 0 ? 0 : count;
}

/* Replace the old file without first removing it on Windows or POSIX. */
static bool replace_file(const char *temp_path, const char *path)
{
#ifdef _WIN32
    return MoveFileExA(temp_path, path, MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return rename(temp_path, path) == 0;
#endif
}

/* Add a run and replace the score file only after the new list is written. */
bool scores_add_file(const char *path, float time, int bubbles)
{
    if (!isfinite(time) || time < 0.0f || bubbles < 0) {
        return false;
    }

    score_entry_t entries[SAVE_MAX_SCORES];
    int count = read_scores(path, entries, SAVE_MAX_SCORES);
    if (count < 0) {
        return false;
    }
    insert_score(entries, SAVE_MAX_SCORES, &count, (score_entry_t){ time, bubbles });

    char temp_path[PATH_SIZE + sizeof ".tmp"];
    const int length = snprintf(temp_path, sizeof temp_path, "%s.tmp", path);
    if (length < 0 || length >= (int)sizeof temp_path) {
        return false;
    }
    FILE *file = fopen(temp_path, "wb");
    if (file == NULL) {
        return false;
    }

    bool written = true;
    for (int i = 0; i < count; i++) {
        if (fprintf(file, "%.9g %d\n", entries[i].time, entries[i].bubbles) < 0) {
            written = false;
            break;
        }
    }
    if (fclose(file) != 0 || !written || !replace_file(temp_path, path)) {
        remove(temp_path);
        return false;
    }
    return true;
}

/* Return a per-user data directory that the installed game can write to. */
static bool user_data_directory(char path[PATH_SIZE])
{
#ifdef _WIN32
    char base[PATH_SIZE];
    const DWORD length = GetEnvironmentVariableA("LOCALAPPDATA", base, (DWORD)PATH_SIZE);
    if (length == 0 || length >= (DWORD)PATH_SIZE) {
        return false;
    }
    const int written = snprintf(path, PATH_SIZE, "%s\\Lee Go", base);
    if (written < 0 || written >= PATH_SIZE) {
        return false;
    }
    if (CreateDirectoryA(path, NULL) == 0 && GetLastError() != ERROR_ALREADY_EXISTS) {
        return false;
    }
    return true;
#else
    const char *home = getenv("HOME");
    if (home == NULL || *home == '\0') {
        return false;
    }
    const int written = snprintf(path, PATH_SIZE, "%s/.lee-go", home);
    if (written < 0 || written >= PATH_SIZE) {
        return false;
    }
    if (mkdir(path, 0700) != 0 && errno != EEXIST) {
        return false;
    }
    return true;
#endif
}

/* Get a file in the per-user data directory. */
static bool data_file_path(char path[PATH_SIZE], const char *name)
{
    char directory[PATH_SIZE];
    if (!user_data_directory(directory)) {
        return false;
    }
    const int length = snprintf(path, PATH_SIZE, "%s/%s", directory, name);
    return length >= 0 && length < PATH_SIZE;
}

/* Check whether the default save file exists. */
bool save_exists(void)
{
    char path[PATH_SIZE];
    return data_file_path(path, SAVE_NAME) && FileExists(path);
}

/* Write the default save file. */
bool save_write(const save_data_t *data)
{
    char path[PATH_SIZE];
    return data_file_path(path, SAVE_NAME) && save_write_file(path, data);
}

/* Read the default save file. */
bool save_read(save_data_t *data)
{
    char path[PATH_SIZE];
    return data_file_path(path, SAVE_NAME) && save_read_file(path, data);
}

/* Check that the save can really be read before offering Continue. */
bool save_is_valid(void)
{
    save_data_t saved;
    return save_read(&saved);
}

/* Remove the save file; a save that was already absent is also cleared. */
bool save_clear(void)
{
    char path[PATH_SIZE];
    return data_file_path(path, SAVE_NAME) && (remove(path) == 0 || errno == ENOENT);
}

/* Load the best runs from the default score file. */
int scores_load(score_entry_t *entries, int max_entries)
{
    char path[PATH_SIZE];
    return data_file_path(path, SCORES_NAME) ? scores_load_file(path, entries, max_entries) : 0;
}

/* Add a run to the default score file. */
bool scores_add(float time, int bubbles)
{
    char path[PATH_SIZE];
    return data_file_path(path, SCORES_NAME) && scores_add_file(path, time, bubbles);
}
