#include "library_tiles.h"
#include "paths.h"
#include "stage1_library.h" // For TILE_SIZE, PLAYER_HEIGHT

static Texture2D tex_bg;
static Texture2D tex_floor;
static Texture2D tex_hanging_shelf;
static Texture2D tex_large_shelf;
static Texture2D tex_pillar;
static Texture2D tex_ladder;

void library_tiles_init(void) {
    tex_bg            = LoadTexture(asset_path("sprites/block/bg_stage1.png"));
    tex_floor         = LoadTexture(asset_path("sprites/block/floor.png"));
    tex_hanging_shelf = LoadTexture(asset_path("sprites/block/hanging shelf.png"));
    tex_large_shelf   = LoadTexture(asset_path("sprites/block/shelf.png"));
    tex_pillar        = LoadTexture(asset_path("sprites/block/pillar.png"));
    tex_ladder        = LoadTexture(asset_path("sprites/block/ladder.png"));
}

void library_tiles_update(float dt) {
    (void)dt;
}

void tile_draw_background(const level_map_t *map) {
    if (tex_bg.id == 0 || map == NULL) return;

    int chunk_rows = 16;
    int vertical_repeats = 2;

    float room_h  = (float)((chunk_rows - 4) * TILE_SIZE);
    float tile_h  = room_h / (float)vertical_repeats;
    float tile_w  = tile_h;

    float world_w = (float)(map->width * TILE_SIZE);
    float world_h = (float)(map->height * TILE_SIZE);
    float chunk_h = (float)(chunk_rows * TILE_SIZE);

    Rectangle src = { 0.0f, 0.0f, (float)tex_bg.width, (float)tex_bg.height };

    for (float chunk_y = 0.0f; chunk_y < world_h; chunk_y += chunk_h) {
        float start_y = chunk_y + (2.0f * TILE_SIZE);
        for (int row = 0; row < vertical_repeats; row++) {
            float y = start_y + row * tile_h;
            for (float x = 0.0f; x < world_w; x += tile_w) {
                Rectangle dst = { x, y, tile_w, tile_h };
                DrawTexturePro(tex_bg, src, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
            }
        }
    }
}

// --- INDIVIDUAL PUZZLE-PIECE HELPERS ---

void tile_draw_floor_auto(int col, int row, const level_map_t *map) {
    char above = level_map_at(map, col, row - 1);
    char below = level_map_at(map, col, row + 1);
    bool is_top    = (above != '#');
    bool is_bottom = (!is_top && below != '#');

    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), (float)TILE_SIZE, (float)TILE_SIZE };

    if (is_top && tex_floor.id > 0) {
        Rectangle src = { 0.0f, 0.0f, (float)tex_floor.width, (float)tex_floor.height };
        DrawTexturePro(tex_floor, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else if (is_bottom && tex_floor.id > 0) {
        Rectangle src = { 0.0f, 0.0f, (float)tex_floor.width, -(float)tex_floor.height };
        DrawTexturePro(tex_floor, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else {
        DrawRectangleRec(dst, (Color){ 36, 22, 18, 255 });
    }
}

void tile_draw_hazard_pit(int col, int row, const level_map_t *map) {
    (void)map;
    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), (float)TILE_SIZE, (float)TILE_SIZE };
    DrawRectangleRec(dst, Fade(RED, 0.8f));
    DrawRectangleLinesEx(dst, 2.0f, MAROON);
}

void tile_draw_pillar(int col, int row, const level_map_t *map) {
    (void)map;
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

void tile_draw_hanging_shelf(int col, int row, const level_map_t *map) {
    // Anchor check: only draw at the leftmost 'L' (treat 'd' as part of the same shelf)
    char left = level_map_at(map, col - 1, row);
    if (left == 'L' || left == 'd') return;

    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), 4.0f * TILE_SIZE, 1.0f * TILE_SIZE };
    if (tex_hanging_shelf.id > 0) {
        Rectangle src = { 0, 0, (float)tex_hanging_shelf.width, (float)tex_hanging_shelf.height };
        DrawTexturePro(tex_hanging_shelf, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else {
        DrawRectangleRec(dst, (Color){ 160, 110, 60, 255 });
    }
}

void tile_draw_large_shelf(int col, int row, const level_map_t *map) {
    // Anchor check: only draw at the leftmost 'B'
    if (level_map_at(map, col - 1, row) == 'B') return;

    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), 6.0f * TILE_SIZE, 3.0f * TILE_SIZE };
    if (tex_large_shelf.id > 0) {
        Rectangle src = { 0, 0, (float)tex_large_shelf.width, (float)tex_large_shelf.height };
        DrawTexturePro(tex_large_shelf, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else {
        DrawRectangleRec(dst, (Color){ 139, 90, 43, 255 });
    }
}

void tile_draw_high_shelf(int col, int row, const level_map_t *map) {
    (void)map;
    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), (float)TILE_SIZE, (float)TILE_SIZE };
    DrawRectangleRec(dst, (Color){ 110, 70, 35, 255 });
    DrawRectangleLinesEx(dst, 1.0f, BLACK);
}

