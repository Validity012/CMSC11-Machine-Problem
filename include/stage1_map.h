#ifndef STAGE1_MAP_H
#define STAGE1_MAP_H

#define CHUNK_ROWS    16
#define CHUNK_COLS    32
#define GRID_CHUNKS_X 4
#define GRID_CHUNKS_Y 2

#define WORLD_ROWS    (CHUNK_ROWS * GRID_CHUNKS_Y) // 32 rows total
#define WORLD_COLS    (CHUNK_COLS * GRID_CHUNKS_X) // 128 cols total

char stage1_map_get_char(int col, int row);

#endif // STAGE1_MAP_H
