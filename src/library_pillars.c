#include "library_pillars.h"
#include "stage1_library.h"
#include <math.h>
#include <stddef.h>

#define TOPPLE_FRAMES       8       // 8 horizontal frames in pillar_topple.png
#define TOPPLE_DURATION     0.75f   // Duration to play frames 0..7 AND tip 0 -> 90 deg
#define PILLAR_FALL_GRAVITY 950.0f  // Downward acceleration into Chunk 3 pit after frame 8
#define PILLAR_PIT_DRIFT_X  65.0f   // Slight forward arc into the pit (matches dotted orange curve)

typedef enum {
    PILLAR_IDLE = 0,
    PILLAR_TOPPLE_SIDE, // Frames 0..7 + rotates 0 -> 90 deg to the right; still solid!
    PILLAR_FALLING_PIT, // Chunk 3: reached frame 8 (90 deg), now arcs/drops into the pit
    PILLAR_FALLEN_FLOOR // Chunk 4: reached frame 8 (90 deg), lands flat on the floor
} PillarState;

typedef struct {
    bool active;
    int col;
    int row;
    int fall_dir;           // +1 = topples right
    PillarState state;
    float timer;
    int anim_frame;
    float angle;            // 0.0f upright -> 90.0f flat right
    float fall_offset_x;    // Slight forward drift as it arcs into Chunk 3 pit
    float fall_offset_y;    // Downward drop into Chunk 3 pit
    float fall_vel_y;
    bool collision_set;
    bool bridge_set;
} TopplePillar;

static Texture2D tex_pillar;
static Texture2D tex_pillar_topple;
static TopplePillar pillars[MAX_LIBRARY_PILLARS];

static void set_pillar_grid_collision(int *tiles_out, int map_w, int map_h, int col, int row, int value) {
    if (tiles_out == NULL) return;
    if (col >= 0 && col < map_w && row >= 0 && row < map_h) {
        tiles_out[row * map_w + col] = value;
    }
}

/* Check if there is solid floor at the base/landing zone (Chunk 4)
   or an open pit to the right (Chunk 3). */
static bool has_landing_floor(const int *tiles_out, int map_w, int map_h, int col, int row, int fall_dir) {
    if (tiles_out == NULL) return false;
    int floor_row = row + 3; // Row directly beneath the pillar's bottom base
    if (floor_row >= map_h) return false;

    // Check the 2 tiles to the side where the toppled pillar lands (col+1, col+2)
    for (int dc = 1; dc <= 2; dc++) {
        int c = col + dc * fall_dir;
        if (c >= 0 && c < map_w && tiles_out[floor_row * map_w + c] == TILE_SOLID) {
            return true;
        }
    }
    return false;
}

void library_pillars_init(void) {
    tex_pillar = LoadTexture(ASSETS_PATH "sprites/block/pillar.png");
    if (FileExists(ASSETS_PATH "sprites/effects/pillar_topple.png")) {
        tex_pillar_topple = LoadTexture(ASSETS_PATH "sprites/effects/pillar_topple.png");
    } else {
        tex_pillar_topple = LoadTexture(ASSETS_PATH "sprites/block/pillar_topple.png");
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

        // Clear any fallen horizontal bridge tiles from Chunk 4
        if (p->bridge_set) {
            for (int dc = 0; dc < 3; dc++) {
                set_pillar_grid_collision(tiles_out, map_width, map_height,
                                          p->col + dc * p->fall_dir, p->row + 2, TILE_EMPTY);
            }
            p->bridge_set = false;
        }

        // Restore upright 3-tile solid column at spawn
        for (int h = 0; h < 3; h++) {
            set_pillar_grid_collision(tiles_out, map_width, map_height, p->col, p->row + h, TILE_SOLID);
        }

        p->state         = PILLAR_IDLE;
        p->timer         = 0.0f;
        p->anim_frame    = 0;
        p->angle         = 0.0f;
        p->fall_offset_x = 0.0f;
        p->fall_offset_y = 0.0f;
        p->fall_vel_y    = 0.0f;
        p->collision_set = true;
    }
}

void library_pillar_spawn(int col, int row, int fall_dir) {
    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        if (!pillars[i].active) {
            pillars[i].active        = true;
            pillars[i].col           = col;
            pillars[i].row           = row;
            pillars[i].fall_dir      = (fall_dir < 0) ? -1 : 1;
            pillars[i].state         = PILLAR_IDLE;
            pillars[i].timer         = 0.0f;
            pillars[i].anim_frame    = 0;
            pillars[i].angle         = 0.0f;
            pillars[i].fall_offset_x = 0.0f;
            pillars[i].fall_offset_y = 0.0f;
            pillars[i].fall_vel_y    = 0.0f;
            pillars[i].collision_set = false;
            pillars[i].bridge_set    = false;
            return;
        }
    }
}

