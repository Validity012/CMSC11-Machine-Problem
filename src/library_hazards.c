#include "library_hazards.h"
#include "paths.h"
#include "stage1_library.h" // For TILE_SIZE, PLAYER_HEIGHT
#include <math.h>

#define BOOK_GRAVITY_MIN    320.0f  // Slow floaty drop
#define BOOK_GRAVITY_MAX    1450.0f // Fast heavy drop
#define BALL_GRAVITY        900.0f
#define BALL_ROLL_SPEED     220.0f
#define TRIGGER_RANGE_X     (TILE_SIZE * 4.5f)
#define MAX_LIBRARY_FANS    16
#define CFAN_SPIN_SPEED     180.0f  // Degrees per second (2x speed, full 360 spin every 2.0s)
#define WIND_FRAMES         4       // 4-frame horizontal sprite sheet in wind.png
#define WIND_REACH_TILES    4.0f    // How far the wind stream extends from each fan
#define WIND_FORCE          480.0f  // Player acceleration while inside a wind stream

typedef struct {
    bool active;
    Vector2 spawn_pos;
    Vector2 pos;
    float vel_y;
    float gravity;
    float timer;
    float interval;
    float rotation;
    bool falling;
} FallingBook;

typedef struct {
    bool active;
    BallMode mode;
    Vector2 spawn_pos;
    Vector2 pos;
    Vector2 vel;
    float radius;
    float rotation;
    bool triggered;
    float reset_timer;
} HazardBall;

typedef struct {
    Vector2 pos;
    float angle; // Continuous 0..360 degree rotation
} CeilingFan;

static Texture2D tex_book;
static Texture2D tex_ball;
static Texture2D tex_fan;
static Texture2D tex_ceiling_fan;
static Texture2D tex_wind;

static FallingBook books[MAX_FALLING_BOOKS];
static HazardBall  balls[MAX_HAZARD_BALLS];
static Vector2     fans[MAX_LIBRARY_FANS];
static int         fan_count = 0;
static CeilingFan  ceiling_fans[MAX_LIBRARY_FANS];
static int         ceiling_fan_count = 0;

static int wind_frame = 0;
static float wind_timer = 0.0f;

static float random_book_gravity(void) {
    if (GetRandomValue(0, 1) == 0) {
        return (float)GetRandomValue(300, 480);   // Slow
    }
    return (float)GetRandomValue(1150, 1550);     // Really fast
}

void library_hazards_init(void) {
    tex_book        = LoadTexture(asset_path("sprites/block/book.png"));
    tex_ball        = LoadTexture(asset_path("sprites/block/ball.png"));
    tex_fan         = LoadTexture(asset_path("sprites/block/fan.png"));
    tex_ceiling_fan = LoadTexture(asset_path("sprites/block/ceiling_fan.png"));
    tex_wind        = LoadTexture(asset_path("sprites/effects/wind.png"));
    library_hazards_clear();
}

void library_hazards_clear(void) {
    for (int i = 0; i < MAX_FALLING_BOOKS; i++) books[i].active = false;
    for (int i = 0; i < MAX_HAZARD_BALLS; i++)  balls[i].active = false;
    fan_count = 0;
    ceiling_fan_count = 0;
    wind_frame = 0;
    wind_timer = 0.0f;
}

void hazard_spawn_fan(int col, int row) {
    if (fan_count < MAX_LIBRARY_FANS) {
        fans[fan_count++] = (Vector2){ (float)(col * TILE_SIZE), (float)(row * TILE_SIZE) };
    }
}

void hazard_spawn_ceiling_fan(int col, int row) {
    if (ceiling_fan_count < MAX_LIBRARY_FANS) {
        CeilingFan *cf = &ceiling_fans[ceiling_fan_count++];
        cf->pos   = (Vector2){ (float)(col * TILE_SIZE), (float)(row * TILE_SIZE) };
        cf->angle = 0.0f;
    }
}

