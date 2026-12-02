#ifndef GOALIE_H
#define GOALIE_H

#include "projectile.h"

#define GOALIE_MAX_HP 5
#define GOALIE_MAX_SHOTS 12

typedef struct {
    float x, y;
    float left, right;
    int direction;
    int hp;
    float fire_timer;
    bool alive;
} goalie_t;

typedef struct {
    Vector2 position;
    Vector2 velocity;
    bool active;
} goalie_shot_t;

bool goalie_spawn(goalie_t *boss, const int *tiles, int cols, int rows,
                  int col, int bottom_row);
/* A defeated boss clears the volley pool instead of advancing it. */
void goalie_update(goalie_t *boss, goalie_shot_t *shots, int shot_count,
                   const int *tiles, int cols, int rows, float dt);
Rectangle goalie_bounds(const goalie_t *boss);
bool goalie_touches_player(const goalie_t *boss, Rectangle player);
bool goalie_shots_hit_player(goalie_shot_t *shots, int shot_count, Rectangle player);
void goalie_take_player_shots(goalie_t *boss, projectile_t *shots, int shot_count,
                              const bool *shot_was_active);
void goalie_draw(const goalie_t *boss, const goalie_shot_t *shots, int shot_count);
void goalie_clear_shots(goalie_shot_t *shots, int shot_count);

#endif
