#include "library_tiles.h"
#include "stage1_library.h" // For TILE_SIZE, PLAYER_HEIGHT
#include "stage1_map.h"     // For CHUNK_ROWS, WORLD_COLS, WORLD_ROWS

static Texture2D tex_bg;
static Texture2D tex_floor;
static Texture2D tex_hanging_shelf;
static Texture2D tex_large_shelf;
static Texture2D tex_fan;
static Texture2D tex_wind;
static Texture2D tex_pillar;

static int wind_frame = 0;
static float wind_timer = 0.0f;

void library_tiles_init(void) {
    tex_bg            = LoadTexture(ASSETS_PATH "sprites/block/bg.png");
    tex_floor         = LoadTexture(ASSETS_PATH "sprites/block/floor.png");
    tex_hanging_shelf = LoadTexture(ASSETS_PATH "sprites/block/hanging shelf.png");
    tex_large_shelf   = LoadTexture(ASSETS_PATH "sprites/block/shelf.png");
    tex_fan           = LoadTexture(ASSETS_PATH "sprites/block/fan.png");
    tex_wind          = LoadTexture(ASSETS_PATH "sprites/block/wind_2.png");
    tex_pillar        = LoadTexture(ASSETS_PATH "sprites/block/pillar.png");
}

void library_tiles_update(float dt) {
    wind_timer += dt;
    if (wind_timer >= 0.10f) {
        wind_timer = 0.0f;
        wind_frame = (wind_frame + 1) % 4;
    }
}