void hazard_spawn_book(int col, int row, float delay_offset) {
    (void)delay_offset;
    for (int i = 0; i < MAX_FALLING_BOOKS; i++) {
        if (!books[i].active) {
            books[i].active    = true;
            books[i].spawn_pos = (Vector2){ col * TILE_SIZE + TILE_SIZE * 0.5f, row * TILE_SIZE + TILE_SIZE * 0.5f };
            books[i].pos       = books[i].spawn_pos;
            books[i].vel_y     = 0.0f;
            books[i].gravity   = random_book_gravity();
            books[i].timer     = (float)GetRandomValue(0, 200) / 100.0f;
            books[i].interval  = (float)GetRandomValue(160, 320) / 100.0f;
            books[i].rotation  = 0.0f;
            books[i].falling   = false;
            return;
        }
    }
}

void hazard_spawn_ball(int col, int row, BallMode mode, float dir_x) {
    for (int i = 0; i < MAX_HAZARD_BALLS; i++) {
        if (!balls[i].active) {
            balls[i].active      = true;
            balls[i].mode        = mode;
            balls[i].spawn_pos   = (Vector2){ col * TILE_SIZE + TILE_SIZE * 0.5f, row * TILE_SIZE + TILE_SIZE * 0.5f };
            balls[i].pos         = balls[i].spawn_pos;
            balls[i].vel         = (Vector2){ (mode == BALL_MODE_ROLLING) ? (dir_x * BALL_ROLL_SPEED) : 0.0f, 0.0f };
            balls[i].radius      = (mode == BALL_MODE_FALLING) ? (TILE_SIZE * 0.65f) : (TILE_SIZE * 0.45f);
            balls[i].rotation    = 0.0f;
            balls[i].triggered   = false;
            balls[i].reset_timer = 0.0f;
            return;
        }
    }
}

/* Return the combined wind acceleration at the player's center. */
Vector2 library_hazards_wind_force(Vector2 player_center) {
    Vector2 force = { 0.0f, 0.0f };
    float fan_w  = (float)TILE_SIZE * 1.25f;
    float wind_w = (float)TILE_SIZE * WIND_REACH_TILES;
    float wind_h = (float)TILE_SIZE * 1.15f;

    for (int i = 0; i < fan_count; i++) {
        Vector2 fp = fans[i];
        float left = fp.x + fan_w * 0.85f;
        float top  = fp.y + ((float)PLAYER_HEIGHT - wind_h) * 0.35f;
        if (player_center.x >= left && player_center.x <= left + wind_w &&
            player_center.y >= top && player_center.y <= top + wind_h) {
            force.x += WIND_FORCE;
        }
    }

    float cwind_w = (float)TILE_SIZE * WIND_REACH_TILES;
    float cwind_h = (float)TILE_SIZE * 1.1f;
    for (int i = 0; i < ceiling_fan_count; i++) {
        CeilingFan *cf = &ceiling_fans[i];
        float center_x = cf->pos.x + (float)TILE_SIZE * 0.5f;
        float center_y = cf->pos.y + (float)TILE_SIZE * 0.5f;
        float radians = cf->angle * DEG2RAD;
        float dx = player_center.x - center_x;
        float dy = player_center.y - center_y;
        float local_x = dx * cosf(radians) + dy * sinf(radians);
        float local_y = -dx * sinf(radians) + dy * cosf(radians);
        if (local_x >= 0.0f && local_x <= cwind_w &&
            fabsf(local_y) <= cwind_h * 0.5f) {
            force.x += cosf(radians) * WIND_FORCE;
            force.y += sinf(radians) * WIND_FORCE;
        }
    }

    float length = sqrtf(force.x * force.x + force.y * force.y);
    if (length > WIND_FORCE) {
        force.x = force.x / length * WIND_FORCE;
        force.y = force.y / length * WIND_FORCE;
    }
    return force;
}

