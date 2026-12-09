#include "library_tiles.h"
#include "paths.h"
#include "stage1_library.h" // For TILE_SIZE, PLAYER_HEIGHT

#include <math.h>

static Texture2D tex_bg;
static Texture2D tex_floor;
static Texture2D tex_hanging_shelf;
static Texture2D tex_large_shelf;
static Texture2D tex_pillar;
static Texture2D tex_ladder;

/* Floor 1 is the library; floors 2 and 3 need their own room tone. */
static int theme_level = 1;

/* Surface tints sit above the darker solid mass on each dorm floor. */
static const Color HALL_FLOOR_TINT = { 218, 187, 146, 255 };
static const Color HALL_MASS = { 76, 56, 42, 255 };
static const Color BATH_FLOOR_TINT = { 177, 218, 211, 255 };
static const Color BATH_MASS = { 38, 65, 63, 255 };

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

/* Clamp the chosen floor to the three shipped stages. */
void library_tiles_set_level(int level) {
    theme_level = (level >= 1 && level <= 3) ? level : 1;
}

/* Floor 1 keeps the arched library windows. */
static void draw_library_background(const level_map_t *map) {
    if (tex_bg.id == 0) return;

    int chunk_rows = 16;
    int vertical_repeats = 2;

    float room_h  = (float)((chunk_rows - 4) * TILE_SIZE);
    float tile_h  = room_h / (float)vertical_repeats;
    /* Keep the backdrop's 2:1 bay aspect; squaring it crams ten narrow bays in. */
    float tile_w  = tile_h * ((float)tex_bg.width / (float)tex_bg.height);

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

/* Draw a bank of recessed dorm lockers behind the middle route. */
static void draw_lockers(int x, int y)
{
    const Color frame = { 140, 110, 82, 255 };
    const Color door = { 188, 157, 119, 255 };
    DrawRectangle(x - 4, y + 5, 160, 133, frame);
    for (int i = 0; i < 3; i++) {
        int left = x + i * 52;
        DrawRectangle(left, y, 48, 130, door);
        DrawRectangle(left, y, 48, 3, (Color){ 217, 190, 151, 255 });
        for (int vent = 0; vent < 3; vent++) {
            DrawRectangle(left + 12, y + 16 + vent * 6, 24, 2, frame);
        }
        DrawRectangle(left + 35, y + 68, 4, 12, frame);
    }
}

/* Linen rails, lockers and service grilles mark the three hallway sections. */
static void draw_hallway_background(Rectangle view)
{
    const Color plaster = { 231, 217, 186, 255 };
    const Color lower_wall = { 201, 178, 145, 255 };
    const Color trim = { 149, 110, 76, 255 };
    int left = (int)view.x;
    int width = (int)ceilf(view.width) + 2;

    /* The continuous rail stays level across the stairwell and shaft. */
    DrawRectangleRec(view, plaster);
    DrawRectangle(left, 335, width, 350, lower_wall);
    DrawRectangle(left, 330, width, 5, trim);
    DrawRectangle(left, 335, width, 2, (Color){ 245, 228, 194, 255 });
    for (int x = left / 96 * 96; x < left + width; x += 96) {
        DrawRectangle(x, 337, 2, 344, Fade(trim, 0.24f));
    }

    /* The first rail sits behind the practice stairwell. */
    for (int x = 100; x < 1000; x += 304) {
        DrawRectangle(x, 310, 164, 5, trim);
        for (int i = 0; i < 3; i++) {
            int peg = x + 20 + i * 54;
            DrawRectangle(peg, 315, 5, 12, trim);
        }
        DrawRectangle(x + 27, 314, 38, 44, (Color){ 199, 162, 133, 255 });
        DrawRectangle(x + 30, 345, 32, 3, (Color){ 222, 190, 157, 255 });
    }

    /* Leave the long shaft open, with vents high on its back wall. */
    for (int x = 1040; x < 1880; x += 224) {
        draw_lockers(x, 255);
    }
    for (int x = 2020; x < 3000; x += 260) {
        DrawRectangle(x, 206, 116, 38, trim);
        DrawRectangle(x + 3, 209, 110, 32, lower_wall);
        for (int slat = 0; slat < 4; slat++) {
            DrawRectangle(x + 12, 214 + slat * 6, 92, 2, trim);
        }
    }
}

/* Draw a shallow basin and mirror into the back wall by the opening steps. */
static void draw_wash_station(int x, int y)
{
    const Color edge = { 122, 158, 151, 255 };
    const Color enamel = { 218, 234, 226, 255 };
    DrawRectangle(x + 9, y, 70, 72, edge);
    DrawRectangle(x + 13, y + 4, 62, 64, (Color){ 176, 201, 197, 255 });
    const float left = (float)x;
    const float top = (float)y;
    DrawLineEx((Vector2){ left + 24, top + 46 },
               (Vector2){ left + 58, top + 15 }, 3,
               (Color){ 201, 220, 215, 255 });
    DrawRectangle(x + 42, y + 86, 7, 17, edge);
    DrawRectangle(x + 42, y + 86, 17, 4, edge);
    DrawRectangleRounded((Rectangle){ left, top + 100, 88, 25 }, 0.6f, 6, edge);
    DrawRectangleRounded((Rectangle){ left + 2, top + 100, 84, 18 }, 0.6f, 6, enamel);
    DrawRectangle(x + 42, y + 124, 8, 25, edge);
}

/* Upper paint and lower ceramic follow the Professor HUD reference. */
static void draw_bath_background(Rectangle view)
{
    const Color wall = { 166, 188, 181, 255 };
    const Color tile = { 196, 218, 214, 255 };
    const Color grout = { 149, 181, 174, 255 };
    int left = (int)view.x;
    int width = (int)ceilf(view.width) + 2;

    /* The grout starts at the wainscot line, leaving warnings on quiet paint. */
    DrawRectangleRec(view, wall);
    DrawRectangle(left, 246, width, 500, tile);
    for (int x = left / 46 * 46; x < left + width; x += 46) {
        DrawRectangle(x, 246, 1, 500, grout);
    }
    for (int y = 246; y <= 746; y += 44) {
        DrawRectangle(left, y, width, 1, grout);
    }

    /* Sinks mark the approach, stall doors the bypass, and the arena stays clear. */
    draw_wash_station(124, 270);
    draw_wash_station(240, 270);
    draw_wash_station(682, 227);
    for (int x = 1130; x <= 1610; x += 120) {
        DrawRectangle(x - 4, 257, 113, 145, grout);
        DrawRectangle(x, 260, 103, 135, (Color){ 162, 191, 184, 255 });
        DrawRectangle(x + 5, 260, 3, 135, (Color){ 183, 209, 201, 255 });
        DrawRectangle(x + 84, 325, 9, 3, (Color){ 111, 149, 142, 255 });
    }
}

/* Pick the backdrop that belongs to the loaded floor. */
void tile_draw_background(const level_map_t *map, Rectangle view) {
    if (map == NULL) {
        return;
    }

    if (theme_level == 2) {
        draw_hallway_background(view);
    } else if (theme_level == 3) {
        draw_bath_background(view);
    } else {
        draw_library_background(map);
    }
}

// --- INDIVIDUAL PUZZLE-PIECE HELPERS ---

void tile_draw_floor_auto(int col, int row, const level_map_t *map) {
    char above = level_map_at(map, col, row - 1);
    char below = level_map_at(map, col, row + 1);
    bool is_top    = (above != '#');
    bool is_bottom = (!is_top && below != '#');

    // Each floor tints its walkable surface and the solid mass beneath it.
    Color tint = WHITE;
    Color mass = { 36, 22, 18, 255 };
    if (theme_level == 2) {
        tint = HALL_FLOOR_TINT;
        mass = HALL_MASS;
    } else if (theme_level == 3) {
        tint = BATH_FLOOR_TINT;
        mass = BATH_MASS;
    }

    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), (float)TILE_SIZE, (float)TILE_SIZE };

    if (is_top && tex_floor.id > 0) {
        Rectangle src = { 0.0f, 0.0f, (float)tex_floor.width, (float)tex_floor.height };
        DrawTexturePro(tex_floor, src, dst, (Vector2){0, 0}, 0.0f, tint);
    } else if (theme_level == 1 && is_bottom && tex_floor.id > 0) {
        Rectangle src = { 0.0f, 0.0f, (float)tex_floor.width, -(float)tex_floor.height };
        DrawTexturePro(tex_floor, src, dst, (Vector2){0, 0}, 0.0f, tint);
    } else {
        DrawRectangleRec(dst, mass);
    }

    /* A pale cap marks the exact landing height on the dorm platforms. */
    if (is_top && theme_level != 1) {
        Color edge = (Color){ 180, 213, 199, 255 };
        DrawRectangleRec((Rectangle){ dst.x, dst.y, dst.width, 3 }, edge);
    }
}

