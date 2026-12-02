#include "stage1_library.h"
#include "stage1_map.h"
#include "library_tiles.h"
#include "library_hazards.h"
#include "player_lee.h"
#include <math.h>

static Camera2D camera = { 0 };
static Vector2 fan_pos = { 4.0f * TILE_SIZE, 12.0f * TILE_SIZE };

void stage1_library_init(int *tiles_out, Vector2 *spawn_out) {
    library_tiles_init();
    library_hazards_init();
    player_lee_init();

    *spawn_out = (Vector2){ 2.0f * TILE_SIZE, 13.0f * TILE_SIZE };

    // Clear array first so multi-tile pillars don't get overwritten
    for (int i = 0; i < WORLD_ROWS * WORLD_COLS; i++) {
        tiles_out[i] = TILE_EMPTY;
    }

    for (int r = 0; r < WORLD_ROWS; r++) {
        for (int c = 0; c < WORLD_COLS; c++) {
            char ch = stage1_library_get_char(c, r);
            int idx = r * WORLD_COLS + c;

            if (ch == '#' || ch == 'T' || ch == 'B' || ch == 'L') {
                tiles_out[idx] = TILE_SOLID;
            } else if (ch == '^') {
                tiles_out[idx] = TILE_PIT;
            } else if (ch == 'P') {
                // Static 3-tile tall solid pillar block
                for (int pr = r; pr < r + 3 && pr < WORLD_ROWS; pr++) {
                    tiles_out[pr * WORLD_COLS + c] = TILE_SOLID;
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
    float chunk_h = (float)(CHUNK_ROWS * TILE_SIZE);

    camera.zoom = screen_h / chunk_h;
    camera.offset = (Vector2){ screen_w * 0.35f, screen_h * 0.5f };
    camera.target = *spawn_out;
    camera.rotation = 0.0f;
}

/* Move the hazards and camera, then report whether Lee can take a hit. */
bool stage1_library_update(const player_t *p, float dt) {
    library_tiles_update(dt);
    library_hazards_update((Vector2){ p->x, p->y }, dt);
    player_lee_update(p, dt);

    // Smooth camera follow clamped to map bounds (accounting for zoom)
    camera.target.x += (p->x - camera.target.x) * 8.0f * dt;
    camera.target.y += (p->y - camera.target.y) * 6.0f * dt;

    float half_view_w = (1280.0f * 0.5f) / camera.zoom;
    float half_view_h = (720.0f * 0.5f) / camera.zoom;
    float map_w = (float)(WORLD_COLS * TILE_SIZE);
    float map_h = (float)(WORLD_ROWS * TILE_SIZE);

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

    Rectangle hitbox = { p->x, p->y, PLAYER_WIDTH, PLAYER_HEIGHT };
    return p->invulnerable_timer <= 0.0f && library_hazards_check_player_hit(hitbox);
}

void stage1_library_render(const player_t *p) {
    // 0. Draw Repeating Library Wall Background
    tile_draw_background();

    // 1. Draw Map Blocking, Pillars & Shelves
    for (int r = 0; r < WORLD_ROWS; r++) {
        for (int c = 0; c < WORLD_COLS; c++) {
            char ch = stage1_library_get_char(c, r);

            if (ch == '#') {
                char above = stage1_library_get_char(c, r - 1);
                char below = stage1_library_get_char(c, r + 1);
                bool is_top_surface    = (above != '#');
                // Only render upside-down floor texture on chunk ceilings, not bottom borders
                bool is_bottom_surface = (!is_top_surface && below != '#' && (r % CHUNK_ROWS) < 4);
                tile_draw_floor(c, r, is_top_surface, is_bottom_surface);
            } else if (ch == '^') {
                tile_draw_hazard_pit(c, r);
            } else if (ch == 'P') {
                tile_draw_pillar(c, r);
            } else if (ch == 'L' && stage1_library_get_char(c - 1, r) != 'L') {
                tile_draw_hanging_shelf(c, r);
            } else if (ch == 'B' && stage1_library_get_char(c - 1, r) != 'B') {
                tile_draw_large_shelf(c, r);
            }
        }
    }

    // 2. Draw Fan & Wind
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
    return stage1_map_get_char(col, row);
}

Camera2D stage1_library_get_camera(void) {
    return camera;
}

Vector2 stage1_library_get_fan_pos(void) {
    return fan_pos;
}