void tile_draw_collapse_step(int col, int row, const level_map_t *map) {
    (void)map;
    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), (float)TILE_SIZE, (float)TILE_SIZE };
    DrawRectangleRec(dst, GOLD);
    DrawRectangleLinesEx(dst, 1.0f, ORANGE);
}

void tile_draw_collapse_stomp(int col, int row, const level_map_t *map) {
    (void)map;
    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), (float)TILE_SIZE, (float)TILE_SIZE };
    DrawRectangleRec(dst, PURPLE);
    DrawRectangleLinesEx(dst, 1.0f, DARKPURPLE);
}

void tile_draw_water(int col, int row, const level_map_t *map) {
    (void)map;
    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE) + TILE_SIZE * 0.3f, (float)TILE_SIZE, (float)TILE_SIZE * 0.7f };
    DrawRectangleRec(dst, Fade(SKYBLUE, 0.75f));
}

void tile_draw_book_pile(int col, int row, const level_map_t *map) {
    (void)map;
    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), (float)TILE_SIZE, (float)TILE_SIZE };
    DrawRectangleRec(dst, DARKGREEN);
    DrawRectangleLinesEx(dst, 1.0f, LIME);
}

void tile_draw_ladder(int col, int row, const level_map_t *map) {
    (void)map;
    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), (float)TILE_SIZE, (float)TILE_SIZE };

    if (tex_ladder.id > 0) {
        Rectangle src = { 0.0f, 0.0f, (float)tex_ladder.width, (float)tex_ladder.height };
        DrawTexturePro(tex_ladder, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else {
        Color wood = (Color){ 180, 125, 65, 255 };
        DrawRectangle((int)dst.x + 6, (int)dst.y, 4, TILE_SIZE, wood);
        DrawRectangle((int)(dst.x + TILE_SIZE - 10), (int)dst.y, 4, TILE_SIZE, wood);
        DrawRectangle((int)dst.x + 6, (int)(dst.y + TILE_SIZE * 0.25f), TILE_SIZE - 12, 3, wood);
        DrawRectangle((int)dst.x + 6, (int)(dst.y + TILE_SIZE * 0.75f), TILE_SIZE - 12, 3, wood);
    }
}

void tile_draw_exit_door(int col, int row, const level_map_t *map) {
    (void)map;
    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE) - TILE_SIZE, (float)TILE_SIZE, (float)TILE_SIZE * 2.0f };
    DrawRectangleRec(dst, GREEN);
    DrawRectangleLinesEx(dst, 2.0f, DARKGREEN);
}

static const TileDef TILE_REGISTRY[] = {
    { '#', TILE_SOLID,  1, tile_draw_floor_auto },
    { 'T', TILE_SOLID,  1, NULL }, // Invisible solid base under large shelf 'B'
    { 'B', TILE_SOLID,  1, tile_draw_large_shelf },
    { 'L', TILE_SOLID,  1, tile_draw_hanging_shelf },
    { 'H', TILE_SOLID,  1, tile_draw_high_shelf },
    { 'C', TILE_SOLID,  1, tile_draw_collapse_step },
    { 'K', TILE_SOLID,  1, tile_draw_collapse_stomp },
    { 'W', TILE_SOLID,  1, tile_draw_book_pile },
    { '^', TILE_PIT,    1, tile_draw_hazard_pit },
    { 'I', TILE_LADDER, 1, tile_draw_ladder }, // Climbable ladder zone (press E to grab)
    { '~', TILE_EMPTY,  1, tile_draw_water },
    { 'E', TILE_EMPTY,  1, tile_draw_exit_door },
};

const TileDef *library_tiles_get_def(char symbol) {
    int count = (int)(sizeof(TILE_REGISTRY) / sizeof(TILE_REGISTRY[0]));
    for (int i = 0; i < count; i++) {
        if (TILE_REGISTRY[i].symbol == symbol) {
            return &TILE_REGISTRY[i];
        }
    }
    return NULL;
}

void library_tiles_cleanup(void) {
    UnloadTexture(tex_bg);
    UnloadTexture(tex_floor);
    UnloadTexture(tex_hanging_shelf);
    UnloadTexture(tex_large_shelf);
    UnloadTexture(tex_pillar);
    if (tex_ladder.id > 0) UnloadTexture(tex_ladder);
}
