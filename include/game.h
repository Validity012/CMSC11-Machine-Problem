#ifndef GAME_H
#define GAME_H

#include "campaign.h"
#include "enemy.h"
#include "goalie.h"
#include "projectile.h"
#include "level_loader.h"

typedef enum {
    STATE_MENU,
    STATE_GAMEPLAY,
    STATE_PAUSED,
    STATE_LEVEL_CLEAR,
    STATE_GAME_OVER,
    STATE_ENDING
} GameState;

#define STAGE1_MAX_WALKERS 32
#define GAME_LEVEL_COUNT CAMPAIGN_LEVEL_COUNT
/* A shot lasts 0.8 seconds, with a 0.4 second gap between shots. */
#define PROJECTILE_SLOTS 3

typedef struct {
    GameState current_state;
    bool exit_requested;
    int tiles[LEVEL_MAX_ROWS * LEVEL_MAX_COLUMNS];
    Vector2 stage1_spawn;
    player_t player;
    int level; /* Current level number. */
    player_t floor_entry_player; /* Progress restored by Restart Floor. */
    float elapsed;
    float floor_elapsed;
    float save_error_timer;
    float level_clear_error_timer;
    bool level_clear_save_failed;
    walker_t walkers[STAGE1_MAX_WALKERS];
    int walker_count;
    Vector2 bubble_centers[LEVEL_MAX_ROWS * LEVEL_MAX_COLUMNS];
    int bubble_count;
    Texture2D bubble_texture;
    Texture2D towel_texture;
    Texture2D toothpaste_texture;
    Texture2D soap_texture;
    Vector2 towel_position;
    bool towel_placed;
    Vector2 toothpaste_position;
    bool toothpaste_placed;
    Vector2 soap_position;
    bool soap_placed;
    projectile_t shots[PROJECTILE_SLOTS];
    goalie_t goalie;
    goalie_shot_t goalie_shots[GOALIE_MAX_SHOTS];
    bool goalie_placed;
} game_t;

/* How the windowed game starts after the console launcher. */
typedef enum {
    GAME_START_NEW,
    GAME_START_CONTINUE,
    GAME_START_TITLE
} game_start_mode_t;

void game_init(game_t *game, game_start_mode_t mode);
void game_spawn_encounters(game_t *game, bool spawn_collectibles);
void game_update(game_t *game);
void game_draw(const game_t *game);
bool game_should_exit(const game_t *game);
void game_cleanup(game_t *game);

#endif
