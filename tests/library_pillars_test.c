#include "library_pillars.h"
#include "player.h"

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* A spawned pillar becomes a solid 1x3 column and stays in bounds. */
static void test_pillar_collision(void)
{
    enum { width = 8, height = 8 };
    int tiles[width * height] = { 0 };
    player_t player = { 0 };

    player.x = -100.0f;
    player.y = -100.0f;

    library_pillars_clear();
    library_pillar_spawn(2, 3, 1);
    library_pillars_update(&player, 0.016f, tiles, width, height);

    for (int row = 3; row < 6; row++) {
        assert(tiles[row * width + 2] == TILE_SOLID);
    }
    assert(tiles[3 * width + 3] == TILE_EMPTY);

    library_pillars_reset(tiles, width, height);
    for (int row = 3; row < 6; row++) {
        assert(tiles[row * width + 2] == TILE_SOLID);
    }

    library_pillars_clear();
    library_pillar_spawn(7, 7, 1);
    library_pillars_update(&player, 0.016f, tiles, width, height);
    assert(tiles[7 * width + 7] == TILE_SOLID);

    library_pillars_clear();
    library_pillar_spawn(-1, 0, 1);
    library_pillars_update(&player, 0.016f, tiles, width, height);
}

int main(void)
{
    test_pillar_collision();
    return 0;
}
