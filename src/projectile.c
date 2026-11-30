#include "projectile.h"

#include <math.h>

#define SHOT_SPEED 480.0f
#define SHOT_RANGE (12.0f * TILE_SIZE)

/* Touching the toothpaste tile unlocks the attack for this run. */
void projectile_pick_up_toothpaste(player_t *player, Vector2 tile)
{
    Rectangle lee = { player->x, player->y, PLAYER_WIDTH, PLAYER_HEIGHT };
    Rectangle toothpaste = { tile.x, tile.y, TILE_SIZE, TILE_SIZE };

    if (CheckCollisionRecs(lee, toothpaste)) {
        player->has_toothpaste = true;
    }
}

/* Start at Lee's center so a nearby wall still blocks the shot. */
void projectile_fire(projectile_t *shot, const player_t *player)
{
    shot->position = (Vector2){
        player->x + PLAYER_WIDTH * 0.5f, player->y + PLAYER_HEIGHT * 0.5f
    };
    shot->direction = player->facing;
    shot->remaining = SHOT_RANGE;
}

/* Find the first wall or map edge in the distance the shot can travel. */
static float wall_distance(const projectile_t *shot, const int *tiles,
                           int cols, int rows, float travel)
{
    float x = shot->position.x;
    float y = shot->position.y;
    if (x < 0.0f || x >= cols * TILE_SIZE || y < 0.0f || y >= rows * TILE_SIZE) {
        return 0.0f;
    }

    int row = (int)(y / TILE_SIZE);
    int col = (int)(x / TILE_SIZE);
    float distance = 0.0f;
    while (distance <= travel) {
        if (col < 0 || col >= cols || tiles[row * cols + col] == TILE_SOLID) {
            return distance;
        }
        float edge = (float)((shot->direction > 0 ? col + 1 : col) * TILE_SIZE);
        distance = (edge - x) * shot->direction;
        col += shot->direction;
    }
    return INFINITY;
}

/* Account for the walker moving until it reaches the end of its lane. */
static float moving_hit_distance(const projectile_t *shot,
                                 const walker_t *walker, float entry)
{
    if (walker->left == walker->right) {
        return entry;
    }
    float lane_end = walker->direction > 0 ? walker->right : walker->left;
    float edge_time = fabsf(lane_end - walker->x) / WALKER_SPEED;
    float speed_along_shot = (float)(walker->direction * shot->direction) * WALKER_SPEED;
    float hit_time = entry / (SHOT_SPEED - speed_along_shot);
    if (hit_time <= edge_time) {
        return SHOT_SPEED * hit_time;
    }
    return entry + speed_along_shot * edge_time;
}

/* Sweep the whole step so a fast shot cannot jump a wall or a walker. */
void projectile_update(projectile_t *shot, const int *tiles, int cols, int rows,
                       walker_t *walkers, int walker_count, float dt)
{
    if (shot->remaining <= 0.0f || dt <= 0.0f) {
        return;
    }

    float travel = fminf(shot->remaining, SHOT_SPEED * dt);
    float stop = wall_distance(shot, tiles, cols, rows, travel);
    int target = -1;

    for (int i = 0; i < walker_count; i++) {
        if (!walkers[i].alive) {
            continue;
        }
        Rectangle box = walker_bounds(&walkers[i]);
        float y = shot->position.y;
        if (y < box.y || y >= box.y + box.height) {
            continue;
        }

        float left = (box.x - shot->position.x) * shot->direction;
        float right = (box.x + box.width - shot->position.x) * shot->direction;
        if (fmaxf(left, right) <= 0.0f) {
            continue;
        }
        float entry = moving_hit_distance(shot, &walkers[i],
                                          fmaxf(0.0f, fminf(left, right)));
        if (entry <= travel && entry < stop) {
            stop = entry;
            target = i;
        }
    }

    if (stop <= travel) {
        shot->position.x += stop * shot->direction;
        shot->remaining = 0.0f;
        if (target >= 0) {
            walkers[target].alive = false;
        }
    } else {
        shot->position.x += travel * shot->direction;
        shot->remaining -= travel;
    }
}

/* Draw the shot with the world objects, not in the HUD. */
void projectile_draw(const projectile_t *shot)
{
    if (shot->remaining > 0.0f) {
        DrawCircleV(shot->position, 4.0f, LIME);
    }
}