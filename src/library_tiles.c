#include "library_tiles.h"
#include "paths.h"
#include "stage1_library.h" // For TILE_SIZE, PLAYER_HEIGHT

#include <math.h>

static Texture2D tex_bg;
static Texture2D tex_floor;
static Texture2D tex_wall;
static Texture2D tex_hanging_shelf;
static Texture2D tex_large_shelf;
static Texture2D tex_pillar;
static Texture2D tex_ladder;

/* Floor 1 is the library; floors 2 and 3 need their own room tone. */
static int theme_level = 1;

/* Wall and floor tones for the dormitory floors. */
static const Color HALL_WALL_TINT   = { 226, 207, 178, 255 };
static const Color HALL_WASH        = { 243, 231, 208, 216 };
static const Color HALL_FLOOR_TINT  = { 226, 198, 166, 255 };
static const Color HALL_MASS        = { 44, 31, 24, 255 };
static const Color HALL_TRIM        = { 101, 66, 45, 255 };
static const Color BATH_WALL_TINT   = { 226, 242, 238, 255 };
static const Color BATH_WASH        = { 255, 255, 255, 52 };
static const Color BATH_FLOOR_TINT  = { 192, 218, 214, 255 };
static const Color BATH_MASS        = { 27, 45, 45, 255 };
static const Color BATH_GROUT       = { 155, 189, 184, 120 };
static const Color BATH_BASE        = { 172, 207, 202, 255 };
static const Color BATH_BASE_EDGE   = { 111, 150, 146, 255 };

