#include "enemy.h"

#undef NDEBUG
#include <assert.h>

/* The platform has a wall on the left and a hole on the right. */
static bool spawn_walker(walker_t *walker)
{
    const int tiles[] = {
        0, 0, 0, 0, 0, 0, 0,
        0, 1, 0, 0, 0, 0, 0,
        1, 1, 1, 1, 1, 0, 1
    };
    return walker_spawn(walker, tiles, 7, 3, 3, 1);
}

/* A live walker patrols without entering the wall or stepping over the hole. */
static void test_patrol(void)
{
    walker_t walker;
    assert(spawn_walker(&walker));
    walker_update(&walker, 0.05f);
    assert(walker_bounds(&walker).x > 96.0f);

    bool reached_right = false;
    bool reached_left = false;
    for (int i = 0; i < 80; i++) {
        walker_update(&walker, 0.05f);
        Rectangle box = walker_bounds(&walker);
        assert(box.x >= 64.0f && box.x + box.width <= 160.0f);
        assert(box.y == 32.0f);
        if (box.x == 128.0f) reached_right = true;
        if (box.x == 64.0f) reached_left = true;
    }
    assert(reached_left && reached_right);
}

/* A spawn above an unsupported tile cannot put a walker in midair. */
static void test_spawn_without_floor(void)
{
    walker_t walker;
    const int tiles[] = { 0, 0, 0, 1, 0, 1 };
    assert(!walker_spawn(&walker, tiles, 3, 2, 1, 0));
}

/* A normal jump can stomp, even if the tile solver stopped downward speed. */
static void test_stomp(void)
{
    walker_t walker;
    player_t player;
    assert(spawn_walker(&walker));
    player_init(&player, 98.0f, -12.0f);
    player.vy = 0.0f;

    assert(walker_contact(&walker, &player, 98.0f, -40.0f) == WALKER_STOMPED);
    assert(!walker.alive && player.vy < 0.0f && player.y == -32.0f);
    assert(player.hearts == 3);
    assert(walker_contact(&walker, &player, 98.0f, -40.0f) == WALKER_NO_CONTACT);
}

/* Side contact can hurt Lee, but does not kill the walker. */
static void test_side_contact(void)
{
    walker_t walker;
    player_t player;
    assert(spawn_walker(&walker));
    player_init(&player, 70.0f, 20.0f);

    bool hit = walker_contact(&walker, &player, 50.0f, 20.0f) == WALKER_HIT_PLAYER;
    assert(!player_update_health(&player, hit, false, 0.0f, 0.0f));
    assert(walker.alive && player.hearts == 2);
}

/* Descending past the top beside a walker is not a stomp. */
static void test_crosses_top_before_overlapping(void)
{
    walker_t walker;
    player_t player;
    assert(spawn_walker(&walker));
    player_init(&player, 60.0f, -12.0f);

    assert(walker_contact(&walker, &player, 48.0f, -34.0f) == WALKER_HIT_PLAYER);
    assert(walker.alive);
}

/* Run the walker checks without opening the game window. */
int main(void)
{
    test_patrol();
    test_spawn_without_floor();
    test_stomp();
    test_side_contact();
    test_crosses_top_before_overlapping();
    return 0;
}
