#ifndef LIBRARY_HAZARDS_H
#define LIBRARY_HAZARDS_H

#include "raylib.h"
#include <stdbool.h>

#define MAX_FALLING_BOOKS 32
#define MAX_HAZARD_BALLS  16

typedef enum {
    BALL_MODE_FALLING,
    BALL_MODE_ROLLING
} BallMode;

void library_hazards_init(void);
void library_hazards_clear(void);
void hazard_spawn_fan(int col, int row);
void hazard_spawn_ceiling_fan(int col, int row);
void hazard_spawn_book(int col, int row, float delay_offset);
void hazard_spawn_ball(int col, int row, BallMode mode, float dir_x);
void library_hazards_update(Vector2 player_pos, float dt);
Vector2 library_hazards_wind_force(Vector2 player_center);
void library_hazards_render(void);
bool library_hazards_check_player_hit(Rectangle player_hitbox);
void library_hazards_cleanup(void);

#endif
