#include "goalie.h"

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* A solid floor and three rows of clearance define the two-column lane. */
static void test_spawn_finds_lane(void)
{
    const int tiles[5 * 9] = {
        [9 + 1] = TILE_SOLID,
        [4 * 9 + 2] = TILE_SOLID, [4 * 9 + 3] = TILE_SOLID,
        [4 * 9 + 4] = TILE_SOLID, [4 * 9 + 5] = TILE_SOLID,
        [4 * 9 + 6] = TILE_SOLID, [4 * 9 + 8] = TILE_SOLID
    };
    goalie_t boss;
    assert(goalie_spawn(&boss, tiles, 9, 5, 3, 3));
    assert(boss.alive && boss.hp == 5);
    assert(boss.left == 64.0f && boss.right == 160.0f);
    Rectangle box = goalie_bounds(&boss);
    assert(box.x == 96.0f && box.y == 32.0f);
    assert(box.width == 64.0f && box.height == 96.0f);
}

/* A wall in either column blocks the lane even when it has a floor. */
static void test_lane_stops_at_wall_and_map_edge(void)
{
    const int tiles[4 * 6] = {
        [2] = TILE_SOLID,
        [3 * 6] = TILE_SOLID, [3 * 6 + 1] = TILE_SOLID,
        [3 * 6 + 2] = TILE_SOLID, [3 * 6 + 3] = TILE_SOLID,
        [3 * 6 + 4] = TILE_SOLID, [3 * 6 + 5] = TILE_SOLID
    };
    goalie_t boss;
    assert(goalie_spawn(&boss, tiles, 6, 4, 3, 2));
    assert(boss.left == 96.0f && boss.right == 128.0f);
}
/* An overhang, a missing floor tile, or the map edge rejects the spawn. */
static void test_spawn_rejects_unsupported_footprint(void)
{
    const int tiles[4 * 4] = { [1] = TILE_SOLID, [12] = TILE_SOLID,
                               [13] = TILE_SOLID, [14] = TILE_SOLID };
    goalie_t boss = { 0 };
    assert(!goalie_spawn(&boss, tiles, 4, 4, 1, 2));
    assert(!goalie_spawn(&boss, tiles, 4, 4, 2, 2));
    assert(!goalie_spawn(&boss, tiles, 4, 4, 3, 2));
    assert(!goalie_spawn(&boss, tiles, 4, 4, 0, 1));
    assert(!goalie_spawn(&boss, tiles, 4, 4, 0, 3));
    assert(!boss.alive);
}

/* The boss travels at 90 pixels/second and turns without crossing either end. */
static void test_patrol_clamps_and_turns(void)
{
    const int tiles[4 * 3] = { [9] = TILE_SOLID, [10] = TILE_SOLID, [11] = TILE_SOLID };
    goalie_t boss;
    assert(goalie_spawn(&boss, tiles, 3, 4, 0, 2));

    goalie_update(&boss, NULL, 0, tiles, 3, 4, 0.25f);
    assert(boss.x == 22.5f && boss.direction == 1);
    goalie_update(&boss, NULL, 0, tiles, 3, 4, 0.25f);
    assert(boss.x == 32.0f && boss.direction == -1);
    goalie_update(&boss, NULL, 0, tiles, 3, 4, 0.50f);
    assert(boss.x == 0.0f && boss.direction == 1);
}

/* Count active shots without assuming which pool slots a volley uses. */
static int active_shots(const goalie_shot_t *shots, int shot_count)
{
    int active = 0;
    for (int i = 0; i < shot_count; i++) {
        if (shots[i].active) {
            active++;
        }
    }
    return active;
}

/* Fire at 0.75 seconds, then 1.5 seconds later, in all four directions. */
static void test_volley_timing_and_directions(void)
{
    const int tiles[4 * 2] = { [6] = TILE_SOLID, [7] = TILE_SOLID };
    goalie_t boss;
    goalie_shot_t shots[GOALIE_MAX_SHOTS] = { 0 };
    assert(goalie_spawn(&boss, tiles, 2, 4, 0, 2));

    goalie_update(&boss, shots, GOALIE_MAX_SHOTS, tiles, 2, 4, 0.50f);
    assert(active_shots(shots, GOALIE_MAX_SHOTS) == 0);
    goalie_update(&boss, shots, GOALIE_MAX_SHOTS, tiles, 2, 4, 0.25f);
    assert(active_shots(shots, GOALIE_MAX_SHOTS) == 4);

    int left = 0;
    int right = 0;
    int up = 0;
    int down = 0;
    for (int i = 0; i < GOALIE_MAX_SHOTS; i++) {
        if (!shots[i].active) {
            continue;
        }
        assert(shots[i].position.x == 32.0f && shots[i].position.y == 48.0f);
        Vector2 v = shots[i].velocity;
        left += v.x == -180.0f && v.y == 0.0f;
        right += v.x == 180.0f && v.y == 0.0f;
        up += v.x == 0.0f && v.y == -180.0f;
        down += v.x == 0.0f && v.y == 180.0f;
    }
    assert(left == 1 && right == 1 && up == 1 && down == 1);

    goalie_update(&boss, shots, GOALIE_MAX_SHOTS, tiles, 2, 4, 1.25f);
    assert(active_shots(shots, GOALIE_MAX_SHOTS) == 0);
    goalie_update(&boss, shots, GOALIE_MAX_SHOTS, tiles, 2, 4, 0.25f);
    assert(active_shots(shots, GOALIE_MAX_SHOTS) == 4);
}

