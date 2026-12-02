#ifndef LIBRARY_PILLARS_H
#define LIBRARY_PILLARS_H

#include "raylib.h"
#include <stdbool.h>
#include "player.h"

#define MAX_LIBRARY_PILLARS 16

void library_pillars_update(player_t *player, float dt, int *tiles_out, int map_width, int map_height);
void library_pillars_init(void);
void library_pillars_clear(void);
void library_pillars_reset(int *tiles_out, int map_width, int map_height);
void library_pillar_spawn(int col, int row, int fall_dir);
void library_pillars_render(void);
void library_pillars_cleanup(void);

#endif
