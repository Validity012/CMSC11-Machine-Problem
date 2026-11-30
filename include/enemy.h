#ifndef ENEMY_H
#define ENEMY_H

#include "player.h"
#include "raylib.h"

#define WALKER_SPEED 72.0f

typedef struct {
    float x;
    float y;
    float left;
    float right;
    int direction;
    bool alive;
} walker_t;

typedef enum {
    WALKER_NO_CONTACT,
    WALKER_HIT_PLAYER,
    WALKER_STOMPED
} walker_contact_t;

/* Spawn on a solid floor and find the flat lane around the spawn tile. */
bool walker_spawn(walker_t *walker, const int *tiles, int cols, int rows,
                  int col, int row);
void walker_update(walker_t *walker, float dt);
Rectangle walker_bounds(const walker_t *walker);
walker_contact_t walker_contact(walker_t *walker, player_t *player,
                                float old_x, float old_y);

#endif