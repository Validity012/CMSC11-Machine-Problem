#include "library_pillars.h"
#include "paths.h"
#include "stage1_library.h"
#include <stddef.h>

typedef struct {
    bool active;
    int col;
    int row;
    bool collision_set;
} StaticPillar;

static Texture2D tex_pillar;
static StaticPillar pillars[MAX_LIBRARY_PILLARS];

static void set_pillar_grid_collision(int *tiles_out, int map_w, int map_h, int col, int row, int value) {
    if (tiles_out == NULL) return;
    if (col >= 0 && col < map_w && row >= 0 && row < map_h) {
        tiles_out[row * map_w + col] = value;
    }
}

void library_pillars_init(void) {
    tex_pillar = LoadTexture(asset_path("sprites/block/pillar.png"));
    library_pillars_clear();
}

void library_pillars_clear(void) {
    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        pillars[i].active = false;
    }
}

void library_pillars_reset(int *tiles_out, int map_width, int map_height) {
    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        StaticPillar *p = &pillars[i];
        if (!p->active) continue;

        for (int h = 0; h < 3; h++) {
            set_pillar_grid_collision(tiles_out, map_width, map_height, p->col, p->row + h, TILE_SOLID);
        }
        p->collision_set = true;
    }
}

void library_pillar_spawn(int col, int row, int fall_dir) {
    (void)fall_dir;
    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        if (!pillars[i].active) {
            pillars[i].active        = true;
            pillars[i].col           = col;
            pillars[i].row           = row;
            pillars[i].collision_set = false;
            return;
        }
    }
}

void library_pillars_update(player_t *player, float dt, int *tiles_out, int map_width, int map_height) {
    (void)player;
    (void)dt;

    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        StaticPillar *p = &pillars[i];
        if (!p->active) continue;

        if (!p->collision_set) {
            for (int h = 0; h < 3; h++) {
                set_pillar_grid_collision(tiles_out, map_width, map_height, p->col, p->row + h, TILE_SOLID);
            }
            p->collision_set = true;
        }
    }
}

void library_pillars_render(void) {
    float pil_w = (float)TILE_SIZE * 1.15f;
    float pil_h = (float)TILE_SIZE * 3.0f;

    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        StaticPillar *p = &pillars[i];
        if (!p->active) continue;

        Rectangle dst = {
            (float)(p->col * TILE_SIZE) - (pil_w - TILE_SIZE) * 0.5f,
            (float)(p->row * TILE_SIZE),
            pil_w,
            pil_h
        };

        if (tex_pillar.id > 0) {
            Rectangle src = { 0.0f, 0.0f, (float)tex_pillar.width, (float)tex_pillar.height };
            DrawTexturePro(tex_pillar, src, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
        } else {
            DrawRectangleRec(dst, BEIGE);
        }
    }
}

void library_pillars_cleanup(void) {
    UnloadTexture(tex_pillar);
}
