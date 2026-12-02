#include "level_loader.h"

#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define FIXTURE "level_loader_fixture.txt"

// Writes the fixture exactly as given so CRLF tests stay exact.
static bool write_fixture(const char *text)
{
    FILE *file = fopen(FIXTURE, "wb");

    if (file == NULL) {
        return false;
    }

    bool ok = fputs(text, file) >= 0;
    if (fclose(file) != 0) {
        ok = false;
    }
    return ok;
}

// A saved map keeps its size, markers, and solid tiles.
static void test_valid_map(void)
{
    level_map_t map;

    assert(write_fixture("#######\n#S...E#\n#..I..#\n#######\n"));
    assert(level_map_load_file(&map, FIXTURE));
    assert(map.width == 7 && map.height == 4);
    assert(map.spawn_column == 1 && map.spawn_row == 1);
    assert(map.exit_column == 5 && map.exit_row == 1);
    assert(level_map_at(&map, 0, 0) == '#');
    assert(level_map_at(&map, 1, 1) == 'S');
    assert(level_map_at(&map, 3, 2) == 'I');
    assert(level_map_at(&map, -1, 0) == '.');
    assert(level_map_at(&map, 7, 0) == '.');

    remove(FIXTURE);
}

// Windows line endings are accepted.
static void test_crlf(void)
{
    level_map_t map;

    assert(write_fixture("#######\r\n#S...E#\r\n#######\r\n"));
    assert(level_map_load_file(&map, FIXTURE));
    assert(map.width == 7 && map.height == 3);
    assert(map.spawn_column == 1 && map.spawn_row == 1);
    assert(map.exit_column == 5 && map.exit_row == 1);

    remove(FIXTURE);
}

// Bad files are rejected instead of half-loading.
static void test_rejects(void)
{
    level_map_t map;
    const char *bad_maps[] = {
        "#######\n#....E#\n#######\n",   /* no spawn */
        "#######\n#SS..E#\n#######\n",   /* two spawns */
        "#######\n#S....#\n#######\n",   /* no exit */
        "#######\n#S..E#\n#######\n",    /* ragged rows */
        "#######\n#S..XE#\n#######\n",   /* unknown tile */
        ""                               /* empty file */
    };

    for (size_t i = 0; i < sizeof bad_maps / sizeof bad_maps[0]; i++) {
        assert(write_fixture(bad_maps[i]));
        assert(!level_map_load_file(&map, FIXTURE));
    }

    remove(FIXTURE);
    assert(!level_map_load_file(&map, "level_loader_missing.txt"));
    assert(!level_map_load_file(NULL, FIXTURE));
    assert(!level_map_load_file(&map, NULL));
}

// The bundled Stage 1 file must match the expected layout exactly.
static void test_bundled_level(void)
{
    level_map_t map;
    unsigned long checksum = 2166136261u;

    assert(level_map_load(&map, 1));
    assert(map.width == 128 && map.height == 32);
    assert(map.spawn_column == 2 && map.spawn_row == 13);
    assert(map.exit_column == 33 && map.exit_row == 29);
    assert(level_map_at(&map, 119, 9) == 'p');
    /* The walkway from the left platform to the Goalie arena must be continuous. */
    for (int column = 66; column < map.width; column++) {
        assert(level_map_at(&map, column, 11) == '#');
    }

    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            checksum ^= (unsigned char)map.tiles[row][column];
            checksum *= 16777619u;
        }
    }
    assert((checksum & 0xffffffffu) == 3403681927u);

    assert(!level_map_load(&map, 0));
    assert(!level_map_load(&map, 4));
}

int main(void)
{
    test_valid_map();
    test_crlf();
    test_rejects();
    test_bundled_level();
    return 0;
}
