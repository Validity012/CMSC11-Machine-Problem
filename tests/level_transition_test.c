#include "stage1_library.h"
#include "level_loader.h"
#include "player.h"

#undef NDEBUG
#include <assert.h>

int main(void)
{
    int tiles[LEVEL_MAX_ROWS * LEVEL_MAX_COLUMNS];
    Vector2 spawn;

    assert(stage1_library_load(1, tiles, &spawn));
    assert(stage1_library_get_level() == 1);

    level_map_t map;
    assert(level_map_load(&map, 1));
    assert(stage1_library_get_char(map.exit_column, map.exit_row) == 'E');

    player_t player = { 0 };
    player.x = (float)(map.exit_column * TILE_SIZE);
    player.y = (float)(map.exit_row * TILE_SIZE);
    assert(stage1_library_player_at_exit(&player));

    player.x = spawn.x;
    player.y = spawn.y;
    assert(!stage1_library_player_at_exit(&player));

    // Empty/missing next-level files must not replace the current level.
    assert(!stage1_library_load(2, tiles, &spawn));
    assert(stage1_library_get_level() == 1);
    return 0;
}
