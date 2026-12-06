#ifndef STAGE1_LIBRARY_H
#define STAGE1_LIBRARY_H

#include "raylib.h"
#include "player.h"
#include "level_loader.h"

#define CHUNK1_ROWS LEVEL_MAX_ROWS
#define CHUNK1_COLS LEVEL_MAX_COLUMNS

void stage1_library_init(int *tiles_out, Vector2 *spawn_out);
bool stage1_library_load(int level, int *tiles_out, Vector2 *spawn_out);
bool stage1_library_player_at_exit(const player_t *p);
int stage1_library_get_level(void);
void stage1_library_render(const player_t *p);
void stage1_library_cleanup(void);
void stage1_library_reset(void);
bool stage1_library_update(player_t *p, float dt);

char stage1_library_get_char(int col, int row);
Camera2D stage1_library_get_camera(void);
Vector2 stage1_library_get_fan_pos(void);
int stage1_library_get_width(void);
int stage1_library_get_height(void);
void stage1_library_reset(void);

#endif
