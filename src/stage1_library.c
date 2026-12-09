#include "stage1_library.h"
#include "level_loader.h"
#include "library_tiles.h"
#include "library_hazards.h"
#include "library_pillars.h"
#include "player_lee.h"
#include <math.h>
#include <stddef.h>

static int *level_collision_grid = NULL;
static level_map_t current_map;
static int current_level = 0;
static Camera2D camera = { 0 };
static Vector2 first_fan_pos = { 0.0f, 0.0f };

/* Bring a map's dynamic hazards back to their original positions. */
static void spawn_library_hazard(char tile, int col, int row) {
    if (tile == 'F') {
        first_fan_pos = (Vector2){ (float)(col * TILE_SIZE), (float)(row * TILE_SIZE) };
        hazard_spawn_fan(col, row);
    } else if (tile == 'f') {
        hazard_spawn_ceiling_fan(col, row);
    } else if (tile == 'D' || tile == 'd') {
        hazard_spawn_book(col, row, (col % 4) * 0.35f);
    } else if (tile == 'O') {
        hazard_spawn_ball(col, row, BALL_MODE_FALLING, 0.0f);
    } else if (tile == 'R' || tile == 'Q') {
        hazard_spawn_ball(col, row, BALL_MODE_ROLLING, tile == 'R' ? 1.0f : 0.0f);
    }
}

/* Centre one camera axis on Lee, clamped inside the map so the view never
   shows space beyond the level edges. The result is rounded to a whole screen
   pixel so the tile grid lands on integer pixels instead of shimmering. */
static float camera_axis_follow(float value, float half_view, float map_extent) {
    float low  = half_view;
    float high = map_extent - half_view;
    float result = value;

    if (high <= low) {
        result = map_extent * 0.5f;   /* level smaller than the view: show it centred */
    } else {
        if (result < low)  result = low;
        if (result > high) result = high;
    }

    result = roundf(result * camera.zoom) / camera.zoom;   /* whole-pixel steps */

    if (high > low) {
        if (result < low)  result = low;
        if (result > high) result = high;
    }
    return result;
}

/* Load the art assets once, then bring in Stage 1. */
void stage1_library_init(int *tiles_out, Vector2 *spawn_out) {
    library_tiles_init();
    library_hazards_init();
    library_pillars_init();
    player_lee_init();

    if (!stage1_library_load(1, tiles_out, spawn_out)) {
        TraceLog(LOG_ERROR, "STAGE 1: Failed to load level1.txt");
    }
}

/* Load one level file and rebuild its collision, camera, hazards, and props. */
bool stage1_library_load(int level, int *tiles_out, Vector2 *spawn_out) {
    if (tiles_out == NULL || spawn_out == NULL || level < 1) {
        return false;
    }

    level_map_t next_map;
    if (!level_map_load(&next_map, level)) {
        return false;
    }

    library_hazards_clear();
    library_pillars_clear();
    current_map = next_map;
    current_level = level;
    library_tiles_set_level(level);
    level_collision_grid = tiles_out;

    // Setup camera FIRST so zoom is never 0.0f
    float screen_w = 1280.0f;
    float screen_h = 720.0f;
    float chunk_h  = 16.0f * TILE_SIZE;

    camera.zoom     = screen_h / chunk_h;
    camera.offset   = (Vector2){ screen_w * 0.5f, screen_h * 0.5f };
    camera.target   = (Vector2){ screen_w * 0.5f / camera.zoom, chunk_h * 0.5f };
    camera.rotation = 0.0f;

    *spawn_out = (Vector2){
        (float)(current_map.spawn_column * TILE_SIZE),
        (float)((current_map.spawn_row + 1) * TILE_SIZE - PLAYER_HEIGHT)
    };

    // Frame the spawn point on both axes so the view opens on Lee.
    float half_view_w = (screen_w * 0.5f) / camera.zoom;
    float half_view_h = (screen_h * 0.5f) / camera.zoom;
    float map_w       = (float)(current_map.width * TILE_SIZE);
    float map_h       = (float)(current_map.height * TILE_SIZE);
    camera.target.x = camera_axis_follow(spawn_out->x + PLAYER_WIDTH * 0.5f,
                                         half_view_w, map_w);
    camera.target.y = camera_axis_follow(spawn_out->y + PLAYER_HEIGHT * 0.5f,
                                         half_view_h, map_h);

    // Clear collision array first.
    int total_tiles = current_map.width * current_map.height;
    for (int i = 0; i < total_tiles; i++) {
        tiles_out[i] = TILE_EMPTY;
    }

    // Build collisions and spawn entities from the level file.
    first_fan_pos = (Vector2){ 0.0f, 0.0f };
    for (int r = 0; r < current_map.height; r++) {
        for (int c = 0; c < current_map.width; c++) {
            char ch = level_map_at(&current_map, c, r);

            // Make the leftmost column of a large shelf ('B' and the 'T' tiles beneath it)
            // act as a climbable ladder matching the built-in ladder in shelf.png
            bool is_shelf_ladder_col = false;
            if (ch == 'B' && level_map_at(&current_map, c - 1, r) != 'B') {
                is_shelf_ladder_col = true;
            } else if (ch == 'T' && level_map_at(&current_map, c - 1, r) != 'T') {
                is_shelf_ladder_col = true;
            }

            if (is_shelf_ladder_col) {
                tiles_out[r * current_map.width + c] = TILE_LADDER;
                continue;
            }

            // 1. Check puzzle-piece registry for static/interactive tiles
            const TileDef *def = library_tiles_get_def(ch);
            if (def != NULL && def->collision != TILE_EMPTY) {
                for (int h = 0; h < def->height_tiles; h++) {
                    if (r + h < current_map.height) {
                        tiles_out[(r + h) * current_map.width + c] = def->collision;
                    }
                }
                continue;
            }

            // Falling books on shelves leave a solid tile; pillars are static.
            if (ch == 'd') {
                tiles_out[r * current_map.width + c] = TILE_SOLID;
            } else if (ch == 'P') {
                library_pillar_spawn(c, r, 1);
            }
            spawn_library_hazard(ch, c, r);
        }
    }

    // Finish static collisions before enemies use the grid to find patrol lanes.
    library_pillars_reset(tiles_out, current_map.width, current_map.height);

    return true;
}