void library_pillars_update(player_t *player, float dt, int *tiles_out, int map_width, int map_height) {
    float pit_limit = (float)(map_height * TILE_SIZE) + (float)TILE_SIZE * 4.0f;

    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        TopplePillar *p = &pillars[i];
        if (!p->active) continue;

        if (!p->collision_set) {
            for (int h = 0; h < 3; h++) {
                set_pillar_grid_collision(tiles_out, map_width, map_height, p->col, p->row + h, TILE_SOLID);
            }
            p->collision_set = true;
        }

        float top_y  = (float)(p->row * TILE_SIZE);
        float left_x = (float)(p->col * TILE_SIZE);

        switch (p->state) {
            case PILLAR_IDLE: {
                // Trigger as soon as Lee's feet touch or stand on the top edge of this pillar
                if (player != NULL && player->vy >= 0.0f) {
                    float lee_bottom = player->y + PLAYER_HEIGHT;
                    float lee_left   = player->x;
                    float lee_right  = player->x + PLAYER_WIDTH;

                    bool on_top_y  = (lee_bottom >= top_y - 4.0f) && (lee_bottom <= top_y + 8.0f);
                    bool overlap_x = (lee_right > left_x + 2.0f) && (lee_left < left_x + (float)TILE_SIZE - 2.0f);

                    if (on_top_y && overlap_x) {
                        p->state      = PILLAR_TOPPLE_SIDE;
                        p->timer      = 0.0f;
                        p->anim_frame = 0;
                    }
                }
                break;
            }

            case PILLAR_TOPPLE_SIDE: {
                // Simultaneously advance frames 0..7 AND rotate sideways 0 -> 90 deg.
                // Upright TILE_SOLID stays active until frame 8 so Lee can stand & jump off.
                p->timer += dt;
                float progress = p->timer / TOPPLE_DURATION;
                if (progress > 1.0f) progress = 1.0f;

                int frame = (int)(progress * TOPPLE_FRAMES);
                if (frame >= TOPPLE_FRAMES) frame = TOPPLE_FRAMES - 1;
                p->anim_frame = frame;

                // Ease-in sideways rotation (starts slow so Lee can jump, accelerates to 90 deg at frame 8)
                p->angle = 90.0f * (progress * progress);

                if (p->timer >= TOPPLE_DURATION) {
                    p->anim_frame = TOPPLE_FRAMES - 1;
                    p->angle      = 90.0f;

                    // Remove upright column collision once it hits frame 8
                    for (int h = 0; h < 3; h++) {
                        set_pillar_grid_collision(tiles_out, map_width, map_height, p->col, p->row + h, TILE_EMPTY);
                    }

                    if (has_landing_floor(tiles_out, map_width, map_height, p->col, p->row, p->fall_dir)) {
                        // Chunk 4: lands flat on the floor beside it and becomes walkable
                        p->state = PILLAR_FALLEN_FLOOR;
                        for (int dc = 0; dc < 3; dc++) {
                            int target_c = p->col + dc * p->fall_dir;
                            if (target_c >= 0 && target_c < map_width &&
                                tiles_out[(p->row + 2) * map_width + target_c] == TILE_EMPTY) {
                                set_pillar_grid_collision(tiles_out, map_width, map_height,
                                                          target_c, p->row + 2, TILE_SOLID);
                            }
                        }
                        p->bridge_set = true;
                    } else {
                        // Chunk 3: reached frame 8 over a pit -> arc/drop down into the pit
                        p->state      = PILLAR_FALLING_PIT;
                        p->fall_vel_y = 140.0f;
                    }
                }
                break;
            }

            case PILLAR_FALLING_PIT: {
                p->fall_vel_y    += PILLAR_FALL_GRAVITY * dt;
                p->fall_offset_y += p->fall_vel_y * dt;
                p->fall_offset_x += (PILLAR_PIT_DRIFT_X * (float)p->fall_dir) * dt;

                if (top_y + p->fall_offset_y > pit_limit) {
                    p->fall_offset_y = pit_limit - top_y;
                    p->fall_vel_y    = 0.0f;
                }
                break;
            }

            case PILLAR_FALLEN_FLOOR:
                // Resting flat at 90 degrees on the Chunk 4 floor
                break;
        }
    }
}

void library_pillars_render(void) {
    float pil_w = (float)TILE_SIZE * 1.15f;
    float pil_h = (float)TILE_SIZE * 3.0f;

    for (int i = 0; i < MAX_LIBRARY_PILLARS; i++) {
        TopplePillar *p = &pillars[i];
        if (!p->active) continue;

        float base_x = (float)(p->col * TILE_SIZE) - (pil_w - TILE_SIZE) * 0.5f + p->fall_offset_x;
        float base_y = (float)(p->row * TILE_SIZE) + p->fall_offset_y;

        // Pivot around bottom-right base corner when toppling right (bottom-left if left)
        Vector2 origin = (p->fall_dir >= 0)
            ? (Vector2){ pil_w, pil_h }
            : (Vector2){ 0.0f, pil_h };

        Rectangle dst = {
            base_x + origin.x,
            base_y + origin.y,
            pil_w,
            pil_h
        };

        float render_angle = p->angle * (float)p->fall_dir;

        if (p->state != PILLAR_IDLE && tex_pillar_topple.id > 0) {
            float frame_w = (float)tex_pillar_topple.width / (float)TOPPLE_FRAMES;
            Rectangle src = {
                p->anim_frame * frame_w,
                0.0f,
                frame_w,
                (float)tex_pillar_topple.height
            };
            DrawTexturePro(tex_pillar_topple, src, dst, origin, render_angle, WHITE);
        } else if (tex_pillar.id > 0) {
            Rectangle src = { 0.0f, 0.0f, (float)tex_pillar.width, (float)tex_pillar.height };
            DrawTexturePro(tex_pillar, src, dst, origin, render_angle, WHITE);
        } else {
            DrawRectanglePro(dst, origin, render_angle, BEIGE);
        }
    }
}

void library_pillars_cleanup(void) {
    UnloadTexture(tex_pillar);
    UnloadTexture(tex_pillar_topple);
}
