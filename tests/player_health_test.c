#include "player.h"

#undef NDEBUG
#include <assert.h>

/* Damage takes a heart; another contact during invulnerability does not. */
static void test_damage_cooldown(void)
{
    player_t player;
    player_init(&player, 0.0f, 0.0f);

    assert(!player_update_health(&player, true, false, 0.0f, 0.0f));
    assert(player.hearts == 2 && player.lives == 3);
    assert(!player_update_health(&player, true, false, 0.0f, 0.0f));
    assert(player.hearts == 2 && player.lives == 3);

    player.invulnerable_timer = 0.0f;
    assert(!player_update_health(&player, true, false, 0.0f, 0.0f));
    assert(player.hearts == 1 && player.lives == 3);
}

/* The last heart respawns Lee without losing the items or bubbles he earned. */
static void test_last_heart(void)
{
    player_t player;
    player_init(&player, 40.0f, 60.0f);
    player.hearts = 1;
    player.has_towel = true;
    player.bubbles = 12;
    player.vy = 200.0f;

    assert(!player_update_health(&player, true, false, 8.0f, 16.0f));
    assert(player.hearts == 3 && player.lives == 2);
    assert(player.x == 8.0f && player.y == 16.0f && player.vy == 0.0f);
    assert(player.has_towel && player.bubbles == 12);
}

/* A fall and a hit in the same frame cost one life, not two. */
static void test_fall_and_game_over(void)
{
    player_t player;
    player_init(&player, 40.0f, 60.0f);
    player.hearts = 1;
    player.lives = 2;

    assert(!player_update_health(&player, true, true, 8.0f, 16.0f));
    assert(player.hearts == 3 && player.lives == 1);
    assert(player.x == 8.0f && player.y == 16.0f);

    player.y = 120.0f;
    assert(player_update_health(&player, false, true, 8.0f, 16.0f));
    assert(player.lives == 0 && player.y == 120.0f);
}

/* Run the health checks without opening the game window. */
int main(void)
{
    test_damage_cooldown();
    test_last_heart();
    test_fall_and_game_over();
    return 0;
}