bool stage1_library_update(player_t *p, float dt) {
    library_tiles_update(dt);
    library_hazards_update((Vector2){ p->x, p->y }, dt);

    Vector2 player_center = {
        p->x + PLAYER_WIDTH * 0.5f,
        p->y + PLAYER_HEIGHT * 0.5f
    };
    player_apply_wind(p, library_hazards_wind_force(player_center), dt);
    player_lee_update(p, dt);

    Rectangle hitbox = { p->x, p->y, PLAYER_WIDTH, PLAYER_HEIGHT };
    library_pillars_update(p, dt, level_collision_grid, current_map.width, current_map.height);

    // Smoothly follow Lee on both axes, then keep the view inside the level.
    float target_x = p->x + PLAYER_WIDTH * 0.5f;
    float target_y = p->y + PLAYER_HEIGHT * 0.5f;

    float follow = 8.0f * dt;
    if (follow > 1.0f) follow = 1.0f;      /* a long frame must not overshoot */

    camera.target.x += (target_x - camera.target.x) * follow;
    camera.target.y += (target_y - camera.target.y) * follow;

    float half_view_w = (1280.0f * 0.5f) / camera.zoom;
    float half_view_h = (720.0f * 0.5f) / camera.zoom;

    camera.offset = (Vector2){ 1280.0f * 0.5f, 720.0f * 0.5f };

    // Centre Lee on both axes, clamped to the map so neither edge shows void.
    camera.target.x = camera_axis_follow(camera.target.x, half_view_w,
                                         (float)(current_map.width * TILE_SIZE));
    camera.target.y = camera_axis_follow(camera.target.y, half_view_h,
                                         (float)(current_map.height * TILE_SIZE));

    return p->invulnerable_timer <= 0.0f && library_hazards_check_player_hit(hitbox);
}

void stage1_library_render(const player_t *p) {
    // 0. Draw the backdrop that belongs to this floor.
    Vector2 top_left     = GetScreenToWorld2D((Vector2){ 0.0f, 0.0f }, camera);
    Vector2 bottom_right = GetScreenToWorld2D((Vector2){ 1280.0f, 720.0f }, camera);
    Rectangle view = {
        top_left.x, top_left.y,
        bottom_right.x - top_left.x, bottom_right.y - top_left.y
    };
    tile_draw_background(&current_map, view);

    // 1. Only draw tiles currently visible inside the camera (with margin for wide shelves)

    int start_col = (int)(top_left.x / TILE_SIZE) - 6;
    int end_col   = (int)(bottom_right.x / TILE_SIZE) + 2;
    int start_row = (int)(top_left.y / TILE_SIZE) - 4;
    int end_row   = (int)(bottom_right.y / TILE_SIZE) + 2;

    if (start_col < 0) start_col = 0;
    if (start_row < 0) start_row = 0;
    if (end_col >= current_map.width)  end_col = current_map.width - 1;
    if (end_row >= current_map.height) end_row = current_map.height - 1;

    for (int r = start_row; r <= end_row; r++) {
        for (int c = start_col; c <= end_col; c++) {
            char ch = level_map_at(&current_map, c, r);
            const TileDef *def = library_tiles_get_def(ch);
            if (def != NULL && def->draw != NULL) {
                def->draw(c, r, &current_map);
            }
        }
    }

    // 2. Draw Pillars, Dynamic Hazards & Fans
    library_pillars_render();
    library_hazards_render();

    // 3. Draw Player
    player_lee_render(p);
}

void stage1_library_cleanup(void) {
    library_tiles_cleanup();
    library_hazards_cleanup();
    library_pillars_cleanup();
    player_lee_cleanup();
}

char stage1_library_get_char(int col, int row) {
    return level_map_at(&current_map, col, row);
}

Camera2D stage1_library_get_camera(void) {
    return camera;
}

Vector2 stage1_library_get_fan_pos(void) {
    return first_fan_pos;
}

int stage1_library_get_width(void) {
    return current_map.width > 0 ? current_map.width : 128;
}

int stage1_library_get_height(void) {
    return current_map.height > 0 ? current_map.height : 32;
}

int stage1_library_get_level(void) {
    return current_level;
}

bool stage1_library_player_at_exit(const player_t *p) {
    int left   = (int)floorf(p->x / TILE_SIZE);
    int right  = (int)floorf((p->x + PLAYER_WIDTH - 0.01f) / TILE_SIZE);
    int top    = (int)floorf(p->y / TILE_SIZE);
    int bottom = (int)floorf((p->y + PLAYER_HEIGHT - 0.01f) / TILE_SIZE);

    for (int row = top; row <= bottom; row++) {
        for (int col = left; col <= right; col++) {
            if (level_map_at(&current_map, col, row) == 'E') {
                return true;
            }
        }
    }
    return false;
}

/* Rebuild hazards from the loaded map without reading the file again. */
void stage1_library_reset(void) {
    library_hazards_clear();
    for (int row = 0; row < current_map.height; row++) {
        for (int col = 0; col < current_map.width; col++) {
            spawn_library_hazard(level_map_at(&current_map, col, row), col, row);
        }
    }
    library_pillars_reset(level_collision_grid, current_map.width, current_map.height);
}
