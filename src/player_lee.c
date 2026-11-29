#include "player_lee.h"
#include "raylib.h"
#include <math.h>

static Texture2D tex_lee_run;
static int lee_frame = 0;
static float lee_timer = 0.0f;

void player_lee_init(void) {
    tex_lee_run = LoadTexture(ASSETS_PATH "sprites/effects/lee_run.png");
}

void player_lee_update(const player_t *p, float dt) {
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

    if (tex_lee_run.id > 0) {
        float frame_w = (float)tex_lee_run.width / 11.0f;
        float frame_h = (float)tex_lee_run.height;

        Rectangle src = {
            lee_frame * frame_w,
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

        DrawTexturePro(tex_lee_run, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else {
        DrawRectangle((int)p->x, (int)p->y, PLAYER_WIDTH, PLAYER_HEIGHT, MAROON);
    }
}

void player_lee_cleanup(void) {
    UnloadTexture(tex_lee_run);
}
