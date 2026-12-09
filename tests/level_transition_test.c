#include "stage1_library.h"
#include "level_loader.h"
#include "player.h"

#undef NDEBUG
#include <assert.h>

/* The authored doors and spawn points change as Lee progresses. */
static void test_level_transition(void)
{
    int tiles[LEVEL_MAX_ROWS * LEVEL_MAX_COLUMNS];
    Vector2 spawn;
    const int widths[] = { 128, 96, 128 };
    const int heights[] = { 32, 20, 32 };
    const int starts[] = { 2, 3, 2 };
    const int exits[] = { 81, 90, 124 };
    const int marker_rows[] = { 13, 17, 13 };
    player_t player;

    for (int level = 1; level <= 3; level++) {
        int i = level - 1;
        assert(stage1_library_load(level, tiles, &spawn));
        assert(stage1_library_get_level() == level);
        assert(stage1_library_get_width() == widths[i]);
        assert(stage1_library_get_height() == heights[i]);
        assert(spawn.x == starts[i] * TILE_SIZE);
        assert(spawn.y == (marker_rows[i] + 1) * TILE_SIZE - PLAYER_HEIGHT);

        player_init(&player, spawn.x, spawn.y);
        assert(!stage1_library_player_at_exit(&player));
        player.x = (float)(exits[i] * TILE_SIZE);
        player.y = (float)(marker_rows[i] * TILE_SIZE);
        assert(stage1_library_player_at_exit(&player));
    }

    // A missing level must not replace Floor 3 or move its exit.
    const Vector2 floor_three_spawn = spawn;
    assert(!stage1_library_load(4, tiles, &spawn));
    assert(stage1_library_get_level() == 3);
    assert(stage1_library_player_at_exit(&player));
    assert(spawn.x == floor_three_spawn.x && spawn.y == floor_three_spawn.y);
}

/* Crossing the soap tile unlocks the bath key, and respawning keeps it. */
static void test_soap_pickup(void)
{
    player_t player;
    const Vector2 soap = { 6 * TILE_SIZE, 13 * TILE_SIZE };
    player_init(&player, 2 * TILE_SIZE, 12 * TILE_SIZE);
    player_try_pick_up_soap(&player, soap);
    assert(!player.has_soap);

    player.x = soap.x - PLAYER_WIDTH + 1;
    player_try_pick_up_soap(&player, soap);
    assert(player.has_soap);

    assert(!player_update_health(&player, false, true, 2 * TILE_SIZE, 12 * TILE_SIZE));
    assert(player.has_soap);
}

int main(void)
{
    test_level_transition();
    test_soap_pickup();
    return 0;
}
