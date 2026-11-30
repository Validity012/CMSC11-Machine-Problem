#include "bubble.h"

#define BUBBLE_SIZE 24.0f

/* Use the same box for the sprite and for picking up the bubble. */
static Rectangle bubble_bounds(Vector2 center)
{
    const float half = BUBBLE_SIZE * 0.5f;
    return (Rectangle){ center.x - half, center.y - half, BUBBLE_SIZE, BUBBLE_SIZE };
}

/* Pop touched bubbles and remove them so Lee cannot collect them twice. */
void bubbles_collect(Vector2 *centers, int *count, player_t *player)
{
    Rectangle lee = { player->x, player->y, PLAYER_WIDTH, PLAYER_HEIGHT };
    int remaining = *count;

    for (int i = 0; i < remaining;) {
        if (CheckCollisionRecs(lee, bubble_bounds(centers[i]))) {
            remaining--;
            if (i != remaining) {
                centers[i] = centers[remaining];
            }
        } else {
            i++;
        }
    }

    if (remaining < *count) {
        player_add_bubbles(player, *count - remaining);
        *count = remaining;
    }
}

/* Draw the existing bubble sprite on each uncollected tile. */
void bubbles_draw(Texture2D texture, const Vector2 *centers, int count)
{
    if (texture.id == 0) {
        return;
    }

    Rectangle source = { 0.0f, 0.0f, (float)texture.width, (float)texture.height };
    for (int i = 0; i < count; i++) {
        DrawTexturePro(texture, source, bubble_bounds(centers[i]),
                       (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
    }
}