/* Shade the open tiles above a pit so the drop reads before the lava shows. */
void tile_draw_pit_shaft(int col, int row, const level_map_t *map) {
    // Only the Library has vertical pit shafts. On later floors '^' marks the
    // bath drain, and shading the open tiles above it would hide the approved
    // bathroom floor art.
    if (theme_level != 1) {
        return;
    }

    // Count how many open tiles sit between this tile and the pit below it.
    int depth = 0;
    while (depth < 8 && level_map_at(map, col, row + depth) == '.') {
        depth++;
    }
    if (depth >= 8 || level_map_at(map, col, row + depth) != '^') {
        return;
    }

    // The shade deepens toward the lava, so the gap stops looking like sky.
    unsigned char alpha = (unsigned char)(50 + (8 - depth) * 15);
    Rectangle dst = {
        (float)(col * TILE_SIZE), (float)(row * TILE_SIZE),
        (float)TILE_SIZE, (float)TILE_SIZE
    };
    DrawRectangleRec(dst, (Color){ 22, 12, 10, alpha });
}

void tile_draw_hazard_pit(int col, int row, const level_map_t *map) {
    (void)map;
    Rectangle dst = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), (float)TILE_SIZE, (float)TILE_SIZE };

    // The cavity stays dark so the tile still reads as a deep opening.
    DrawRectangleRec(dst, (Color){ 20, 12, 10, 255 });

    // A bright molten pool fills most of the tile instead of blending into the
    // brown shelf art and the cream library background.
    Rectangle lava = {
        dst.x + 2.0f, dst.y + 4.0f, dst.width - 4.0f, dst.height - 9.0f
    };
    DrawRectangleGradientV(
        (int)lava.x, (int)lava.y, (int)lava.width, (int)lava.height,
        (Color){ 255, 205, 70, 255 }, (Color){ 186, 44, 14, 255 }
    );

    // A hot crest and two bubbles make the surface read as molten lava.
    DrawRectangleRec(
        (Rectangle){ lava.x, lava.y, lava.width, 3.0f },
        (Color){ 255, 244, 170, 255 }
    );
    DrawCircleV(
        (Vector2){ dst.x + 9.0f, dst.y + 17.0f }, 2.6f,
        (Color){ 255, 236, 150, 255 }
    );
    DrawCircleV(
        (Vector2){ dst.x + 22.0f, dst.y + 20.0f }, 2.0f,
        (Color){ 255, 224, 110, 255 }
    );

    // A black rim and three rock teeth lift the hazard off the tile behind it.
    DrawRectangleLinesEx(dst, 2.0f, (Color){ 16, 8, 6, 255 });
    for (int i = 0; i < 3; i++) {
        float x = dst.x + 5.0f + (float)i * 9.0f;
        DrawTriangle(
            (Vector2){ x, dst.y + 2.0f },
            (Vector2){ x + 7.0f, dst.y + 2.0f },
            (Vector2){ x + 3.5f, dst.y + 10.0f },
            (Color){ 30, 18, 14, 255 }
        );
    }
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
    /* Match the boards' framed doors on the dorm floors. */
    if (theme_level == 1) {
        DrawRectangleRec(dst, GREEN);
        DrawRectangleLinesEx(dst, 2.0f, DARKGREEN);
        return;
    }
    Color frame = theme_level == 2 ? HALL_MASS : BATH_MASS;
    Color panel = theme_level == 2 ? (Color){ 221, 184, 123, 255 }
                                   : (Color){ 156, 200, 190, 255 };
    DrawRectangleRec(dst, frame);
    DrawRectangle((int)dst.x + 3, (int)dst.y + 3, TILE_SIZE - 6,
                  (int)dst.height - 3, panel);
    DrawRectangle((int)dst.x + TILE_SIZE - 10, (int)dst.y + 33, 4, 4, frame);
}

static const TileDef TILE_REGISTRY[] = {
    { '.', TILE_EMPTY,  1, tile_draw_pit_shaft }, // Open air; shades pits below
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
