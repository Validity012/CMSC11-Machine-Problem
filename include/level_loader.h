#ifndef LEVEL_LOADER_H
#define LEVEL_LOADER_H

#include <stdbool.h>

#define LEVEL_MAX_COLUMNS 200
#define LEVEL_MAX_ROWS 40

typedef struct level_map {
    int width;
    int height;
    int spawn_column;
    int spawn_row;
    int exit_column;
    int exit_row;
    char tiles[LEVEL_MAX_ROWS][LEVEL_MAX_COLUMNS];
} level_map_t;

bool level_map_load_file(level_map_t *map, const char *path);
bool level_map_load(level_map_t *map, int level_number);
char level_map_at(const level_map_t *map, int column, int row);

#endif