void library_hazards_update(Vector2 player_pos, float dt) {
    // Animate wind (cycles through the 4 frames of wind.png)
    wind_timer += dt;
    if (wind_timer >= 0.10f) {
        wind_timer = 0.0f;
        wind_frame = (wind_frame + 1) % WIND_FRAMES;
    }

    // 0. Update Rotating Ceiling Fans (continuous 360-degree spin at 2x speed)
    for (int i = 0; i < ceiling_fan_count; i++) {
        CeilingFan *cf = &ceiling_fans[i];
        cf->angle += CFAN_SPIN_SPEED * dt;
        if (cf->angle >= 360.0f) {
            cf->angle -= 360.0f;
        }
    }

    // Full 32-row map height so lower-floor hazards don't vanish early
    float floor_limit = (float)(32 * TILE_SIZE);

    // 1. Update Falling Books
    for (int i = 0; i < MAX_FALLING_BOOKS; i++) {
        FallingBook *b = &books[i];
        if (!b->active) continue;

        if (!b->falling) {
            b->timer += dt;
            if (b->timer >= b->interval - 0.4f) {
                b->rotation = sinf(b->timer * 45.0f) * 12.0f;
            }
            if (b->timer >= b->interval) {
                b->falling  = true;
                b->timer    = 0.0f;
                b->vel_y    = (b->gravity > 900.0f) ? 140.0f : 25.0f;
                b->rotation = 0.0f;
            }
        } else {
            b->vel_y    += b->gravity * dt;
            b->pos.y    += b->vel_y * dt;
            b->rotation += ((b->gravity > 900.0f) ? 320.0f : 120.0f) * dt;

            if (b->pos.y > floor_limit) {
                b->falling  = false;
                b->pos      = b->spawn_pos;
                b->vel_y    = 0.0f;
                b->gravity  = random_book_gravity();
                b->rotation = 0.0f;
                b->timer    = 0.0f;
                b->interval = (float)GetRandomValue(160, 320) / 100.0f;
            }
        }
    }

    // 2. Update Falling Boulders & Rolling Balls
    for (int i = 0; i < MAX_HAZARD_BALLS; i++) {
        HazardBall *ball = &balls[i];
        if (!ball->active) continue;

        if (!ball->triggered) {
            if (fabsf(player_pos.x - ball->pos.x) <= TRIGGER_RANGE_X) {
                ball->triggered = true;
            }
            continue;
        }

        if (ball->mode == BALL_MODE_FALLING) {
            ball->vel.y += BALL_GRAVITY * dt;
            ball->pos.y += ball->vel.y * dt;
        } else if (ball->mode == BALL_MODE_ROLLING) {
            ball->pos.x    += ball->vel.x * dt;
            ball->rotation += (ball->vel.x / ball->radius) * RAD2DEG * dt;
        }

        ball->reset_timer += dt;
        if (ball->pos.y > floor_limit + TILE_SIZE || ball->reset_timer > 4.0f) {
            ball->pos         = ball->spawn_pos;
            ball->vel.y       = 0.0f;
            ball->rotation    = 0.0f;
            ball->triggered   = false;
            ball->reset_timer = 0.0f;
        }
    }
}

