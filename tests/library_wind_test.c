#include "library_hazards.h"
#include "player.h"

#undef NDEBUG
#include <assert.h>
#include <math.h>

/* A stand fan pushes right only inside its visible stream. */
static void test_stand_fan_wind(void)
{
    library_hazards_clear();
    hazard_spawn_fan(2, 3);

    Vector2 inside = { 128.0f, 128.0f };
    Vector2 force = library_hazards_wind_force(inside);
    assert(force.x > 0.0f);
    assert(fabsf(force.y) < 0.01f);

    Vector2 outside = { 0.0f, 0.0f };
    force = library_hazards_wind_force(outside);
    assert(force.x == 0.0f && force.y == 0.0f);
}

/* A ceiling fan starts pointing right and is also testable without textures. */
static void test_ceiling_fan_wind(void)
{
    library_hazards_clear();
    hazard_spawn_ceiling_fan(2, 3);

    Vector2 inside = { 112.0f, 112.0f };
    Vector2 force = library_hazards_wind_force(inside);
    assert(force.x > 0.0f);
    assert(fabsf(force.y) < 0.01f);
}

/* Wind is stored for the next movement step, but not while climbing. */
static void test_wind_applies_to_player(void)
{
    player_t player = { 0 };
    player_input_t input = { 0 };
    int tiles[8 * 8] = { 0 };

    player_apply_wind(&player, (Vector2){ 420.0f, 0.0f }, 0.016f);
    assert(fabsf(player.wind_force.x - 420.0f) < 0.01f);
    player_update(&player, &input, tiles, 8, 8, 0.016f);
    assert(player.vx > 0.0f);

    player.climbing = true;
    player_apply_wind(&player, (Vector2){ 420.0f, 0.0f }, 0.016f);
    assert(player.wind_force.x == 0.0f && player.wind_force.y == 0.0f);
}

int main(void)
{
    test_stand_fan_wind();
    test_ceiling_fan_wind();
    test_wind_applies_to_player();
    return 0;
}
