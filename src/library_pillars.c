#include "library_pillars.h"
#include "stage1_library.h"
#include <math.h>
#include <stddef.h>

typedef enum {
    PILLAR_STANDING,
    PILLAR_TOPPLING,
    PILLAR_FALLEN
} PillarState;

typedef struct {
    bool active;
    int col;              // Top-left grid column of 'P' in level1.txt
    int row;              // Top grid row of 'P' in level1.txt
    PillarState state;
    float rotation;       // 0.0f (upright) -> 90.0f (flat to the right)
    float angular_vel;    // Degrees per second (accelerates as it tips)
    int anim_frame;       // 0 to 7 (matches the 8 frames in pillar_topple.png)
    bool collision_set;
    bool placed_bridge[3]; // Tracks which of the 3 horizontal tiles we set to TILE_SOLID
} TopplePillar;

static Texture2D tex_pillar_topple;
static bool using_spritesheet = false;
static TopplePillar pillars[MAX_LIBRARY_PILLARS];

static void set_pillar_grid_collision(int *tiles_out, int map_w, int map_h, int col, int row, int value) {
    if (tiles_out == NULL) return;
    if (col >= 0 && col < map_w && row >= 0 && row < map_h) {
        tiles_out[row * map_w + col] = value;
    }
}

static int get_pillar_grid_collision(const int *tiles_out, int map_w, int map_h, int col, int row) {
    if (tiles_out == NULL || col < 0 || col >= map_w || row < 0 || row >= map_h) {
        return TILE_SOLID;
    }
    return tiles_out[row * map_w + col];
}

void library_pillars_init(void) {
    tex_pillar_topple = LoadTexture(ASSETS_PATH "sprites/block/pillar_topple.png");
    if (tex_pillar_topple.id > 0) {
        using_spritesheet = true;
    } else {
        tex_pillar_topple = LoadTexture(ASSETS_PATH "sprites/block/pillar.png");
        using_spritesheet = false;
    }
    library_pillars_clear();
}

void library_pillars_clear(void) {
    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        pillars[i].active = false;
    }
}

void library_pillars_reset(int *tiles_out, int map_width, int map_height) {
    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        TopplePillar *p = &pillars[i];
        if (!p->active) continue;

        // Clear any horizontal bridge tiles this pillar created when fallen
        int base_row = p->row + 2;
        for (int step = 0; step < 3; step++) {
            if (p->placed_bridge[step]) {
                set_pillar_grid_collision(tiles_out, map_width, map_height, p->col + step, base_row, TILE_EMPTY);
                p->placed_bridge[step] = false;
            }
        }

        // Restore standing state and 1x3 upright collision
        p->state       = PILLAR_STANDING;
        p->rotation    = 0.0f;
        p->angular_vel = 0.0f;
        p->anim_frame  = 0;

        for (int h = 0; h < 3; h++) {
            set_pillar_grid_collision(tiles_out, map_width, map_height, p->col, p->row + h, TILE_SOLID);
        }
        p->collision_set = true;
    }
}

void library_pillar_spawn(int col, int row, int fall_dir) {
    (void)fall_dir; // Always falls right
    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        if (!pillars[i].active) {
            pillars[i].active        = true;
            pillars[i].col           = col;
            pillars[i].row           = row;
            pillars[i].state         = PILLAR_STANDING;
            pillars[i].rotation      = 0.0f;
            pillars[i].angular_vel   = 0.0f;
            pillars[i].anim_frame    = 0;
            pillars[i].collision_set = false;
            for (int s = 0; s < 3; s++) pillars[i].placed_bridge[s] = false;
            return;
        }
    }
}

