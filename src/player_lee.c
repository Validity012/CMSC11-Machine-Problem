#include "player_lee.h"
#include "paths.h"
#include "raylib.h"
#include <math.h>

static Texture2D tex_lee_run;
static Texture2D tex_lee_climb;
static int lee_frame = 0;
static float lee_timer = 0.0f;

void player_lee_init(void) {
    tex_lee_run = LoadTexture(asset_path("sprites/effects/lee_run.png"));

    /* Without a climb sheet, rendering uses the run sheet. */
    const char *climb_path = asset_path("sprites/effects/lee_climb.png");
    tex_lee_climb = FileExists(climb_path) ? LoadTexture(climb_path) : (Texture2D){ 0 };
}

void player_lee_update(const player_t *p, float dt) {
    if (p->climbing) {
        if (fabsf(p->vy) > 5.0f) {
            lee_timer += dt;
            if (lee_timer >= 0.12f) {
                lee_timer = 0.0f;
                lee_frame = (lee_frame + 1) % 4;
            }
        }
        return;
    }

    float speed = fabsf(p->vx);
    if (p->on_ground && speed > 10.0f) {
        float frame_delay = p->running ? 0.06f : 0.10f;
        lee_timer += dt;
        if (lee_timer >= frame_delay) {
            lee_timer = 0.0f;
            lee_frame = (lee_frame + 1) % 11;
        }
    } else if (!p->on_ground) {
        lee_frame = 5;
    } else {
        lee_frame = 0;
        lee_timer = 0.0f;
    }
}

void player_lee_render(const player_t *p) {
    if (p->invulnerable_timer > 0.0f && ((int)(p->invulnerable_timer * 16.0f) % 2 == 0)) {
        return;
    }

    Texture2D active_tex = (p->climbing && tex_lee_climb.id > 0) ? tex_lee_climb : tex_lee_run;
    int total_frames     = (p->climbing && tex_lee_climb.id > 0) ? 4 : 11;

    if (active_tex.id > 0) {
        float frame_w = (float)active_tex.width / (float)total_frames;
        float frame_h = (float)active_tex.height;
        int frame_idx = lee_frame % total_frames;

        Rectangle src = {
            frame_idx * frame_w,
            0.0f,
            frame_w * (float)p->facing,
            frame_h
        };

        float draw_w = (float)PLAYER_WIDTH * 1.4f;
        float draw_h = (float)PLAYER_HEIGHT * 1.15f;
        Rectangle dst = {
            p->x - (draw_w - PLAYER_WIDTH) * 0.5f,
            p->y - (draw_h - PLAYER_HEIGHT),
            draw_w,
            draw_h
        };

        DrawTexturePro(active_tex, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else {
        DrawRectangle((int)p->x, (int)p->y, PLAYER_WIDTH, PLAYER_HEIGHT, MAROON);
    }
}

void player_lee_cleanup(void) {
    UnloadTexture(tex_lee_run);
    if (tex_lee_climb.id > 0) UnloadTexture(tex_lee_climb);
}
