#include "enemy.h"

/* A walker needs an open tile and a solid tile directly below it. */
static bool walker_has_floor(const int *tiles, int cols, int col, int row)
{
    int tile = tiles[row * cols + col];
    return tile != TILE_SOLID && tile != TILE_PIT &&
           tiles[(row + 1) * cols + col] == TILE_SOLID;
}

/* Find a patrol lane that ends at a wall, a map edge, or a drop. */
bool walker_spawn(walker_t *walker, const int *tiles, int cols, int rows,
                  int col, int row)
{
    if (col < 0 || col >= cols || row < 0 || row >= rows - 1 ||
        !walker_has_floor(tiles, cols, col, row)) {
        return false;
    }

    int left = col;
    int right = col;
    while (left > 0 && walker_has_floor(tiles, cols, left - 1, row)) {
        left--;
    }
    while (right < cols - 1 && walker_has_floor(tiles, cols, right + 1, row)) {
        right++;
    }

    walker->x = (float)(col * TILE_SIZE);
    walker->y = (float)(row * TILE_SIZE);
    walker->left = (float)(left * TILE_SIZE);
    walker->right = (float)(right * TILE_SIZE);
    walker->direction = col == right ? -1 : 1;
    walker->alive = true;
    return true;
}

/* Walk along the lane and turn at each end. */
void walker_update(walker_t *walker, float dt)
{
    if (!walker->alive || walker->left == walker->right) {
        return;
    }

    walker->x += walker->direction * WALKER_SPEED * dt;
    if (walker->x >= walker->right) {
        walker->x = walker->right;
        walker->direction = -1;
    } else if (walker->x <= walker->left) {
        walker->x = walker->left;
        walker->direction = 1;
    }
}

/* Use the same one-tile box for collisions and sprite placement. */
Rectangle walker_bounds(const walker_t *walker)
{
    return (Rectangle){ walker->x, walker->y, TILE_SIZE, TILE_SIZE };
}

/* Landing on top defeats the walker. Side and bottom contact hurt Lee. */
walker_contact_t walker_contact(walker_t *walker, player_t *player,
                                float old_x, float old_y)
{
    if (!walker->alive) {
        return WALKER_NO_CONTACT;
    }

    Rectangle enemy = walker_bounds(walker);
    float old_feet = old_y + PLAYER_HEIGHT;
    float feet = player->y + PLAYER_HEIGHT;
    if (!player->climbing && feet > old_feet && old_feet <= enemy.y && feet >= enemy.y) {
        /* Check where Lee was when his feet first crossed the enemy's top. */
        float fraction = (enemy.y - old_feet) / (feet - old_feet);
        float x_at_contact = old_x + (player->x - old_x) * fraction;
        if (x_at_contact + PLAYER_WIDTH > enemy.x &&
            x_at_contact < enemy.x + enemy.width) {
            walker->alive = false;
            player->y = enemy.y - PLAYER_HEIGHT;
            player->gliding = false;
            player_stomp_bounce(player);
            return WALKER_STOMPED;
        }
    }

    Rectangle lee = { player->x, player->y, PLAYER_WIDTH, PLAYER_HEIGHT };
    return CheckCollisionRecs(lee, enemy) ? WALKER_HIT_PLAYER : WALKER_NO_CONTACT;
}