void library_tiles_init(void) {
    tex_bg            = LoadTexture(asset_path("sprites/block/bg_stage1.png"));
    tex_floor         = LoadTexture(asset_path("sprites/block/floor.png"));
    tex_wall          = LoadTexture(asset_path("sprites/block/wall_initial_design.png"));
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

/* Return the world-space top of a column's lowest solid run (the floor). */
static bool floor_surface_y(const level_map_t *map, int col, float *out_y) {
    if (map == NULL || out_y == NULL || col < 0 || col >= map->width) {
        return false;
    }

    // Walk up from the bottom edge until the solid floor mass ends.
    int row = map->height - 1;
    while (row >= 0 && level_map_at(map, col, row) == '#') {
        row--;
    }
    if (row < 0 || row == map->height - 1) {
        return false;
    }

    // Pits, exits and water break the wall base, so leave those edges bare.
    char above = level_map_at(map, col, row);
    if (above == '^' || above == 'E' || above == '~') {
        return false;
    }

    *out_y = (float)((row + 1) * TILE_SIZE);
    return true;
}

/* Tile the tracked stone-wall texture across the visible rectangle. */
static void draw_wall_cells(const level_map_t *map, Rectangle view,
                            float cell_w, float cell_h, Color tint) {
    if (tex_wall.id == 0 || map == NULL) {
        return;
    }

    Rectangle src = { 0.0f, 0.0f, (float)tex_wall.width, (float)tex_wall.height };
    int first_col = (int)floorf(view.x / cell_w);
    int last_col  = (int)ceilf((view.x + view.width) / cell_w);
    int first_row = (int)floorf(view.y / cell_h);
    int last_row  = (int)ceilf((view.y + view.height) / cell_h);

    // Keep the loop inside the loaded map instead of painting the void.
    int max_col = (int)ceilf((float)(map->width * TILE_SIZE) / cell_w);
    int max_row = (int)ceilf((float)(map->height * TILE_SIZE) / cell_h);
    if (first_col < 0) first_col = 0;
    if (first_row < 0) first_row = 0;
    if (last_col > max_col) last_col = max_col;
    if (last_row > max_row) last_row = max_row;

    for (int row = first_row; row < last_row; row++) {
        for (int col = first_col; col < last_col; col++) {
            Rectangle dst = { (float)col * cell_w, (float)row * cell_h, cell_w, cell_h };
            DrawTexturePro(tex_wall, src, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, tint);
        }
    }
}

/* Floor 1 keeps the arched library windows. */
static void draw_library_background(const level_map_t *map) {
    if (tex_bg.id == 0) return;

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

/* Floor 2 is a dorm corridor: plaster blocks and a wooden skirting board. */
static void draw_hallway_background(const level_map_t *map, Rectangle view) {
    // Dark grout sits under the large plaster blocks.
    DrawRectangleRec(view, (Color){ 71, 55, 44, 255 });
    draw_wall_cells(map, view, TILE_SIZE * 2.0f, TILE_SIZE * 3.0f, HALL_WALL_TINT);

    // A warm wash keeps the corridor brighter than the library glass.
    DrawRectangleRec(view, HALL_WASH);

    // The skirting board follows the lowest solid run in each column.
    int first_col = (int)floorf(view.x / TILE_SIZE);
    int last_col  = (int)ceilf((view.x + view.width) / TILE_SIZE);
    for (int col = first_col; col < last_col; col++) {
        float floor_y;
        if (!floor_surface_y(map, col, &floor_y)) {
            continue;
        }

        Rectangle band = {
            (float)(col * TILE_SIZE), floor_y - 38.0f, (float)TILE_SIZE, 38.0f
        };
        if (tex_floor.id > 0) {
            Rectangle src = { 0.0f, 0.0f, (float)tex_floor.width, (float)tex_floor.height };
            DrawTexturePro(tex_floor, src, band, (Vector2){ 0.0f, 0.0f }, 0.0f, HALL_TRIM);
        } else {
            DrawRectangleRec(band, HALL_TRIM);
        }

        // A dark chair rail caps the skirting board.
        DrawRectangleRec(
            (Rectangle){ band.x, floor_y - 42.0f, band.width, 4.0f },
            (Color){ 52, 33, 24, 255 }
        );
    }
}

/* Floor 3 is a tiled bathhouse: pale ceramic, grout, and a wet base band. */
static void draw_bath_background(const level_map_t *map, Rectangle view) {
    // Ceramic base colour shows through the faint stone mottling.
    DrawRectangleRec(view, (Color){ 211, 230, 226, 255 });
    draw_wall_cells(map, view, TILE_SIZE * 2.0f, TILE_SIZE * 3.0f,
                    (Color){ 255, 255, 255, 48 });
    DrawRectangleRec(view, BATH_WASH);

    // Grout every two tiles gives the walls their bathroom scale.
    float grid = (float)(TILE_SIZE * 2);
    float start_x = floorf(view.x / grid) * grid;
    float start_y = floorf(view.y / grid) * grid;
    for (float x = start_x; x <= view.x + view.width; x += grid) {
        DrawRectangleRec((Rectangle){ x, view.y, 1.0f, view.height }, BATH_GROUT);
    }
    for (float y = start_y; y <= view.y + view.height; y += grid) {
        DrawRectangleRec((Rectangle){ view.x, y, view.width, 1.0f }, BATH_GROUT);
    }

    // A pale wainscot with a dark rim sits above each column's floor.
    int first_col = (int)floorf(view.x / TILE_SIZE);
    int last_col  = (int)ceilf((view.x + view.width) / TILE_SIZE);
    for (int col = first_col; col < last_col; col++) {
        float floor_y;
        if (!floor_surface_y(map, col, &floor_y)) {
            continue;
        }

        float x = (float)(col * TILE_SIZE);
        DrawRectangleRec(
            (Rectangle){ x, floor_y - 52.0f, (float)TILE_SIZE, 52.0f }, BATH_BASE
        );
        DrawRectangleRec(
            (Rectangle){ x, floor_y - 56.0f, (float)TILE_SIZE, 4.0f }, BATH_BASE_EDGE
        );
        // The darker strip reads as the wet edge of the bath floor.
        DrawRectangleRec(
            (Rectangle){ x, floor_y - 14.0f, (float)TILE_SIZE, 14.0f },
            (Color){ 139, 178, 173, 255 }
        );
    }
}

/* Pick the backdrop that belongs to the loaded floor. */
void tile_draw_background(const level_map_t *map, Rectangle view) {
    if (map == NULL) {
        return;
    }

    if (theme_level == 2) {
        draw_hallway_background(map, view);
    } else if (theme_level == 3) {
        draw_bath_background(map, view);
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
    } else if (is_bottom && tex_floor.id > 0) {
        Rectangle src = { 0.0f, 0.0f, (float)tex_floor.width, -(float)tex_floor.height };
        DrawTexturePro(tex_floor, src, dst, (Vector2){0, 0}, 0.0f, tint);
    } else {
        DrawRectangleRec(dst, mass);
    }
}

/* Shade the open tiles above a pit so the drop reads before the lava shows. */
void tile_draw_pit_shaft(int col, int row, const level_map_t *map) {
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
    DrawRectangleRec(dst, GREEN);
    DrawRectangleLinesEx(dst, 2.0f, DARKGREEN);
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
    UnloadTexture(tex_wall);
    UnloadTexture(tex_hanging_shelf);
    UnloadTexture(tex_large_shelf);
    UnloadTexture(tex_pillar);
    if (tex_ladder.id > 0) UnloadTexture(tex_ladder);
}