/* Fast shots cannot skip a solid tile, and shots leave the pool at world edges. */
static void test_shots_stop_at_wall_or_edge(void)
{
    const int tiles[7 * 7] = { [7 + 2] = TILE_SOLID, [3 * 7 + 1] = TILE_SOLID };
    goalie_t boss = { .alive = true, .fire_timer = 1.5f };
    goalie_shot_t shots[] = {
        { { 16.0f, 48.0f }, { 180.0f, 0.0f }, true },
        { { 48.0f, 48.0f }, { 0.0f, 180.0f }, true },
        { { 16.0f, 16.0f }, { -180.0f, 0.0f }, true },
        { { 160.0f, 16.0f }, { 0.0f, 180.0f }, true }
    };

    goalie_update(&boss, shots, 4, tiles, 7, 7, 0.50f);
    assert(!shots[0].active && !shots[1].active && !shots[2].active);
    assert(shots[3].active && shots[3].position.y == 106.0f);
}

/* Boss body contact and volley damage ignore inactive objects. */
static void test_boss_and_shots_hit_player(void)
{
    Rectangle player = { 32.0f, 32.0f, 44.0f, 64.0f };
    goalie_t boss = { .alive = true };
    goalie_shot_t shots[] = {
        { .position = { 10.0f, 10.0f }, .active = true },
        { .position = { 40.0f, 50.0f }, .active = true }
    };
    assert(goalie_touches_player(&boss, player));
    boss.alive = false;
    assert(!goalie_touches_player(&boss, player));
    assert(goalie_shots_hit_player(shots, 2, player));
    assert(shots[0].active && !shots[1].active);
    assert(!goalie_shots_hit_player(shots, 2, player));
}

/* Five hits defeat the boss; its next update removes the whole live volley. */
static void test_player_shots_defeat_boss_and_clear_volley(void)
{
    const int tiles[4 * 2] = { [6] = TILE_SOLID, [7] = TILE_SOLID };
    goalie_t boss;
    goalie_shot_t volley[GOALIE_MAX_SHOTS] = { 0 };
    assert(goalie_spawn(&boss, tiles, 2, 4, 0, 2));
    goalie_update(&boss, volley, GOALIE_MAX_SHOTS, tiles, 2, 4, 0.75f);

    projectile_t player_shots[] = {
        { .position = { 16.0f, 16.0f }, .remaining = 100.0f },
        { .position = { 32.0f, 32.0f }, .remaining = 100.0f },
        { .position = { 48.0f, 48.0f }, .remaining = 100.0f },
        { .position = { 80.0f, 48.0f }, .remaining = 100.0f },
        { .position = { 16.0f, 32.0f }, .remaining = 100.0f },
        { .position = { 32.0f, 48.0f }, .remaining = 100.0f }
    };

    bool shot_was_active[] = { true, true, true, true, true, true };
    goalie_take_player_shots(&boss, player_shots, 4, shot_was_active);
    assert(boss.hp == 2 && boss.alive);
    for (int i = 0; i < 3; i++) {
        assert(player_shots[i].remaining == 0.0f);
    }
    assert(player_shots[3].remaining == 100.0f);
    assert(active_shots(volley, GOALIE_MAX_SHOTS) == 4);

    for (int i = 0; i < 6; i++) {
        shot_was_active[i] = player_shots[i].remaining > 0.0f;
    }
    goalie_take_player_shots(&boss, player_shots, 6, shot_was_active);
    assert(boss.hp == 0 && !boss.alive);
    assert(player_shots[4].remaining == 0.0f && player_shots[5].remaining == 0.0f);
    goalie_update(&boss, volley, GOALIE_MAX_SHOTS, tiles, 2, 4, 0.0f);
    assert(active_shots(volley, GOALIE_MAX_SHOTS) == 0);
}

/* A shot that spent its last step inside the boss still deals damage. */
static void test_final_step_shot_hits_boss(void)
{
    goalie_t boss = { .alive = true, .hp = 2 };
    projectile_t shot = { .position = { 16.0f, 16.0f }, .remaining = 0.0f };
    bool was_active[] = { true };
    goalie_take_player_shots(&boss, &shot, 1, was_active);
    assert(boss.hp == 1 && boss.alive);

    bool was_inactive[] = { false };
    goalie_take_player_shots(&boss, &shot, 1, was_inactive);
    assert(boss.hp == 1);
}

/* Stage resets empty any active slot, regardless of where its shot is. */
static void test_clear_shots(void)
{
    goalie_shot_t shots[GOALIE_MAX_SHOTS] = { [0].active = true, [11].active = true };
    goalie_clear_shots(shots, GOALIE_MAX_SHOTS);
    assert(active_shots(shots, GOALIE_MAX_SHOTS) == 0);
}

/* Run the boss logic checks without opening a window. */
int main(void)
{
    test_spawn_finds_lane();
    test_lane_stops_at_wall_and_map_edge();
    test_spawn_rejects_unsupported_footprint();
    test_patrol_clamps_and_turns();
    test_volley_timing_and_directions();
    test_shots_stop_at_wall_or_edge();
    test_boss_and_shots_hit_player();
    test_player_shots_defeat_boss_and_clear_volley();
    test_final_step_shot_hits_boss();
    test_clear_shots();
    return 0;
}