void tile_draw_background(void) {
    if (tex_bg.id == 0) return;

    // 2 = two complete 8x8-tile (288x288) window rows from ceiling to floor
    // 1 = one grand 16x16-tile (576x576) window row from ceiling to floor
    int vertical_repeats = 2;

    // Interior height between row 2 (ceiling bottom) and row 18 (floor top) = 16 tiles (576px)
    float room_h  = (float)((CHUNK_ROWS - 4) * TILE_SIZE);
    float tile_h  = room_h / (float)vertical_repeats;
    float tile_w  = tile_h; // Keeps 1:1 square aspect ratio

    float world_w = (float)(WORLD_COLS * TILE_SIZE);
    float world_h = (float)(WORLD_ROWS * TILE_SIZE);
    float chunk_h = (float)(CHUNK_ROWS * TILE_SIZE);

    Rectangle src = { 0.0f, 0.0f, (float)tex_bg.width, (float)tex_bg.height };

    for (float chunk_y = 0.0f; chunk_y < world_h; chunk_y += chunk_h) {
        float start_y = chunk_y + (2.0f * TILE_SIZE); // Starts right under the 2-tile ceiling
        for (int row = 0; row < vertical_repeats; row++) {
            float y = start_y + row * tile_h;
            for (float x = 0.0f; x < world_w; x += tile_w) {
                Rectangle dst = { x, y, tile_w, tile_h };
                DrawTexturePro(tex_bg, src, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
            }
        }
    }
}

void tile_draw_floor(int col, int row, bool is_top_surface, bool is_bottom_surface) {
    Rectangle dst = {
        (float)(col * TILE_SIZE),
        (float)(row * TILE_SIZE),
        (float)TILE_SIZE,
        (float)TILE_SIZE
    };

    if (is_top_surface && tex_floor.id > 0) {
        Rectangle src = { 0.0f, 0.0f, (float)tex_floor.width, (float)tex_floor.height };
        DrawTexturePro(tex_floor, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else if (is_bottom_surface && tex_floor.id > 0) {
        Rectangle src = { 0.0f, 0.0f, (float)tex_floor.width, -(float)tex_floor.height };
        DrawTexturePro(tex_floor, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else {
        DrawRectangleRec(dst, (Color){ 36, 22, 18, 255 });
    }
}

void tile_draw_blocking_box(int col, int row, int cols_wide, int rows_tall, Color fill, Color outline) {
    Rectangle dst = {
        (float)(col * TILE_SIZE),
        (float)(row * TILE_SIZE),
        (float)(cols_wide * TILE_SIZE),
        (float)(rows_tall * TILE_SIZE)
    };
    DrawRectangleRec(dst, fill);
    DrawRectangleLinesEx(dst, 1.0f, outline);
}

void tile_draw_hazard_pit(int col, int row) {
    Rectangle dst = {
        (float)(col * TILE_SIZE),
        (float)(row * TILE_SIZE),
        (float)TILE_SIZE,
        (float)TILE_SIZE
    };
    DrawRectangleRec(dst, Fade(RED, 0.8f));
    DrawRectangleLinesEx(dst, 2.0f, MAROON);
}

void tile_draw_pillar(int col, int row) {
    float pil_w = (float)TILE_SIZE * 1.15f;
    float pil_h = (float)TILE_SIZE * 3.0f;
    Rectangle dst = {
        (float)(col * TILE_SIZE) - (pil_w - TILE_SIZE) * 0.5f,
        (float)(row * TILE_SIZE),
        pil_w,
        pil_h
    };
    if (tex_pillar.id > 0) {
        Rectangle src = { 0.0f, 0.0f, (float)tex_pillar.width, (float)tex_pillar.height };
        DrawTexturePro(tex_pillar, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else {
        DrawRectangleRec(dst, BEIGE);
    }
}

void tile_draw_hanging_shelf(int col, int row) {
    Rectangle dst = {
        (float)(col * TILE_SIZE),
        (float)(row * TILE_SIZE),
        4.0f * TILE_SIZE,
        1.0f * TILE_SIZE
    };
    if (tex_hanging_shelf.id > 0) {
        Rectangle src = { 0, 0, (float)tex_hanging_shelf.width, (float)tex_hanging_shelf.height };
        DrawTexturePro(tex_hanging_shelf, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else {
        DrawRectangleRec(dst, (Color){ 160, 110, 60, 255 });
    }
}

void tile_draw_large_shelf(int col, int row) {
    Rectangle dst = {
        (float)(col * TILE_SIZE),
        (float)(row * TILE_SIZE),
        6.0f * TILE_SIZE,
        3.0f * TILE_SIZE
    };
    if (tex_large_shelf.id > 0) {
        Rectangle src = { 0, 0, (float)tex_large_shelf.width, (float)tex_large_shelf.height };
        DrawTexturePro(tex_large_shelf, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else {
        DrawRectangleRec(dst, (Color){ 139, 90, 43, 255 });
    }
}

void tile_draw_fan_with_wind(Vector2 fan_pos) {
    float fan_h = (float)PLAYER_HEIGHT;
    float fan_w = (float)TILE_SIZE * 1.25f;

    if (tex_fan.id > 0) {
        Rectangle fan_src = { 0, 0, (float)tex_fan.width, (float)tex_fan.height };
        Rectangle fan_dst = { fan_pos.x, fan_pos.y, fan_w, fan_h };
        DrawTexturePro(tex_fan, fan_src, fan_dst, (Vector2){0, 0}, 0.0f, WHITE);
    }

    if (tex_wind.id > 0) {
        float wf = (float)tex_wind.width / 4.0f;
        Rectangle wind_src = { wind_frame * wf, 0.0f, wf, (float)tex_wind.height };
        Rectangle wind_dst = {
            fan_pos.x + fan_w,
            fan_pos.y + (fan_h - TILE_SIZE) * 0.5f,
            TILE_SIZE * 2.5f,
            (float)TILE_SIZE
        };
        DrawTexturePro(tex_wind, wind_src, wind_dst, (Vector2){0, 0}, 0.0f, WHITE);
    }
}

void library_tiles_cleanup(void) {
    UnloadTexture(tex_bg);
    UnloadTexture(tex_floor);
    UnloadTexture(tex_hanging_shelf);
    UnloadTexture(tex_large_shelf);
    UnloadTexture(tex_fan);
    UnloadTexture(tex_wind);
    UnloadTexture(tex_pillar);
}