void library_pillars_update(Rectangle player_hitbox, float dt, int *tiles_out, int map_width, int map_height) {
    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        TopplePillar *p = &pillars[i];
        if (!p->active) continue;

        // 1. Register initial 1x3 upright solid collision
        if (!p->collision_set && p->state == PILLAR_STANDING) {
            for (int h = 0; h < 3; h++) {
                set_pillar_grid_collision(tiles_out, map_width, map_height, p->col, p->row + h, TILE_SOLID);
            }
            p->collision_set = true;
        }

        // 2. Trigger immediately when Lee touches or lands next to the standing pillar
        if (p->state == PILLAR_STANDING) {
            Rectangle trigger_box = {
                (float)(p->col * TILE_SIZE) - 10.0f,
                (float)(p->row * TILE_SIZE) - 6.0f,
                (float)TILE_SIZE + 14.0f,
                (float)(TILE_SIZE * 3) + 6.0f
            };

            if (CheckCollisionRecs(player_hitbox, trigger_box)) {
                p->state       = PILLAR_TOPPLING;
                p->rotation    = 2.0f;    // Immediate visual lean on contact
                p->angular_vel = 75.0f;   // Slower initial tip speed so Lee can ride/jump off it
                p->anim_frame  = 1;

                // Clear upright 1x3 collision immediately so Lee can move forward
                for (int h = 0; h < 3; h++) {
                    set_pillar_grid_collision(tiles_out, map_width, map_height, p->col, p->row + h, TILE_EMPTY);
                }
            }
        }
        // 3. Slower, readable 90-degree fall to the right (~0.85 seconds total)
        else if (p->state == PILLAR_TOPPLING) {
            p->angular_vel += 90.0f * dt;
            p->rotation    += p->angular_vel * dt;

            // Sync 8-frame spritesheet directly to rotation angle
            int frame = (int)((p->rotation / 90.0f) * 7.0f);
            if (frame < 0) frame = 0;
            if (frame > 7) frame = 7;
            p->anim_frame = frame;

            // Enable the 3-tile horizontal bridge collision once it is nearly flat (>= 75°)
            if (p->rotation >= 75.0f) {
                int base_row = p->row + 2;
                for (int step = 0; step < 3; step++) {
                    int target_col = p->col + step;
                    if (!p->placed_bridge[step] &&
                        get_pillar_grid_collision(tiles_out, map_width, map_height, target_col, base_row) == TILE_EMPTY) {
                        set_pillar_grid_collision(tiles_out, map_width, map_height, target_col, base_row, TILE_SOLID);
                        p->placed_bridge[step] = true;
                    }
                }
            }

            if (p->rotation >= 90.0f) {
                p->rotation   = 90.0f;
                p->state      = PILLAR_FALLEN;
                p->anim_frame = 7;
            }
        }
    }
}

void library_pillars_render(void) {
    int total_frames = using_spritesheet ? 8 : 1;
    float frame_w = (tex_pillar_topple.id > 0)
        ? (float)tex_pillar_topple.width / (float)total_frames
        : 0.0f;
    float frame_h = (float)tex_pillar_topple.height;

    float pil_w = (float)TILE_SIZE;
    float pil_h = (float)TILE_SIZE * 3.0f;

    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        TopplePillar *p = &pillars[i];
        if (!p->active) continue;

        // Pivot at the bottom-left corner of the pillar's base tile (col, row + 3).
        // Upright (0°): covers [col, col+1] x [row, row+3].
        // Fallen (90° right): covers [col, col+3] x [row+2, row+3] — exact match to the 3 bridge tiles!
        float pivot_x = (float)(p->col * TILE_SIZE);
        float pivot_y = (float)((p->row + 3) * TILE_SIZE);

        Rectangle dst = { pivot_x, pivot_y, pil_w, pil_h };
        Vector2 origin = { 0.0f, pil_h };

        if (tex_pillar_topple.id > 0) {
            int frame = using_spritesheet ? p->anim_frame : 0;
            Rectangle src = { frame * frame_w, 0.0f, frame_w, frame_h };
            DrawTexturePro(tex_pillar_topple, src, dst, origin, p->rotation, WHITE);
        } else {
            DrawRectanglePro(dst, origin, p->rotation, BEIGE);
        }
    }
}

void library_pillars_cleanup(void) {
    UnloadTexture(tex_pillar_topple);
}
