#include "level_loader.h"
#include "paths.h"

#include "raylib.h"

#include <stdio.h>
#include <string.h>

// Symbols used by the level files, including markers for later modules.
static bool level_symbol_known(char tile)
{
    switch (tile) {
    case '.':
    case '#':
    case 'S':
    case 'E':
    case 'B':
    case 'W':
    case 'T':
    case '^':
    case 'I':
    case 'L':
    case 'G':
    case 'P':
    case 'D':
    case 'd':
    case 'O':
    case 'R':
    case 'Q': // Stationary / at-rest ball
    case 'K':
    case 'H':
    case '~':
    case 'C':
    case 'F':
    case 'f': // Ceiling / wall-mounted fan
    case 'o':
    case 'U':
    case 'p':
    case 's':
    case 'M':
        return true;
    default:
        return false;
    }
}

// Loads and checks one level file. The map is only written on success.
bool level_map_load_file(level_map_t *map, const char *path)
{
    if (map == NULL || path == NULL) {
        TraceLog(LOG_ERROR, "LEVEL: NULL map or path");
        return false;
    }

    FILE *file = fopen(path, "r");
    if (file == NULL) {
        TraceLog(LOG_ERROR, "LEVEL: cannot open '%s'", path);
        return false;
    }

    level_map_t loaded;
    memset(&loaded, 0, sizeof loaded);

    char line[LEVEL_MAX_COLUMNS + 3];
    int row = 0;
    int width = 0;
    int spawn_count = 0;
    int exit_count = 0;
    bool ok = true;

    while (fgets(line, (int)sizeof line, file) != NULL) {
        size_t length = strlen(line);

        // Accept both LF and CRLF line endings.
        if (length > 0 && line[length - 1] == '\n') {
            line[--length] = '\0';
        }
        if (length > 0 && line[length - 1] == '\r') {
            line[--length] = '\0';
        }

        if (row >= LEVEL_MAX_ROWS) {
            TraceLog(LOG_ERROR, "LEVEL: '%s' has more than %d rows",
                     path, LEVEL_MAX_ROWS);
            ok = false;
            break;
        }
        if (length == 0) {
            TraceLog(LOG_ERROR, "LEVEL: '%s' row %d is empty", path, row + 1);
            ok = false;
            break;
        }
        if (length > LEVEL_MAX_COLUMNS) {
            TraceLog(LOG_ERROR, "LEVEL: '%s' row %d is wider than %d columns",
                     path, row + 1, LEVEL_MAX_COLUMNS);
            ok = false;
            break;
        }
        if (row == 0) {
            width = (int)length;
        } else if ((int)length != width) {
            TraceLog(LOG_ERROR,
                     "LEVEL: '%s' row %d is %d columns wide, expected %d",
                     path, row + 1, (int)length, width);
            ok = false;
            break;
        }

        for (int column = 0; column < (int)length; column++) {
            char tile = line[column];

            if (!level_symbol_known(tile)) {
                TraceLog(LOG_ERROR,
                         "LEVEL: '%s' row %d column %d has unknown tile '%c'",
                         path, row + 1, column + 1, tile);
                ok = false;
                break;
            }

            if (tile == 'S') {
                loaded.spawn_column = column;
                loaded.spawn_row = row;
                spawn_count++;
            } else if (tile == 'E') {
                loaded.exit_column = column;
                loaded.exit_row = row;
                exit_count++;
            }

            // Keep every marker so later modules can spawn the entity.
            loaded.tiles[row][column] = tile;
        }

        if (!ok) {
            break;
        }
        row++;
    }

    if (ok && ferror(file)) {
        TraceLog(LOG_ERROR, "LEVEL: read error while loading '%s'", path);
        ok = false;
    }

    fclose(file);

    if (ok && row == 0) {
        TraceLog(LOG_ERROR, "LEVEL: '%s' is empty", path);
        ok = false;
    }
    if (ok && spawn_count != 1) {
        TraceLog(LOG_ERROR, "LEVEL: '%s' has %d spawn markers, expected 1",
                 path, spawn_count);
        ok = false;
    }
    if (ok && exit_count != 1) {
        TraceLog(LOG_ERROR, "LEVEL: '%s' has %d exit markers, expected 1",
                 path, exit_count);
        ok = false;
    }

    if (!ok) {
        return false;
    }

    loaded.width = width;
    loaded.height = row;
    *map = loaded;
    return true;
}

// Loads levels/level<number>.txt.
bool level_map_load(level_map_t *map, int level_number)
{
    char name[32];

    if (level_number < 1) {
        TraceLog(LOG_ERROR, "LEVEL: invalid level number %d", level_number);
        return false;
    }
    if (snprintf(name, sizeof name, "level%d.txt", level_number) < 0) {
        return false;
    }
    return level_map_load_file(map, level_path(name));
}

// Reads a tile, treating anything outside the map as empty.
char level_map_at(const level_map_t *map, int column, int row)
{
    if (map == NULL || column < 0 || column >= map->width ||
        row < 0 || row >= map->height) {
        return '.';
    }
    return map->tiles[row][column];
}
