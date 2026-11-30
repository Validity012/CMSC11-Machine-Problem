#ifndef BUBBLE_H
#define BUBBLE_H

#include "player.h"
#include "raylib.h"

void bubbles_collect(Vector2 *centers, int *count, player_t *player);
void bubbles_draw(Texture2D texture, const Vector2 *centers, int count);

#endif