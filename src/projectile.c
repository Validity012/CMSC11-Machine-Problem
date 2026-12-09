#include "projectile.h"

#include <math.h>
#include <stddef.h>

#define SHOT_SPEED 480.0f
#define SHOT_RANGE (12.0f * TILE_SIZE)
#define SHOT_OUTER_RADIUS 5.0f
#define SHOT_CORE_RADIUS 2.5f

/*
 * Purpose: Unlock toothpaste shooting when Lee's hitbox touches the pickup tile.
 * Parameters: player (by address, modified), tile (by value).
 * Returns: nothing.
 */
void projectile_pick_up_toothpaste(player_t *player, Vector2 tile)
{
    if (player == NULL) {
        return;
    }

    Rectangle lee = { player->x, player->y, PLAYER_WIDTH, PLAYER_HEIGHT };
    Rectangle toothpaste = { tile.x, tile.y, TILE_SIZE, TILE_SIZE };

    if (CheckCollisionRecs(lee, toothpaste)) {
        player->has_toothpaste = true;
    }
}

/*
 * Purpose: Spawn a toothpaste shot at Lee's center so adjacent walls still
 *          block shots fired point-blank into them.
 * Parameters: shot (by address, modified), player (by address, read only).
 * Returns: nothing.
 */
void projectile_fire(projectile_t *shot, const player_t *player)
{
    if (shot == NULL || player == NULL) {
        return;
    }

    shot->position = (Vector2){
        player->x + PLAYER_WIDTH * 0.5f,
        player->y + PLAYER_HEIGHT * 0.5f
    };
    shot->direction = player->facing >= 0 ? 1 : -1;
    shot->remaining = SHOT_RANGE;
}

/*
 * Purpose: Report whether a toothpaste projectile slot is currently active.
 * Parameters: shot (by address, read only).
 * Returns: true if the shot still has remaining travel range, false otherwise.
 */
bool projectile_is_active(const projectile_t *shot)
{
    return shot != NULL && shot->remaining > 0.0f;
}

/*
 * Purpose: Measure distance from the shot's center to the first solid tile
 *          or map boundary within this frame's travel budget.
 * Parameters: shot (by address, read only), tiles (by address, read only),
 *             cols, rows, travel (by value).
 * Returns: distance to impact, or INFINITY if no wall blocks the step.
 */
static float wall_distance(const projectile_t *shot, const int *tiles,
                           int cols, int rows, float travel)
{
    float x = shot->position.x;
    float y = shot->position.y;
    if (x < 0.0f || x >= (float)(cols * TILE_SIZE) ||
        y < 0.0f || y >= (float)(rows * TILE_SIZE)) {
        return 0.0f;
    }

    int row = (int)(y / TILE_SIZE);
    int col = (int)(x / TILE_SIZE);
    float distance = 0.0f;

    /* Step one tile edge at a time along the shot direction until travel runs out. */
    while (distance <= travel) {
        if (col < 0 || col >= cols || tiles[row * cols + col] == TILE_SOLID) {
            return distance;
        }
        float edge = (float)((shot->direction > 0 ? col + 1 : col) * TILE_SIZE);
        distance = (edge - x) * (float)shot->direction;
        col += shot->direction;
    }
    return INFINITY;
}

/*
 * Purpose: Adjust the hit distance against a patrolling walker so moving
 *          targets are resolved accurately before reaching their lane end.
 * Parameters: shot (by address, read only), walker (by address, read only),
 *             entry (by value).
 * Returns: effective travel distance until contact.
 */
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

/*
 * Purpose: Advance one active toothpaste shot along its horizontal path,
 *          stopping at the nearest solid wall, map edge, or living walker.
 * Parameters: shot (by address, modified), tiles (by address, read only),
 *             cols, rows (by value), walkers (by address, modified),
 *             walker_count (by value), dt (by value).
 * Returns: nothing.
 */
void projectile_update(projectile_t *shot, const int *tiles, int cols, int rows,
                       walker_t *walkers, int walker_count, float dt)
{
    if (shot == NULL || tiles == NULL || cols <= 0 || rows <= 0 ||
        shot->remaining <= 0.0f || dt <= 0.0f) {
        return;
    }

    float travel = fminf(shot->remaining, SHOT_SPEED * dt);
    float stop = wall_distance(shot, tiles, cols, rows, travel);
    int target = -1;

    /* Find the nearest living walker intersecting this shot's row within travel. */
    for (int i = 0; i < walker_count; i++) {
        if (walkers == NULL || !walkers[i].alive) {
            continue;
        }
        Rectangle box = walker_bounds(&walkers[i]);
        float y = shot->position.y;
        if (y < box.y || y >= box.y + box.height) {
            continue;
        }

        float left = (box.x - shot->position.x) * (float)shot->direction;
        float right = (box.x + box.width - shot->position.x) * (float)shot->direction;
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

    /* Commit movement up to the hit point, or advance by the full step. */
    if (stop <= travel) {
        shot->position.x += stop * (float)shot->direction;
        shot->remaining = 0.0f;
        if (target >= 0) {
            walkers[target].alive = false;
        }
    } else {
        shot->position.x += travel * (float)shot->direction;
        shot->remaining -= travel;
    }
}

/*
 * Purpose: Draw an active toothpaste shot as a mint-and-white blob in world space.
 * Parameters: shot (by address, read only).
 * Returns: nothing.
 */
void projectile_draw(const projectile_t *shot)
{
    if (!projectile_is_active(shot)) {
        return;
    }

    DrawCircleV(shot->position, SHOT_OUTER_RADIUS, LIME);
    DrawCircleV(shot->position, SHOT_CORE_RADIUS, RAYWHITE);
}
