#include "game.h"
#include "stage1_library.h"

#undef NDEBUG
#include <assert.h>
#include <string.h>

/* The Library walker must turn at the final pillar from its first spawn. */
static void test_library_patrol(void)
{
    static game_t game;
    Vector2 spawn;

    assert(stage1_library_load(1, game.tiles, &spawn));
    game_spawn_encounters(&game, true);
    assert(game.walker_count == 1);
    assert(game.walkers[0].left == 71 * TILE_SIZE);
    assert(game.walkers[0].right == 83 * TILE_SIZE);
}

/* The Hallway keeps both walkers on multi-tile lanes and its 15+3 bubbles. */
static void test_hallway_patrols(void)
{
    static game_t game;
    memset(&game, 0, sizeof game);

    Vector2 spawn;
    assert(stage1_library_load(2, game.tiles, &spawn));
    game_spawn_encounters(&game, true);

    assert(spawn.x == 2 * TILE_SIZE);
    assert(spawn.y == 15 * TILE_SIZE - PLAYER_HEIGHT);
    assert(game.walker_count == 2);
    assert(game.walkers[0].alive && game.walkers[1].alive);
    /* Row-major scan puts the row-12 lookout patrol first. */
    assert(game.walkers[0].left == 66 * TILE_SIZE);
    assert(game.walkers[0].right == 72 * TILE_SIZE);
    assert(game.walkers[1].left == 50 * TILE_SIZE);
    assert(game.walkers[1].right == 53 * TILE_SIZE);
    assert(game.walkers[0].right - game.walkers[0].left >= TILE_SIZE);
    assert(game.walkers[1].right - game.walkers[1].left >= TILE_SIZE);

    assert(game.bubble_count == 18);
    assert(game.toothpaste_placed);
    assert(game.toothpaste_position.x == 114 * TILE_SIZE);
    assert(game.toothpaste_position.y == 14 * TILE_SIZE);
    assert(!game.towel_placed);
    assert(!game.soap_placed);
    assert(!game.goalie_placed);

    player_t player;
    player_init(&player, 116.0f * TILE_SIZE, 14.0f * TILE_SIZE);
    assert(stage1_library_player_at_exit(&player));
}

/* A life loss must restore the fight without erasing run progress. */
static void test_encounter_reset(void)
{
    static game_t game;
    memset(&game, 0, sizeof game);

    Vector2 spawn;
    assert(stage1_library_load(3, game.tiles, &spawn));
    game.level = 3;

    // The first spawn reads every map marker.
    game_spawn_encounters(&game, true);
    assert(game.walker_count == 1);
    assert(game.goalie_placed);
    assert(game.goalie.alive);
    assert(!game.toothpaste_placed);
    assert(game.soap_placed);

    const int bubbles_before = game.bubble_count;
    const Vector2 towel_position = { 5.0f, 6.0f };
    game.player.bubbles = 12;
    game.player.has_towel = true;
    game.bubble_count = 7;
    game.towel_placed = true;
    game.towel_position = towel_position;

    // Damage or defeat everything that a respawn has to replace.
    game.walkers[0].alive = false;
    game.goalie.hp = 1;
    game.goalie_shots[0].active = true;
    game.shots[0].remaining = 1.0f;

    // A life-loss reset keeps collectibles and clears the encounters.
    game_spawn_encounters(&game, false);
    assert(game.walker_count == 1);
    assert(game.walkers[0].alive);
    assert(game.goalie_placed);
    assert(game.goalie.alive);
    assert(game.goalie.hp == GOALIE_MAX_HP);
    assert(!game.goalie_shots[0].active);
    assert(game.shots[0].remaining == 0.0f);
    assert(game.player.bubbles == 12);
    assert(game.player.has_towel);
    assert(game.bubble_count == 7);
    assert(game.towel_placed);
    assert(game.towel_position.x == towel_position.x);
    assert(game.towel_position.y == towel_position.y);
    assert(bubbles_before > 0);
}

int main(void)
{
    test_library_patrol();
    test_hallway_patrols();
    test_encounter_reset();
    return 0;
}
