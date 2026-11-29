#include "library_hazards.h"
#include "stage1_library.h" // For TILE_SIZE, CHUNK1_ROWS
#include <math.h>

#define BOOK_GRAVITY        650.0f
#define BALL_GRAVITY        900.0f
#define BALL_ROLL_SPEED     220.0f
#define TRIGGER_RANGE_X     (TILE_SIZE * 4.5f)

typedef struct {
    bool active;
    Vector2 spawn_pos;
    Vector2 pos;
    float vel_y;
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

static FallingBook books[MAX_FALLING_BOOKS];
static HazardBall  balls[MAX_HAZARD_BALLS];

void library_hazards_init(void) {
    // Adjust paths if these are inside sprites/hazard/ or sprites/item/
    tex_book = LoadTexture(ASSETS_PATH "sprites/block/book.png");
    tex_ball = LoadTexture(ASSETS_PATH "sprites/block/ball.png");
    library_hazards_clear();
}

void library_hazards_clear(void) {
    for (int i = 0; i < MAX_FALLING_BOOKS; i++) books[i].active = false;
    for (int i = 0; i < MAX_HAZARD_BALLS; i++)  balls[i].active = false;
}

void hazard_spawn_book(int col, int row, float delay_offset) {
    (void)delay_offset;
    for (int i = 0; i < MAX_FALLING_BOOKS; i++) {
        if (!books[i].active) {
            books[i].active    = true;
            books[i].spawn_pos = (Vector2){ col * TILE_SIZE + TILE_SIZE * 0.5f, row * TILE_SIZE + TILE_SIZE * 0.5f };
            books[i].pos       = books[i].spawn_pos;
            books[i].vel_y     = 0.0f;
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
    float floor_limit = (float)(CHUNK1_ROWS * TILE_SIZE);

    // 1. Update Falling Books
    for (int i = 0; i < MAX_FALLING_BOOKS; i++) {
        FallingBook *b = &books[i];
        if (!b->active) continue;

        if (!b->falling) {
            b->timer += dt;
            // Subtle warning wobble 0.4s before dropping
            if (b->timer >= b->interval - 0.4f) {
                b->rotation = sinf(b->timer * 45.0f) * 12.0f;
            }
            if (b->timer >= b->interval) {
                b->falling  = true;
                b->timer    = 0.0f;
                b->vel_y    = 40.0f;
                b->rotation = 0.0f;
            }
        } else {
            b->vel_y    += BOOK_GRAVITY * dt;
            b->pos.y    += b->vel_y * dt;
            b->rotation += 180.0f * dt;

            // Reset once it falls past the map floor
            if (b->pos.y > floor_limit) {
                b->falling  = false;
                b->pos      = b->spawn_pos;
                b->vel_y    = 0.0f;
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
            // Trigger when player gets within horizontal range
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

        // Reset after going off-bounds or after 4 seconds of rolling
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
    // Check books (slightly forgiving hitbox: 60% of tile size)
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

    // Check balls/boulders (circle vs rectangle)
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
}
