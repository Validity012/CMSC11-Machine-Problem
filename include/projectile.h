#ifndef PROJECTILE_H
#define PROJECTILE_H

#include "enemy.h"

typedef struct {
    Vector2 position;
    float remaining; /* Zero means the shot is inactive. */
    int direction;
} projectile_t;

void projectile_pick_up_toothpaste(player_t *player, Vector2 tile);
void projectile_fire(projectile_t *shot, const player_t *player);
void projectile_update(projectile_t *shot, const int *tiles, int cols, int rows,
                       walker_t *walkers, int walker_count, float dt);
void projectile_draw(const projectile_t *shot);

#endif