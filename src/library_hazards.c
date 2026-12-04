#include "library_hazards.h"
#include "stage1_library.h" // For TILE_SIZE, PLAYER_HEIGHT
#include <math.h>

#define BOOK_GRAVITY_MIN    320.0f  // Slow floaty drop
#define BOOK_GRAVITY_MAX    1450.0f // Fast heavy drop
#define BALL_GRAVITY        900.0f
#define BALL_ROLL_SPEED     220.0f
#define TRIGGER_RANGE_X     (TILE_SIZE * 4.5f)
#define MAX_LIBRARY_FANS    16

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

static Texture2D tex_book;
static Texture2D tex_ball;
static Texture2D tex_fan;
static Texture2D tex_ceiling_fan;
static Texture2D tex_wind;

static FallingBook books[MAX_FALLING_BOOKS];
static HazardBall  balls[MAX_HAZARD_BALLS];
static Vector2     fans[MAX_LIBRARY_FANS];
static int         fan_count = 0;
static Vector2     ceiling_fans[MAX_LIBRARY_FANS];
static int         ceiling_fan_count = 0;

static int wind_frame = 0;
static float wind_timer = 0.0f;

static float random_book_gravity(void) {
    // 50/50 split between slow books and fast books, with slight variation
    if (GetRandomValue(0, 1) == 0) {
        return (float)GetRandomValue(300, 480);   // Slow
    }
    return (float)GetRandomValue(1150, 1550);     // Really fast
}

void library_hazards_init(void) {
    tex_book        = LoadTexture(ASSETS_PATH "sprites/block/book.png");
    tex_ball        = LoadTexture(ASSETS_PATH "sprites/block/ball.png");
    tex_fan         = LoadTexture(ASSETS_PATH "sprites/block/fan.png");
    tex_ceiling_fan = LoadTexture(ASSETS_PATH "sprites/block/ceiling_fan.png");
    tex_wind        = LoadTexture(ASSETS_PATH "sprites/block/wind_2.png");
    library_hazards_clear();
}

void library_hazards_clear(void) {
    for (int i = 0; i < MAX_FALLING_BOOKS; i++) books[i].active = false;
    for (int i = 0; i < MAX_HAZARD_BALLS; i++)  balls[i].active = false;
    fan_count = 0;
    ceiling_fan_count = 0;
}

void hazard_spawn_fan(int col, int row) {
    if (fan_count < MAX_LIBRARY_FANS) {
        fans[fan_count++] = (Vector2){ (float)(col * TILE_SIZE), (float)(row * TILE_SIZE) };
    }
}

void hazard_spawn_ceiling_fan(int col, int row) {
    if (ceiling_fan_count < MAX_LIBRARY_FANS) {
        ceiling_fans[ceiling_fan_count++] = (Vector2){ (float)(col * TILE_SIZE), (float)(row * TILE_SIZE) };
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

void library_hazards_update(Vector2 player_pos, float dt) {
    // Animate wind
    wind_timer += dt;
    if (wind_timer >= 0.10f) {
        wind_timer = 0.0f;
        wind_frame = (wind_frame + 1) % 4;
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
    // 0a. Render Stand Fan blockings (wind effect on hold)
    float fan_h = (float)PLAYER_HEIGHT;
    float fan_w = (float)TILE_SIZE * 1.25f;
    for (int i = 0; i < fan_count; i++) {
        Vector2 fp = fans[i];
        if (tex_fan.id > 0) {
            Rectangle fan_src = { 0, 0, (float)tex_fan.width, (float)tex_fan.height };
            Rectangle fan_dst = { fp.x, fp.y, fan_w, fan_h };
            DrawTexturePro(tex_fan, fan_src, fan_dst, (Vector2){0, 0}, 0.0f, WHITE);
        }
    }

    // 0b. Render Ceiling/Wall Fan blockings (scaled larger visually, centered on the 36x36 tile)
    float scale = 1.6f; // Adjust this multiplier (e.g., 1.4f, 1.6f, 2.0f) to taste
    float cfan_size = (float)TILE_SIZE * scale;
    float offset    = (cfan_size - (float)TILE_SIZE) * 0.5f;

    for (int i = 0; i < ceiling_fan_count; i++) {
        Vector2 cfp = ceiling_fans[i];
        if (tex_ceiling_fan.id > 0) {
            Rectangle cfan_src = { 0, 0, (float)tex_ceiling_fan.width, (float)tex_ceiling_fan.height };
            Rectangle cfan_dst = { cfp.x - offset, cfp.y - offset, cfan_size, cfan_size };
            DrawTexturePro(tex_ceiling_fan, cfan_src, cfan_dst, (Vector2){0, 0}, 0.0f, WHITE);
        }
    }

    // 1. Render Books
    float book_size = (float)TILE_SIZE * 0.75f;
    for (int i = 0; i < MAX_FALLING_BOOKS; i++) {
        FallingBook *b = &books[i];
        if (!b->active) continue;

        Rectangle dst = { b->pos.x, b->pos.y, book_size, book_size };
        Vector2 origin = { book_size * 0.5f, book_size * 0.5f };

        if (tex_book.id > 0) {
            Rectangle src = { 0, 0, (float)tex_book.width, (float)tex_book.height };
            DrawTexturePro(tex_book, src, dst, origin, b->rotation, WHITE);
        } else {
            DrawRectanglePro(dst, origin, b->rotation, BROWN);
        }
    }

    // 2. Render Balls / Boulders
    for (int i = 0; i < MAX_HAZARD_BALLS; i++) {
        HazardBall *ball = &balls[i];
        if (!ball->active) continue;

        float diameter = ball->radius * 2.0f;
        Rectangle dst = { ball->pos.x, ball->pos.y, diameter, diameter };
        Vector2 origin = { ball->radius, ball->radius };

        if (tex_ball.id > 0) {
            Rectangle src = { 0, 0, (float)tex_ball.width, (float)tex_ball.height };
            DrawTexturePro(tex_ball, src, dst, origin, ball->rotation, WHITE);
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
