#ifndef LIBRARY_TILES_H
#define LIBRARY_TILES_H

#include "raylib.h"
#include "level_loader.h"
#include "player.h" // Brings in TILE_EMPTY, TILE_SOLID, TILE_PIT
#include <stdbool.h>
#include <stddef.h> // Fixes 'NULL' undeclared error

// Blueprint for a puzzle-piece drawing function
typedef void (*TileDrawFn)(int col, int row, const level_map_t *map);

typedef struct {
    char symbol;
    int collision;     // Uses TILE_EMPTY, TILE_SOLID, TILE_PIT from player.h
    int height_tiles;  // How many tiles tall its solid hitbox is
    TileDrawFn draw;   // The helper function that draws it
} TileDef;

void library_tiles_init(void);
void library_tiles_update(float dt);
void library_tiles_cleanup(void);

/* Select the floor palette before drawing a loaded map. */
void library_tiles_set_level(int level);

const TileDef *library_tiles_get_def(char symbol);
void tile_draw_background(const level_map_t *map, Rectangle view);

// Individual Puzzle-Piece Draw Helpers
void tile_draw_floor_auto(int col, int row, const level_map_t *map);
void tile_draw_pit_shaft(int col, int row, const level_map_t *map);
void tile_draw_hazard_pit(int col, int row, const level_map_t *map);
void tile_draw_pillar(int col, int row, const level_map_t *map);
void tile_draw_hanging_shelf(int col, int row, const level_map_t *map);
void tile_draw_large_shelf(int col, int row, const level_map_t *map);
void tile_draw_high_shelf(int col, int row, const level_map_t *map);
void tile_draw_collapse_step(int col, int row, const level_map_t *map);
void tile_draw_collapse_stomp(int col, int row, const level_map_t *map);
void tile_draw_water(int col, int row, const level_map_t *map);
void tile_draw_book_pile(int col, int row, const level_map_t *map);
void tile_draw_exit_door(int col, int row, const level_map_t *map);

#endif
