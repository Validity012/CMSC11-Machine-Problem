#ifndef GAME_H
#define GAME_H

#include "enemy.h"
#include "stage1_map.h"

typedef enum {
    STATE_MENU,
    STATE_GAMEPLAY
} GameState;

#define STAGE1_MAX_WALKERS 32

typedef struct {
    GameState current_state;
    bool exit_requested;
    int tiles[WORLD_ROWS * WORLD_COLS];
    Vector2 stage1_spawn;
    player_t player;
    walker_t walkers[STAGE1_MAX_WALKERS];
    int walker_count;
    Vector2 bubble_centers[WORLD_ROWS * WORLD_COLS];
    int bubble_count;
    Texture2D bubble_texture;
    Vector2 towel_position;
    bool towel_placed;
} game_t;

void game_init(game_t *game);
void game_update(game_t *game);
void game_draw(const game_t *game);
bool game_should_exit(const game_t *game);
void game_cleanup(const game_t *game);

#endif
