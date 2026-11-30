#include "stage1_map.h"
#include "level_loader.h"
#include "raylib.h"

#include <string.h>

static level_map_t map;
static bool map_loaded = false;

// Stage 1 comes from levels/level1.txt instead of hardcoded chunks.
char stage1_map_get_char(int col, int row)
{
    if (!map_loaded) {
        map_loaded = true;

        if (!level_map_load(&map, 1) ||
            map.width != WORLD_COLS || map.height != WORLD_ROWS) {
            TraceLog(LOG_ERROR,
                     "STAGE1: levels/level1.txt is missing or has the wrong size");
            memset(map.tiles, '#', sizeof map.tiles);
            map.width = WORLD_COLS;
            map.height = WORLD_ROWS;
        }
    }

    return level_map_at(&map, col, row);
}
