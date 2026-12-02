#include "goalie.h"
#include <stddef.h>

#define GOALIE_WIDTH_TILES 2
#define GOALIE_HEIGHT_TILES 3
#define GOALIE_SPEED 90.0f
#define GOALIE_FIRE_INTERVAL 1.5f
#define GOALIE_SHOT_SPEED 180.0f
#define GOALIE_SHOT_RADIUS 4.0f

/* One column of the footprint needs a floor and three clear tiles. */
static bool goalie_column_supported(const int *tiles, int cols, int col, int bottom_row)
{
    if (tiles[(bottom_row + 1) * cols + col] != TILE_SOLID) {
        return false;
    }
    int top_row = bottom_row + 1 - GOALIE_HEIGHT_TILES;
    for (int r = top_row; r <= bottom_row; r++) {
        int tile = tiles[r * cols + col];
        if (tile == TILE_SOLID || tile == TILE_PIT) {
            return false;
        }
    }
    return true;
}

/* Find the continuous patrol lane around the bottom-left marker tile. */
bool goalie_spawn(goalie_t *boss, const int *tiles, int cols, int rows,
                  int col, int bottom_row)
{
    if (col < 0 || col > cols - GOALIE_WIDTH_TILES ||
        bottom_row < GOALIE_HEIGHT_TILES - 1 || bottom_row >= rows - 1 ||
        !goalie_column_supported(tiles, cols, col, bottom_row) ||
        !goalie_column_supported(tiles, cols, col + GOALIE_WIDTH_TILES - 1, bottom_row)) {
        return false;
    }

    int left = col;
    int right = col;
    /* Each step only needs to check the column entering the footprint. */
    while (left > 0 && goalie_column_supported(tiles, cols, left - 1, bottom_row)) {
        left--;
    }
    while (right < cols - GOALIE_WIDTH_TILES &&
           goalie_column_supported(tiles, cols, right + GOALIE_WIDTH_TILES, bottom_row)) {
        right++;
    }

    boss->x = (float)(col * TILE_SIZE);
    boss->y = (float)((bottom_row + 1 - GOALIE_HEIGHT_TILES) * TILE_SIZE);
    boss->left = (float)(left * TILE_SIZE);
    boss->right = (float)(right * TILE_SIZE);
    boss->direction = col == right ? -1 : 1;
    boss->hp = GOALIE_MAX_HP;
    boss->fire_timer = 0.75f;
    boss->alive = true;
    return true;
}

/* The drawing and the two body collision checks share this box. */
Rectangle goalie_bounds(const goalie_t *boss)
{
    return (Rectangle){ boss->x, boss->y,
                        GOALIE_WIDTH_TILES * TILE_SIZE, GOALIE_HEIGHT_TILES * TILE_SIZE };
}

/* Turn at either lane end without moving into the neighboring tile. */
static void goalie_move(goalie_t *boss, float dt)
{
    if (boss->left == boss->right) {
        return;
    }

    boss->x += boss->direction * GOALIE_SPEED * dt;
    if (boss->x >= boss->right) {
        boss->x = boss->right;
        boss->direction = -1;
    } else if (boss->x <= boss->left) {
        boss->x = boss->left;
        boss->direction = 1;
    }
}

/* A shot whose center leaves the map can no longer hit anything. */
static bool shot_on_map(Vector2 position, int cols, int rows)
{
    return position.x >= 0.0f && position.x < cols * TILE_SIZE &&
           position.y >= 0.0f && position.y < rows * TILE_SIZE;
}

/* Visit each crossed tile so a fast cardinal shot cannot jump a wall. */
static void goalie_move_shot(goalie_shot_t *shot, const int *tiles, int cols, int rows, float dt)
{
    Vector2 next = { shot->position.x + shot->velocity.x * dt,
                     shot->position.y + shot->velocity.y * dt };
    if (!shot_on_map(shot->position, cols, rows) || !shot_on_map(next, cols, rows)) {
        shot->active = false;
        return;
    }

    int col = (int)(shot->position.x / TILE_SIZE);
    int row = (int)(shot->position.y / TILE_SIZE);
    int next_col = (int)(next.x / TILE_SIZE);
    int next_row = (int)(next.y / TILE_SIZE);
    int col_step = next_col > col ? 1 : -1;
    int row_step = next_row > row ? 1 : -1;
    for (;;) {
        if (tiles[row * cols + col] == TILE_SOLID) {
            shot->active = false;
            return;
        }
        if (col != next_col) {
            col += col_step;
        } else if (row != next_row) {
            row += row_step;
        } else {
            break;
        }
    }
    shot->position = next;
}

