#ifndef LIBRARY_TILES_H
#define LIBRARY_TILES_H

#include "raylib.h"

void library_tiles_init(void);
void library_tiles_update(float dt);
void library_tiles_cleanup(void);

// Pure environment blocking (plain colored boxes for floors, walls, pits)
void tile_draw_blocking_box(int col, int row, int cols_wide, int rows_tall, Color fill, Color outline);
void tile_draw_hazard_pit(int col, int row);

// Sprite-based props
void tile_draw_pillar(int col, int row);
void tile_draw_hanging_shelf(int col, int row);
void tile_draw_large_shelf(int col, int row);
void tile_draw_fan_with_wind(Vector2 fan_pos);
void tile_draw_floor(int col, int row, bool is_top_surface, bool is_bottom_surface);
#endif
