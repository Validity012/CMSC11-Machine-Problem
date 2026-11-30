#include "player.h"

#undef NDEBUG
#include <assert.h>
#include <math.h>

/* Compare real falling frames before pickup, while gliding, and after release. */
static void test_towel_unlocks_glide(void)
{
    const int tiles[4 * 4] = { 0 };
    player_input_t input = { .jump_held = true };
    player_t player;
    player_init(&player, 32.0f, 0.0f);
    player.vy = 240.0f;

    player_try_pick_up_towel(&player, 96.0f, 32.0f);
    player_update(&player, &input, tiles, 4, 4, 0.05f);
    assert(!player.has_towel && !player.gliding && player.y > 10.0f);

    player_try_pick_up_towel(&player, 32.0f, 32.0f);
    float before_glide = player.y;
    player_update(&player, &input, tiles, 4, 4, 0.05f);
    assert(player.has_towel && player.gliding);
    assert(fabsf(player.y - before_glide - 4.0f) < 0.01f);

    input.jump_held = false;
    float before_release = player.y;
    player_update(&player, &input, tiles, 4, 4, 0.05f);
    assert(!player.gliding && player.y - before_release > 4.0f);
}

/* Run the towel check without opening the game window. */
int main(void)
{
    test_towel_unlocks_glide();
    return 0;
}
