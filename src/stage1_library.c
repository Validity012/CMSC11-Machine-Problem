#include "stage1_library.h"
#include "library_tiles.h"
#include "library_hazards.h"
#include "player_lee.h"
#include <math.h>

// Chunk 1 + Chunk 2 (55 cols):
// Spawn (2) -> Fan (4) -> Hanging Shelf (6-9) -> Large Shelf (12-17) -> Tall Wall (20-22) -> Pit (23-25) -> Ledge 2 (26-34) -> 3 Static Pillars (37, 43, 49) -> End Ledge (52-54)
// Hazards: D = Falling Book, O = Falling Boulder, R = Rolling Ball
static const char *const CHUNK1_MAP[CHUNK1_ROWS] = {
    ".......................................................", /*  0 */
    ".......................................................", /*  1 */
    "...........................D..D..D.....................", /*  2 - Falling books area */
    ".......................................................", /*  3 */
    ".......................................................", /*  4 */
    ".......................................................", /*  5 */
    "....................###................................", /*  6 - Tall wall */
    "....................###................................", /*  7 */
    "....................###.........R......................", /*  8 - Rolling ball on Ledge 2 */
    "............BBBBBB..###...#########..P.....P.....P..###", /*  9 - Large shelf + Ledge 2 + 3 Pillars + End Ledge */
    "....F.......TTTTTT..###...#########.................###", /* 10 - Fan */
    "..S...LLLL..TTTTTT..###...#########.................###", /* 11 - Hanging shelf */
    "#######################^^^#########^^^^^^^^^^^^^^^^^###", /* 12 - Floor + Hazard pits */
    "#######################################################", /* 13 */
    "#######################################################", /* 14 */
    "#######################################################"  /* 15 */
};

static Camera2D camera = { 0 };
static Vector2 fan_pos = { 4.0f * TILE_SIZE, 10.0f * TILE_SIZE };

void stage1_library_init(int *tiles_out, Vector2 *spawn_out) {
    library_tiles_init();
    library_hazards_init();
    player_lee_init();

    *spawn_out = (Vector2){ 2.0f * TILE_SIZE, 11.0f * TILE_SIZE };

    // Clear array first so multi-tile pillars don't get overwritten
    for (int i = 0; i < CHUNK1_ROWS * CHUNK1_COLS; i++) {
        tiles_out[i] = TILE_EMPTY;
    }

    for (int r = 0; r < CHUNK1_ROWS; r++) {
        for (int c = 0; c < CHUNK1_COLS; c++) {
            char ch = CHUNK1_MAP[r][c];
            int idx = r * CHUNK1_COLS + c;

            if (ch == '#' || ch == 'T' || ch == 'B' || ch == 'L') {
                tiles_out[idx] = TILE_SOLID;
            } else if (ch == 'P') {
                // Static 3-tile tall solid pillar block (rows 9, 10, 11)
                for (int pr = r; pr < r + 3 && pr < CHUNK1_ROWS; pr++) {
                    tiles_out[pr * CHUNK1_COLS + c] = TILE_SOLID;
                }
            } else if (ch == 'S') {
                spawn_out->x = (float)(c * TILE_SIZE);
                spawn_out->y = (float)((r + 1) * TILE_SIZE - PLAYER_HEIGHT);
            } else if (ch == 'F') {
                fan_pos = (Vector2){ (float)(c * TILE_SIZE), (float)(r * TILE_SIZE) };
            } else if (ch == 'D') {
                hazard_spawn_book(c, r, (c % 4) * 0.35f);
            } else if (ch == 'O') {
                hazard_spawn_ball(c, r, BALL_MODE_FALLING, 0.0f);
            } else if (ch == 'R') {
                hazard_spawn_ball(c, r, BALL_MODE_ROLLING, 1.0f);
            }
        }
    }

    float screen_w = 1280.0f;
    float screen_h = 720.0f;
    float map_h = (float)(CHUNK1_ROWS * TILE_SIZE);

    camera.zoom = screen_h / map_h;
    camera.offset = (Vector2){ screen_w * 0.35f, screen_h * 0.5f };
    camera.target = *spawn_out;
    camera.rotation = 0.0f;
}

void stage1_library_update(const player_t *p, float dt) {
    library_tiles_update(dt);
    library_hazards_update((Vector2){ p->x, p->y }, dt);
    player_lee_update(p, dt);

    // Smooth camera follow clamped to map bounds (accounting for zoom)
    camera.target.x += (p->x - camera.target.x) * 8.0f * dt;
    camera.target.y += (p->y - camera.target.y) * 6.0f * dt;

    float half_view_w = (1280.0f * 0.5f) / camera.zoom;
    float half_view_h = (720.0f * 0.5f) / camera.zoom;
    float map_w = (float)(CHUNK1_COLS * TILE_SIZE);
    float map_h = (float)(CHUNK1_ROWS * TILE_SIZE);

    camera.offset = (Vector2){ 1280.0f * 0.5f, 720.0f * 0.5f };

    if (map_w <= half_view_w * 2.0f) {
        camera.target.x = map_w * 0.5f;
    } else {
        if (camera.target.x < half_view_w) camera.target.x = half_view_w;
        if (camera.target.x > map_w - half_view_w) camera.target.x = map_w - half_view_w;
    }

    if (map_h <= half_view_h * 2.0f) {
        camera.target.y = map_h * 0.5f;
    } else {
        if (camera.target.y < half_view_h) camera.target.y = half_view_h;
        if (camera.target.y > map_h - half_view_h) camera.target.y = map_h - half_view_h;
    }
}

void stage1_library_render(const player_t *p) {
    // 1. Draw Map Blocking & Pillars
    for (int r = 0; r < CHUNK1_ROWS; r++) {
        for (int c = 0; c < CHUNK1_COLS; c++) {
            char ch = stage1_library_get_char(c, r);

            if (ch == '#') {
                // Plain colored blocking box for floors & walls
                tile_draw_blocking_box(c, r, 1, 1, DARKGRAY, GRAY);
            } else if (ch == '^') {
                tile_draw_hazard_pit(c, r);
            } else if (ch == 'P') {
                tile_draw_pillar(c, r);
            }
        }
    }

    // 2. Draw Stage Props
    tile_draw_hanging_shelf(6, 11);
    tile_draw_large_shelf(12, 9);
    tile_draw_fan_with_wind(fan_pos);

    // 3. Draw Dynamic Hazards
    library_hazards_render();

    // 4. Draw Player
    player_lee_render(p);
}

void stage1_library_cleanup(void) {
    library_tiles_cleanup();
    library_hazards_cleanup();
    player_lee_cleanup();
}

char stage1_library_get_char(int col, int row) {
    if (row < 0 || row >= CHUNK1_ROWS || col < 0 || col >= CHUNK1_COLS) {
        return '.';
    }
    return CHUNK1_MAP[row][col];
}

Camera2D stage1_library_get_camera(void) {
    return camera;
}

Vector2 stage1_library_get_fan_pos(void) {
    return fan_pos;
}