void library_hazards_render(void) {
    // Current frame slice from the 4-frame horizontal wind.png sheet
    Rectangle wind_src = { 0 };
    if (tex_wind.id > 0) {
        float frame_w = (float)tex_wind.width / (float)WIND_FRAMES;
        wind_src = (Rectangle){
            wind_frame * frame_w,
            0.0f,
            frame_w,
            (float)tex_wind.height
        };
    }

    // 0a. Render Stand Fans + horizontal wind stream blowing right
    float fan_h = (float)PLAYER_HEIGHT;
    float fan_w = (float)TILE_SIZE * 1.25f;
    float wind_w = (float)TILE_SIZE * WIND_REACH_TILES;
    float wind_h = (float)TILE_SIZE * 1.15f;

    for (int i = 0; i < fan_count; i++) {
        Vector2 fp = fans[i];
        if (tex_fan.id > 0) {
            Rectangle fan_src = { 0, 0, (float)tex_fan.width, (float)tex_fan.height };
            Rectangle fan_dst = { fp.x, fp.y, fan_w, fan_h };
            DrawTexturePro(tex_fan, fan_src, fan_dst, (Vector2){0, 0}, 0.0f, WHITE);
        }
        if (tex_wind.id > 0) {
            Rectangle wind_dst = {
                fp.x + fan_w * 0.85f,
                fp.y + (fan_h - wind_h) * 0.35f,
                wind_w,
                wind_h
            };
            DrawTexturePro(tex_wind, wind_src, wind_dst, (Vector2){0, 0}, 0.0f, Fade(WHITE, 0.85f));
        }
    }

    // 0b. Render Ceiling/Wall Fans + rotating wind stream locked to fan angle
    float scale     = 1.6f;
    float cfan_size = (float)TILE_SIZE * scale;
    Vector2 origin  = { cfan_size * 0.5f, cfan_size * 0.5f };

    float cwind_w = (float)TILE_SIZE * WIND_REACH_TILES;
    float cwind_h = (float)TILE_SIZE * 1.1f;
    // Pivot at the fan center (slightly left of the wind stream's left edge) so it sweeps around the fan
    Vector2 cwind_origin = { -cfan_size * 0.35f, cwind_h * 0.5f };

    for (int i = 0; i < ceiling_fan_count; i++) {
        CeilingFan *cf = &ceiling_fans[i];
        float center_x = cf->pos.x + (float)TILE_SIZE * 0.5f;
        float center_y = cf->pos.y + (float)TILE_SIZE * 0.5f;

        if (tex_wind.id > 0) {
            Rectangle cwind_dst = { center_x, center_y, cwind_w, cwind_h };
            DrawTexturePro(tex_wind, wind_src, cwind_dst, cwind_origin, cf->angle, Fade(WHITE, 0.85f));
        }
        if (tex_ceiling_fan.id > 0) {
            Rectangle cfan_src = { 0, 0, (float)tex_ceiling_fan.width, (float)tex_ceiling_fan.height };
            Rectangle cfan_dst = { center_x, center_y, cfan_size, cfan_size };
            DrawTexturePro(tex_ceiling_fan, cfan_src, cfan_dst, origin, cf->angle, WHITE);
        }
    }

    // 1. Render Books
    float book_size = (float)TILE_SIZE * 0.75f;
    for (int i = 0; i < MAX_FALLING_BOOKS; i++) {
        FallingBook *b = &books[i];
        if (!b->active) continue;

        Rectangle dst = { b->pos.x, b->pos.y, book_size, book_size };
        Vector2 book_origin = { book_size * 0.5f, book_size * 0.5f };

        if (tex_book.id > 0) {
            Rectangle src = { 0, 0, (float)tex_book.width, (float)tex_book.height };
            DrawTexturePro(tex_book, src, dst, book_origin, b->rotation, WHITE);
        } else {
            DrawRectanglePro(dst, book_origin, b->rotation, BROWN);
        }
    }

    // 2. Render Balls / Boulders
    for (int i = 0; i < MAX_HAZARD_BALLS; i++) {
        HazardBall *ball = &balls[i];
        if (!ball->active) continue;

        float diameter = ball->radius * 2.0f;
        Rectangle dst = { ball->pos.x, ball->pos.y, diameter, diameter };
        Vector2 ball_origin = { ball->radius, ball->radius };

        if (tex_ball.id > 0) {
            Rectangle src = { 0, 0, (float)tex_ball.width, (float)tex_ball.height };
            DrawTexturePro(tex_ball, src, dst, ball_origin, ball->rotation, WHITE);
        } else {
            DrawCircleV(ball->pos, ball->radius, DARKBLUE);
        }
    }
}

bool library_hazards_check_player_hit(Rectangle player_hitbox) {
    float book_hit = (float)TILE_SIZE * 0.6f;
    for (int i = 0; i < MAX_FALLING_BOOKS; i++) {
        if (!books[i].active || !books[i].falling) continue;

        Rectangle b_rec = {
            books[i].pos.x - book_hit * 0.5f,
            books[i].pos.y - book_hit * 0.5f,
            book_hit,
            book_hit
        };
        if (CheckCollisionRecs(player_hitbox, b_rec)) return true;
    }

    for (int i = 0; i < MAX_HAZARD_BALLS; i++) {
        if (!balls[i].active) continue;
        if (CheckCollisionCircleRec(balls[i].pos, balls[i].radius * 0.85f, player_hitbox)) {
            return true;
        }
    }

    return false;
}

void library_hazards_cleanup(void) {
    UnloadTexture(tex_book);
    UnloadTexture(tex_ball);
    UnloadTexture(tex_fan);
    UnloadTexture(tex_ceiling_fan);
    UnloadTexture(tex_wind);
}
