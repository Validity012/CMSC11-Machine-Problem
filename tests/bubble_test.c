#include "bubble.h"

#undef NDEBUG
#include <assert.h>

/* Two nearby bubbles pop once each; a distant bubble stays on the map. */
static void test_collects_all_overlapping_bubbles(void)
{
    player_t player;
    player_init(&player, 0.0f, 0.0f);
    player_add_bubbles(&player, 68);
    Vector2 centers[] = { { 16.0f, 16.0f }, { 160.0f, 16.0f }, { 40.0f, 48.0f } };
    int count = 3;

    bubbles_collect(centers, &count, &player);
    assert(player.bubbles == 70 && player.lives == 4);
    assert(count == 1 && centers[0].x == 160.0f);

    bubbles_collect(centers, &count, &player);
    assert(player.bubbles == 70 && player.lives == 4);
    assert(count == 1);
}

/* A second group of 70 earns another life, not just the first group. */
static void test_later_1up(void)
{
    player_t player;
    player_init(&player, 0.0f, 0.0f);
    player_add_bubbles(&player, 139);
    assert(player.lives == 4);

    Vector2 centers[] = { { 16.0f, 16.0f } };
    int count = 1;
    bubbles_collect(centers, &count, &player);
    assert(player.bubbles == 140 && player.lives == 5 && count == 0);
}

/* Run the scoring and pickup checks without opening the window. */
int main(void)
{
    test_collects_all_overlapping_bubbles();
    test_later_1up();
    return 0;
}
