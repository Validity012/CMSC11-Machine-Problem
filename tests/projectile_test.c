#include "projectile.h"

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* A player must touch the pickup before pressing shoot can fire a shot. */
static void test_pickup_and_cooldown(void)
{
    const int tiles[8 * 4] = { 0 };
    player_t lee;
    player_init(&lee, 32.0f, 16.0f);
    player_input_t input = { .shoot_pressed = true };

    projectile_pick_up_toothpaste(&lee, (Vector2){ 192.0f, 32.0f });
    player_update(&lee, &input, tiles, 8, 4, 0.01f);
    assert(!lee.shot_fired);

    projectile_pick_up_toothpaste(&lee, (Vector2){ 32.0f, 32.0f });
    player_update(&lee, &input, tiles, 8, 4, 0.01f);
    assert(lee.shot_fired);
    player_update(&lee, &input, tiles, 8, 4, 0.01f);
    assert(!lee.shot_fired);
}

/* A fast shot stops at the first wall, even if a walker is farther ahead. */
static void test_wall_shields_walker(void)
{
    int tiles[8 * 4] = { 0 };
    tiles[8 + 3] = TILE_SOLID;
    walker_t walker = { .x = 128.0f, .y = 32.0f, .alive = true };
    player_t lee;
    player_init(&lee, 32.0f, 16.0f);
    projectile_t shot;
    projectile_fire(&shot, &lee);
    assert(projectile_is_active(&shot));

    projectile_update(&shot, tiles, 8, 4, &walker, 1, 0.05f);
    assert(shot.remaining > 0.0f && shot.position.x > 54.0f && shot.position.x < 96.0f);
    projectile_update(&shot, tiles, 8, 4, &walker, 1, 0.30f);
    assert(!projectile_is_active(&shot) && shot.position.x == 96.0f);
    assert(walker.alive);
}

/* Only the nearest living walker is hit, even when listed last. */
static void test_left_shot_hits_nearest(void)
{
    const int tiles[8 * 4] = { 0 };
    walker_t walkers[] = {
        { .x = 64.0f, .y = 32.0f, .alive = true },
        { .x = 160.0f, .y = 32.0f, .alive = false },
        { .x = 128.0f, .y = 32.0f, .alive = true }
    };
    player_t lee;
    player_init(&lee, 176.0f, 16.0f);
    lee.facing = -1;
    projectile_t shot;
    projectile_fire(&shot, &lee);

    projectile_update(&shot, tiles, 8, 4, walkers, 3, 0.30f);
    assert(shot.remaining == 0.0f && shot.position.x == 160.0f);
    assert(walkers[0].alive && !walkers[2].alive);
}

/* An open lane is not enough to hit enemies outside the shot's range. */
static void test_shot_runs_out_of_range(void)
{
    const int tiles[32 * 4] = { 0 };
    walker_t walker = { .x = 640.0f, .y = 32.0f, .alive = true };
    player_t lee;
    player_init(&lee, 32.0f, 16.0f);
    projectile_t shot;
    projectile_fire(&shot, &lee);

    projectile_update(&shot, tiles, 32, 4, &walker, 1, 2.0f);
    assert(shot.remaining == 0.0f && shot.position.x == 438.0f);
    assert(walker.alive);
}

/* Test contact against the walker's position before the shot runs out. */
static void test_moving_walker_near_range_limit(void)
{
    const int tiles[8 * 4] = { 0 };
    walker_t walker = {
        .x = 76.0f, .y = 32.0f, .left = 32.0f, .right = 192.0f,
        .direction = 1, .alive = true
    };
    player_t lee;
    player_init(&lee, 32.0f, 16.0f);
    projectile_t shot;
    projectile_fire(&shot, &lee);
    shot.remaining = 24.0f;

    projectile_update(&shot, tiles, 8, 4, &walker, 1, 0.05f);
    assert(walker.alive && shot.position.x == 78.0f && shot.remaining == 0.0f);

    projectile_fire(&shot, &lee);
    shot.remaining = 24.0f;
    walker.x = 80.0f;
    walker.direction = -1;
    projectile_update(&shot, tiles, 8, 4, &walker, 1, 0.05f);
    assert(!walker.alive && shot.position.x < 78.0f && shot.remaining == 0.0f);
}

/* Helper and NULL checks do not crash on empty/invalid inputs. */
static void test_active_helper_and_null_guards(void)
{
    projectile_t inactive = { 0 };
    assert(!projectile_is_active(&inactive));
    assert(!projectile_is_active(NULL));
    projectile_pick_up_toothpaste(NULL, (Vector2){ 0.0f, 0.0f });
    projectile_fire(NULL, NULL);
    projectile_update(NULL, NULL, 0, 0, NULL, 0, 0.1f);
}

/* Run the projectile checks without opening the game window. */
int main(void)
{
    test_pickup_and_cooldown();
    test_wall_shields_walker();
    test_left_shot_hits_nearest();
    test_shot_runs_out_of_range();
    test_moving_walker_near_range_limit();
    test_active_helper_and_null_guards();
    return 0;
}