/* Fire all four directions if there is room without replacing live shots. */
static void goalie_fire_volley(const goalie_t *boss, goalie_shot_t *shots, int shot_count)
{
    static const Vector2 velocities[] = {
        { -GOALIE_SHOT_SPEED, 0.0f }, { GOALIE_SHOT_SPEED, 0.0f },
        { 0.0f, -GOALIE_SHOT_SPEED }, { 0.0f, GOALIE_SHOT_SPEED }
    };
    int slots[4];
    int free_count = 0;
    for (int i = 0; i < shot_count && free_count < 4; i++) {
        if (!shots[i].active) {
            slots[free_count++] = i;
        }
    }
    if (free_count < 4) {
        return;
    }

    Rectangle box = goalie_bounds(boss);
    Vector2 center = { box.x + box.width * 0.5f, box.y + box.height * 0.5f };
    for (int i = 0; i < 4; i++) {
        shots[slots[i]] = (goalie_shot_t){ center, velocities[i], true };
    }
}

/* Move the boss and its live shots, then fire any volley due this frame. */
void goalie_update(goalie_t *boss, goalie_shot_t *shots, int shot_count,
                   const int *tiles, int cols, int rows, float dt)
{
    if (!boss->alive) {
        goalie_clear_shots(shots, shot_count);
        return;
    }

    goalie_move(boss, dt);
    for (int i = 0; i < shot_count; i++) {
        if (shots[i].active) {
            goalie_move_shot(&shots[i], tiles, cols, rows, dt);
        }
    }

    boss->fire_timer -= dt;
    if (boss->fire_timer <= 0.0f) {
        goalie_fire_volley(boss, shots, shot_count);
        boss->fire_timer += GOALIE_FIRE_INTERVAL;
    }
}

/* Touching any part of the live boss hurts Lee. */
bool goalie_touches_player(const goalie_t *boss, Rectangle player)
{
    return boss->alive && CheckCollisionRecs(goalie_bounds(boss), player);
}

/* Remove each shot that hits Lee and report one hit to the health system. */
bool goalie_shots_hit_player(goalie_shot_t *shots, int shot_count, Rectangle player)
{
    bool hit = false;
    for (int i = 0; i < shot_count; i++) {
        if (shots[i].active && CheckCollisionCircleRec(shots[i].position, GOALIE_SHOT_RADIUS, player)) {
            shots[i].active = false;
            hit = true;
        }
    }
    return hit;
}

/* Each active toothpaste shot inside the living boss deals one point. */
void goalie_take_player_shots(goalie_t *boss, projectile_t *shots, int shot_count,
                              const bool *shot_was_active)
{
    if (!boss->alive) {
        return;
    }

    Rectangle box = goalie_bounds(boss);
    for (int i = 0; i < shot_count; i++) {
        if (shot_was_active != NULL && !shot_was_active[i]) {
            continue;
        }
        if (CheckCollisionPointRec(shots[i].position, box)) {
            shots[i].remaining = 0.0f;
            boss->hp--;
            if (boss->hp == 0) {
                boss->alive = false;
                return;
            }
        }
    }
}

/* Show the boss, its remaining health, and its shots without sprite assets. */
void goalie_draw(const goalie_t *boss, const goalie_shot_t *shots, int shot_count)
{
    if (boss->alive) {
        Rectangle box = goalie_bounds(boss);
        DrawRectangleRec(box, DARKGRAY);
        DrawRectangleLinesEx(box, 1.0f, BLACK);
        for (int i = 0; i < boss->hp; i++) {
            DrawRectangle((int)box.x + 7 + i * 10, (int)box.y + 8, 8, 4, RED);
        }
    }
    for (int i = 0; i < shot_count; i++) {
        if (shots[i].active) {
            DrawCircleV(shots[i].position, GOALIE_SHOT_RADIUS, ORANGE);
        }
    }
}

/* Empty the volley pool on stage reset or boss defeat. */
void goalie_clear_shots(goalie_shot_t *shots, int shot_count)
{
    for (int i = 0; i < shot_count; i++) {
        shots[i].active = false;
    }
}
