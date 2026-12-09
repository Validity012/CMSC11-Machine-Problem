#include "stage1_library.h"
#include "campaign.h"
#include "goalie.h"
#include "level_loader.h"
#include "player.h"

#undef NDEBUG
#include <assert.h>

/* The authored doors and spawn points change as Lee progresses. */
static void test_level_transition(void)
{
    int tiles[LEVEL_MAX_ROWS * LEVEL_MAX_COLUMNS];
    Vector2 spawn;
    const int widths[] = { 128, 117, 128 };
    const int heights[] = { 32, 20, 32 };
    const int starts[] = { 2, 2, 2 };
    const int exits[] = { 81, 116, 124 };
    const int marker_rows[] = { 13, 14, 13 };
    player_t player;

    for (int level = 1; level <= 3; level++) {
        int i = level - 1;
        assert(stage1_library_load(level, tiles, &spawn));
        assert(stage1_library_get_level() == level);
        assert(stage1_library_get_width() == widths[i]);
        assert(stage1_library_get_height() == heights[i]);
        assert(spawn.x == starts[i] * TILE_SIZE);
        assert(spawn.y == (marker_rows[i] + 1) * TILE_SIZE - PLAYER_HEIGHT);

        // Count the pickup and boss markers that make each floor completable.
        int towels = 0;
        int toothpastes = 0;
        int soaps = 0;
        int goalie_cells = 0;
        int goalie_col = -1;
        int goalie_row = -1;
        for (int row = 0; row < heights[i]; row++) {
            for (int col = 0; col < widths[i]; col++) {
                char marker = stage1_library_get_char(col, row);
                if (marker == 'U') towels++;
                if (marker == 'p') toothpastes++;
                if (marker == 's') soaps++;
                if (marker == 'G') {
                    goalie_cells++;
                    if (goalie_col < 0) {
                        goalie_col = col;
                        goalie_row = row;
                    }
                }
            }
        }

        // Each floor must actually contain the item that its gate requires.
        if (level == 1) assert(towels == 1);
        if (level == 2) assert(toothpastes == 1);
        if (level == 3) {
            assert(toothpastes == 1);
            assert(soaps == 1);
            assert(goalie_cells == 2);
            assert(goalie_col >= 0);

            // The two G cells must call a real, living Goalie into the arena.
            int bottom = goalie_row;
            while (bottom + 1 < heights[i] &&
                   stage1_library_get_char(goalie_col, bottom + 1) == 'G') {
                bottom++;
            }
            goalie_t boss = { 0 };
            assert(goalie_spawn(&boss, tiles, widths[i], heights[i],
                                goalie_col, bottom));
            assert(boss.alive);

            // That spawn flag and the live boss keep the bath locked.
            campaign_progress_t progress = {
                .has_towel = true,
                .has_toothpaste = true,
                .has_soap = true,
                .goalie_placed = true,
                .goalie_alive = boss.alive,
            };
            assert(campaign_check_exit(3, &progress) == CAMPAIGN_EXIT_BLOCKED);
            boss.alive = false;
            progress.goalie_alive = boss.alive;
            assert(campaign_check_exit(3, &progress) == CAMPAIGN_EXIT_WIN);
        }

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
