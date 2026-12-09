#include "goalie.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>

#ifndef ASSETS_PATH
#define ASSETS_PATH "Assets/"
#endif

/* Footprint, movement, and phase timing constants (in pixels and seconds). */
#define GOALIE_WIDTH_TILES 2
#define GOALIE_HEIGHT_TILES 3
#define GOALIE_SPEED 90.0f
#define GOALIE_ENGAGE_RANGE (16.0f * TILE_SIZE)
#define GOALIE_PATROL_INITIAL 0.75f
#define GOALIE_PATROL_DURATION 0.65f
#define GOALIE_WARNING_DURATION 0.85f
#define GOALIE_ATTACK_DURATION 1.30f
#define GOALIE_RECOVERY_DURATION 1.25f

/* Attack geometry and speed constants matched to Lee's 64px height and jump. */
#define GOALIE_EXAM_DROP_HEIGHT 240.0f
#define GOALIE_EXAM_SPEED 360.0f
#define GOALIE_EXAM_COLUMN_W 56.0f
#define GOALIE_MP_SPEED 250.0f
#define GOALIE_MP_FOLLOWUP_DELAY 0.26f
#define GOALIE_QUIZ_SPEED 280.0f
#define GOALIE_QUIZ_FOLLOWUP_DELAY 0.22f
#define GOALIE_WARN_LANE_LENGTH 340.0f
#define GOALIE_FALLBACK_SHOT_RADIUS 4.0f

/* Sprite animation and tag constants. */
#define GOALIE_RUN_FRAMES 12
#define GOALIE_RUN_FRAME_TIME 0.08f
#define GOALIE_SPRITES_TAG 0x474F414Cu

/*
 * Purpose: Build a portable path to a sprite file, preferring a local Assets/
 *          folder beside the executable before falling back to ASSETS_PATH.
 * Parameters: relative_path (by address), out_buf (by address, modified),
 *             out_size (by value).
 * Returns: out_buf on completion.
 */
static const char *goalie_asset_path(const char *relative_path, char *out_buf, size_t out_size)
{
    int length = snprintf(out_buf, out_size, "%sAssets/%s",
                          GetApplicationDirectory(), relative_path);
    if (length >= 0 && (size_t)length < out_size && FileExists(out_buf)) {
        return out_buf;
    }

    snprintf(out_buf, out_size, "%s%s", ASSETS_PATH, relative_path);
    return out_buf;
}

/*
 * Purpose: Load a single texture only when an active window/GPU context exists.
 * Parameters: relative_path (by address).
 * Returns: loaded Texture2D, or a zeroed Texture2D in headless tests.
 */
static Texture2D goalie_load_texture(const char *relative_path)
{
    char path_buf[1024];
    const char *full_path = goalie_asset_path(relative_path, path_buf, sizeof(path_buf));
    if (!FileExists(full_path)) {
        return (Texture2D){ 0 };
    }
    return LoadTexture(full_path);
}

/*
 * Purpose: Load the professor character and hazard attack sprites into boss.
 * Parameters: boss (by address, modified).
 * Returns: nothing.
 */
void goalie_init_sprites(goalie_t *boss)
{
    if (boss == NULL) {
        return;
    }

    /* Reset texture slots first so failed or headless loads stay safe. */
    boss->sprites = (goalie_sprites_t){ 0 };
    if (!IsWindowReady()) {
        return;
    }

    boss->sprites.professor_idle = goalie_load_texture("sprites/character/goalie.png");
    boss->sprites.professor_run = goalie_load_texture("sprites/effects/goalie_run.png");
    boss->sprites.exam = goalie_load_texture("sprites/hazards/exam.png");
    boss->sprites.mp = goalie_load_texture("sprites/hazards/mp.png");
    boss->sprites.project = goalie_load_texture("sprites/hazards/project.png");
    boss->sprites.quiz = goalie_load_texture("sprites/hazards/quiz.png");
    boss->sprites.load_tag = GOALIE_SPRITES_TAG;
}

/*
 * Purpose: Release all GPU textures owned by a goalie_t instance.
 * Parameters: boss (by address, modified).
 * Returns: nothing.
 */
void goalie_unload_sprites(goalie_t *boss)
{
    if (boss == NULL || boss->sprites.load_tag != GOALIE_SPRITES_TAG) {
        return;
    }

    if (boss->sprites.professor_idle.id > 0) {
        UnloadTexture(boss->sprites.professor_idle);
    }
    if (boss->sprites.professor_run.id > 0) {
        UnloadTexture(boss->sprites.professor_run);
    }
    if (boss->sprites.exam.id > 0) {
        UnloadTexture(boss->sprites.exam);
    }
    if (boss->sprites.mp.id > 0) {
        UnloadTexture(boss->sprites.mp);
    }
    if (boss->sprites.project.id > 0) {
        UnloadTexture(boss->sprites.project);
    }
    if (boss->sprites.quiz.id > 0) {
        UnloadTexture(boss->sprites.quiz);
    }

    boss->sprites = (goalie_sprites_t){ 0 };
}

/*
 * Purpose: Check that one column of the boss's 2x3 footprint has solid ground
 *          below it and three non-solid, non-pit tiles above.
 * Parameters: tiles (by address, read only), cols, col, bottom_row (by value).
 * Returns: true if the column can hold the boss, false otherwise.
 */
static bool goalie_column_supported(const int *tiles, int cols, int col, int bottom_row)
{
    if (tiles[(bottom_row + 1) * cols + col] != TILE_SOLID) {
        return false;
    }

    int top_row = bottom_row + 1 - GOALIE_HEIGHT_TILES;
    for (int r = top_row; r <= bottom_row; r++) {
        int tile = tiles[r * cols + col];
        if (tile == TILE_SOLID || tile == TILE_PIT) {
            return false;
        }
    }
    return true;
}

/*
 * Purpose: Place the professor boss on its tile marker and find its continuous
 *          horizontal patrol lane along the floor.
 * Parameters: boss (by address, modified), tiles (by address, read only),
 *             cols, rows, col, bottom_row (by value).
 * Returns: true if the 2x3 footprint and floor are valid, false otherwise.
 */
bool goalie_spawn(goalie_t *boss, const int *tiles, int cols, int rows,
                  int col, int bottom_row)
{
    if (boss == NULL || tiles == NULL ||
        col < 0 || col > cols - GOALIE_WIDTH_TILES ||
        bottom_row < GOALIE_HEIGHT_TILES - 1 || bottom_row >= rows - 1 ||
        !goalie_column_supported(tiles, cols, col, bottom_row) ||
        !goalie_column_supported(tiles, cols, col + GOALIE_WIDTH_TILES - 1, bottom_row)) {
        return false;
    }

    /* Expand left and right until a wall, pit, or missing floor ends the lane. */
    int left = col;
    int right = col;
    while (left > 0 && goalie_column_supported(tiles, cols, left - 1, bottom_row)) {
        left--;
    }
    while (right < cols - GOALIE_WIDTH_TILES &&
           goalie_column_supported(tiles, cols, right + GOALIE_WIDTH_TILES, bottom_row)) {
        right++;
    }

    /* Load sprites once on first spawn; preserve already-loaded sprites on respawn. */
    if (boss->sprites.load_tag != GOALIE_SPRITES_TAG) {
        goalie_init_sprites(boss);
    }

    boss->x = (float)(col * TILE_SIZE);
    boss->y = (float)((bottom_row + 1 - GOALIE_HEIGHT_TILES) * TILE_SIZE);
    boss->left = (float)(left * TILE_SIZE);
    boss->right = (float)(right * TILE_SIZE);
    boss->direction = col == right ? -1 : 1;
    boss->facing = -1;
    boss->hp = GOALIE_MAX_HP;
    boss->fire_timer = GOALIE_PATROL_INITIAL;
    boss->attack_elapsed = 0.0f;
    boss->anim_timer = 0.0f;
    boss->anim_frame = 0;
    boss->attack_type = GOALIE_ATTACK_EXAM;
    boss->phase = GOALIE_PHASE_PATROL;
    boss->fired_primary = false;
    boss->fired_secondary = false;
    boss->has_target_x = false;
    boss->target_x = boss->x + TILE_SIZE;
    boss->attack_target_x = boss->x + TILE_SIZE;
    boss->attack_dir = -1;
    boss->alive = true;
    return true;
}

/*
 * Purpose: Provide Lee's current horizontal center so attacks aim cleanly
 *          and stay idle until Lee approaches the boss arena.
 * Parameters: boss (by address, modified), player_center_x (by value).
 * Returns: nothing.
 */
void goalie_set_target_x(goalie_t *boss, float player_center_x)
{
    if (boss == NULL) {
        return;
    }
    boss->has_target_x = true;
    boss->target_x = player_center_x;
}

/*
 * Purpose: Report whether the HUD should show the boss HP panel now.
 * Parameters: boss (by address, read only), player_center_x (by value).
 * Returns: true only while the living boss is aware of Lee.
 */
bool goalie_encounter_active(const goalie_t *boss, float player_center_x)
{
    if (boss == NULL || !boss->alive) {
        return false;
    }
    if (boss->phase != GOALIE_PHASE_PATROL) {
        return true;
    }

    const Rectangle bounds = goalie_bounds(boss);
    const float boss_center_x = bounds.x + bounds.width * 0.5f;
    return fabsf(player_center_x - boss_center_x) <= GOALIE_ENGAGE_RANGE;
}

/*
 * Purpose: Return the boss's world-space collision rectangle (2x3 tiles).
 * Parameters: boss (by address, read only).
 * Returns: Rectangle covering the professor's body.
 */
Rectangle goalie_bounds(const goalie_t *boss)
{
    return (Rectangle){
        boss->x, boss->y,
        (float)(GOALIE_WIDTH_TILES * TILE_SIZE),
        (float)(GOALIE_HEIGHT_TILES * TILE_SIZE)
    };
}

/*
 * Purpose: Advance the boss back and forth along its patrol lane without
 *          stepping past either wall or edge.
 * Parameters: boss (by address, modified), dt (by value).
 * Returns: nothing.
 */
static void goalie_move(goalie_t *boss, float dt)
{
    if (boss->left == boss->right) {
        return;
    }

    boss->x += (float)boss->direction * GOALIE_SPEED * dt;
    if (boss->x >= boss->right) {
        boss->x = boss->right;
        boss->direction = -1;
    } else if (boss->x <= boss->left) {
        boss->x = boss->left;
        boss->direction = 1;
    }
    boss->facing = boss->direction;

    /* Advance the 12-frame run sprite animation while walking. */
    boss->anim_timer += dt;
    while (boss->anim_timer >= GOALIE_RUN_FRAME_TIME) {
        boss->anim_timer -= GOALIE_RUN_FRAME_TIME;
        boss->anim_frame = (boss->anim_frame + 1) % GOALIE_RUN_FRAMES;
    }
}

/*
 * Purpose: Determine whether a point lies inside the loaded tile grid.
 * Parameters: position (by value), cols, rows (by value).
 * Returns: true if inside the map bounds, false otherwise.
 */
static bool shot_on_map(Vector2 position, int cols, int rows)
{
    return position.x >= 0.0f && position.x < (float)(cols * TILE_SIZE) &&
           position.y >= 0.0f && position.y < (float)(rows * TILE_SIZE);
}

/*
 * Purpose: Advance one boss projectile and deactivate it on solid tile or
 *          map-edge contact so fast projectiles cannot skip thin walls.
 * Parameters: shot (by address, modified), tiles (by address, read only),
 *             cols, rows, dt (by value).
 * Returns: nothing.
 */
static void goalie_move_shot(goalie_shot_t *shot, const int *tiles, int cols, int rows, float dt)
{
    Vector2 next = {
        shot->position.x + shot->velocity.x * dt,
        shot->position.y + shot->velocity.y * dt
    };
    if (!shot_on_map(shot->position, cols, rows) || !shot_on_map(next, cols, rows)) {
        shot->active = false;
        return;
    }

    int col = (int)(shot->position.x / TILE_SIZE);
    int row = (int)(shot->position.y / TILE_SIZE);
    int next_col = (int)(next.x / TILE_SIZE);
    int next_row = (int)(next.y / TILE_SIZE);
    int col_step = next_col > col ? 1 : -1;
    int row_step = next_row > row ? 1 : -1;

    /* Step tile-by-tile along the displacement to catch solid walls and floors. */
    for (;;) {
        if (tiles[row * cols + col] == TILE_SOLID) {
            shot->active = false;
            return;
        }
        if (col != next_col) {
            col += col_step;
        } else if (row != next_row) {
            row += row_step;
        } else {
            break;
        }
    }
    shot->position = next;
}

/*
 * Purpose: Spawn a single boss attack projectile into the first inactive slot.
 * Parameters: shots (by address, modified), shot_count (by value),
 *             position, velocity, size (by value), kind (by value).
 * Returns: true if a slot was available and spawned, false otherwise.
 */
static bool goalie_spawn_shot(goalie_shot_t *shots, int shot_count,
                              Vector2 position, Vector2 velocity,
                              Vector2 size, goalie_shot_kind_t kind)
{
    if (shots == NULL) {
        return false;
    }

    for (int i = 0; i < shot_count; i++) {
        if (!shots[i].active) {
            shots[i].position = position;
            shots[i].velocity = velocity;
            shots[i].size = size;
            shots[i].kind = kind;
            shots[i].active = true;
            return true;
        }
    }
    return false;
}

/*
 * Purpose: Return the hitbox size associated with each hazard sprite kind.
 * Parameters: kind (by value).
 * Returns: width and height in world pixels.
 */
static Vector2 goalie_shot_size(goalie_shot_kind_t kind)
{
    switch (kind) {
        case GOALIE_SHOT_EXAM:
            return (Vector2){ 48.0f, 18.0f };
        case GOALIE_SHOT_MP:
            return (Vector2){ 44.0f, 16.0f };
        case GOALIE_SHOT_PROJECT:
            return (Vector2){ 52.0f, 16.0f };
        case GOALIE_SHOT_QUIZ:
            return (Vector2){ 44.0f, 16.0f };
        default:
            return (Vector2){ 40.0f, 16.0f };
    }
}

/*
 * Purpose: Clamp the warning/drop column X for Exam inside the boss arena
 *          and valid map boundaries.
 * Parameters: boss (by address, read only), cols (by value).
 * Returns: clamped X coordinate in world pixels.
 */
static float goalie_pick_exam_x(const goalie_t *boss, int cols)
{
    float map_w = (float)(cols * TILE_SIZE);
    float half_col = GOALIE_EXAM_COLUMN_W * 0.5f;
    float min_x = fmaxf(half_col, boss->left - 4.0f * TILE_SIZE);
    float max_x = fminf(map_w - half_col,
                        boss->right + (float)(GOALIE_WIDTH_TILES * TILE_SIZE) + 2.0f * TILE_SIZE);
    if (min_x > max_x) {
        return boss->x + TILE_SIZE;
    }

    float desired = boss->has_target_x ? boss->target_x : (boss->x + TILE_SIZE);
    if (desired < min_x) {
        return min_x;
    }
    if (desired > max_x) {
        return max_x;
    }
    return desired;
}

/*
 * Purpose: Decide which horizontal direction the professor should face/fire.
 * Parameters: boss (by address, read only).
 * Returns: -1 for left, 1 for right.
 */
static int goalie_aim_direction(const goalie_t *boss)
{
    float boss_center = boss->x + (float)(GOALIE_WIDTH_TILES * TILE_SIZE) * 0.5f;
    if (boss->has_target_x) {
        return boss->target_x <= boss_center ? -1 : 1;
    }
    /* Without an explicit target, fire into whichever side has more open lane. */
    float left_room = boss->x - boss->left;
    float right_room = boss->right - boss->x;
    return right_room > left_room ? 1 : -1;
}

/*
 * Purpose: Transition into the warning phase, locking the target column and
 *          facing direction so the player gets a consistent tell.
 * Parameters: boss (by address, modified), cols (by value).
 * Returns: nothing.
 */
static void goalie_begin_warning(goalie_t *boss, int cols)
{
    boss->phase = GOALIE_PHASE_WARNING;
    boss->fire_timer = GOALIE_WARNING_DURATION;
    boss->attack_elapsed = 0.0f;
    boss->fired_primary = false;
    boss->fired_secondary = false;
    boss->attack_dir = goalie_aim_direction(boss);
    boss->facing = boss->attack_dir;
    boss->attack_target_x = goalie_pick_exam_x(boss, cols);
}

/*
 * Purpose: Spawn projectiles for the active attack pattern according to
 *          elapsed time inside GOALIE_PHASE_ATTACK.
 * Parameters: boss (by address, modified), shots (by address, modified),
 *             shot_count (by value), tiles (by address, read only),
 *             cols, rows (by value).
 * Returns: nothing.
 */
static void goalie_step_attack(goalie_t *boss, goalie_shot_t *shots, int shot_count,
                               const int *tiles, int cols, int rows)
{
    float boss_center_x = boss->x + (float)(GOALIE_WIDTH_TILES * TILE_SIZE) * 0.5f;
    float floor_y = boss->y + (float)(GOALIE_HEIGHT_TILES * TILE_SIZE);
    float front_x = boss_center_x + (float)boss->attack_dir * 16.0f;

    if (boss->attack_type == GOALIE_ATTACK_EXAM) {
        if (!boss->fired_primary) {
            boss->fired_primary = true;
            /* Start Exam above the arena and drop down the warned column. */
            float drop_y = floor_y - GOALIE_EXAM_DROP_HEIGHT;
            if (drop_y < TILE_SIZE * 0.5f) {
                drop_y = TILE_SIZE * 0.5f;
            }
            int drop_col = (int)(boss->attack_target_x / TILE_SIZE);
            int drop_row = (int)(drop_y / TILE_SIZE);
            while (drop_row < rows - 1 && drop_col >= 0 && drop_col < cols &&
                   tiles[drop_row * cols + drop_col] == TILE_SOLID) {
                drop_row++;
                drop_y = (float)(drop_row * TILE_SIZE) + TILE_SIZE * 0.5f;
            }
            Vector2 pos = { boss->attack_target_x, drop_y };
            Vector2 vel = { 0.0f, GOALIE_EXAM_SPEED };
            goalie_spawn_shot(shots, shot_count, pos, vel,
                              goalie_shot_size(GOALIE_SHOT_EXAM), GOALIE_SHOT_EXAM);
        }
    } else if (boss->attack_type == GOALIE_ATTACK_MP_PROJECT) {
        /* Low sweep: MP leads, then PROJECT follows right behind at jump height. */
        float low_y = floor_y - 20.0f;
        Vector2 vel = { (float)boss->attack_dir * GOALIE_MP_SPEED, 0.0f };
        if (!boss->fired_primary) {
            boss->fired_primary = true;
            goalie_spawn_shot(shots, shot_count, (Vector2){ front_x, low_y }, vel,
                              goalie_shot_size(GOALIE_SHOT_MP), GOALIE_SHOT_MP);
        }
        if (!boss->fired_secondary && boss->attack_elapsed >= GOALIE_MP_FOLLOWUP_DELAY) {
            boss->fired_secondary = true;
            goalie_spawn_shot(shots, shot_count, (Vector2){ front_x, low_y }, vel,
                              goalie_shot_size(GOALIE_SHOT_PROJECT), GOALIE_SHOT_PROJECT);
        }
    } else {
        /* High sweep: two staggered QUIZ shots pass cleanly above standing Lee. */
        Vector2 vel = { (float)boss->attack_dir * GOALIE_QUIZ_SPEED, 0.0f };
        if (!boss->fired_primary) {
            boss->fired_primary = true;
            goalie_spawn_shot(shots, shot_count, (Vector2){ front_x, floor_y - 84.0f }, vel,
                              goalie_shot_size(GOALIE_SHOT_QUIZ), GOALIE_SHOT_QUIZ);
        }
        if (!boss->fired_secondary && boss->attack_elapsed >= GOALIE_QUIZ_FOLLOWUP_DELAY) {
            boss->fired_secondary = true;
            goalie_spawn_shot(shots, shot_count, (Vector2){ front_x, floor_y - 104.0f }, vel,
                              goalie_shot_size(GOALIE_SHOT_QUIZ), GOALIE_SHOT_QUIZ);
        }
    }
}

/*
 * Purpose: Advance the boss state machine (patrol -> warning -> attack ->
 *          recovery) and move any active boss projectiles.
 * Parameters: boss (by address, modified), shots (by address, modified),
 *             shot_count (by value), tiles (by address, read only),
 *             cols, rows, dt (by value).
 * Returns: nothing.
 */
void goalie_update(goalie_t *boss, goalie_shot_t *shots, int shot_count,
                   const int *tiles, int cols, int rows, float dt)
{
    if (boss == NULL) {
        return;
    }

    if (!boss->alive) {
        goalie_clear_shots(shots, shot_count);
        return;
    }
    if (dt <= 0.0f || tiles == NULL || cols <= 0 || rows <= 0) {
        return;
    }

    /* Always advance active shots even as phases transition. */
    for (int i = 0; i < shot_count; i++) {
        if (shots != NULL && shots[i].active) {
            goalie_move_shot(&shots[i], tiles, cols, rows, dt);
        }
    }

    float boss_center_x = boss->x + (float)(GOALIE_WIDTH_TILES * TILE_SIZE) * 0.5f;
    bool player_in_range = !boss->has_target_x ||
                           fabsf(boss->target_x - boss_center_x) <= GOALIE_ENGAGE_RANGE;

    if (boss->phase == GOALIE_PHASE_PATROL) {
        goalie_move(boss, dt);
        if (!player_in_range) {
            return;
        }
        boss->fire_timer -= dt;
        if (boss->fire_timer <= 0.0f) {
            goalie_begin_warning(boss, cols);
        }
    } else if (boss->phase == GOALIE_PHASE_WARNING) {
        boss->fire_timer -= dt;
        if (boss->fire_timer <= 0.0f) {
            boss->phase = GOALIE_PHASE_ATTACK;
            boss->fire_timer = GOALIE_ATTACK_DURATION;
            boss->attack_elapsed = 0.0f;
            goalie_step_attack(boss, shots, shot_count, tiles, cols, rows);
        }
    } else if (boss->phase == GOALIE_PHASE_ATTACK) {
        boss->attack_elapsed += dt;
        goalie_step_attack(boss, shots, shot_count, tiles, cols, rows);
        boss->fire_timer -= dt;
        if (boss->fire_timer <= 0.0f) {
            /* Clear lingering shots so the recovery window is safely readable. */
            goalie_clear_shots(shots, shot_count);
            boss->phase = GOALIE_PHASE_RECOVERY;
            boss->fire_timer = GOALIE_RECOVERY_DURATION;
            boss->facing = goalie_aim_direction(boss);
        }
    } else {
        /* Recovery window: pause so Lee can land grounded toothpaste shots. */
        boss->fire_timer -= dt;
        if (boss->fire_timer <= 0.0f) {
            boss->attack_type = (goalie_attack_t)((boss->attack_type + 1) % 3);
            boss->phase = GOALIE_PHASE_PATROL;
            boss->fire_timer = GOALIE_PATROL_DURATION;
        }
    }
}

/*
 * Purpose: Report whether Lee's rectangle touches the living boss's body.
 * Parameters: boss (by address, read only), player (by value).
 * Returns: true on overlap while boss is alive, false otherwise.
 */
bool goalie_touches_player(const goalie_t *boss, Rectangle player)
{
    return boss != NULL && boss->alive && CheckCollisionRecs(goalie_bounds(boss), player);
}

/*
 * Purpose: Check active boss projectiles against Lee, deactivating any hit shot.
 * Parameters: shots (by address, modified), shot_count (by value), player (by value).
 * Returns: true if at least one boss shot hit Lee this frame, false otherwise.
 */
bool goalie_shots_hit_player(goalie_shot_t *shots, int shot_count, Rectangle player)
{
    if (shots == NULL) {
        return false;
    }

    bool hit = false;
    for (int i = 0; i < shot_count; i++) {
        if (!shots[i].active) {
            continue;
        }
        bool collided = false;
        if (shots[i].size.x > 0.0f && shots[i].size.y > 0.0f) {
            Rectangle shot_box = {
                shots[i].position.x - shots[i].size.x * 0.5f,
                shots[i].position.y - shots[i].size.y * 0.5f,
                shots[i].size.x,
                shots[i].size.y
            };
            collided = CheckCollisionRecs(shot_box, player);
        } else {
            collided = CheckCollisionCircleRec(shots[i].position,
                                               GOALIE_FALLBACK_SHOT_RADIUS, player);
        }
        if (collided) {
            shots[i].active = false;
            hit = true;
        }
    }
    return hit;
}

/*
 * Purpose: Apply damage from active player toothpaste projectiles that hit
 *          the living boss, marking it defeated at 0 HP.
 * Parameters: boss (by address, modified), shots (by address, modified),
 *             shot_count (by value), shot_was_active (by address, read only).
 * Returns: nothing.
 */
void goalie_take_player_shots(goalie_t *boss, projectile_t *shots, int shot_count,
                              const bool *shot_was_active)
{
    if (boss == NULL || shots == NULL || !boss->alive) {
        return;
    }

    Rectangle box = goalie_bounds(boss);
    for (int i = 0; i < shot_count; i++) {
        if (shot_was_active != NULL && !shot_was_active[i]) {
            continue;
        }
        if (CheckCollisionPointRec(shots[i].position, box)) {
            shots[i].remaining = 0.0f;
            boss->hp--;
            if (boss->hp <= 0) {
                boss->hp = 0;
                boss->alive = false;
                return;
            }
        }
    }
}

/*
 * Purpose: Provide a short telegraph string for the HUD during warnings,
 *          attacks, and the open toothpaste recovery window.
 * Parameters: boss (by address, read only).
 * Returns: static read-only telegraph string (empty string if none).
 */
const char *goalie_get_telegraph(const goalie_t *boss)
{
    if (boss == NULL || !boss->alive) {
        return "";
    }

    if (boss->phase == GOALIE_PHASE_RECOVERY) {
        return "OPEN: SHOOT!";
    }
    if (boss->phase != GOALIE_PHASE_WARNING && boss->phase != GOALIE_PHASE_ATTACK) {
        return "";
    }

    switch (boss->attack_type) {
        case GOALIE_ATTACK_EXAM:
            return "EXAM: SIDESTEP!";
        case GOALIE_ATTACK_MP_PROJECT:
            return "MP PROJECT: JUMP!";
        case GOALIE_ATTACK_QUIZ:
            return "QUIZ: STAY LOW!";
        default:
            return "";
    }
}

/*
 * Purpose: Report whether the professor is currently paused in the open
 *          recovery window for toothpaste shots.
 * Parameters: boss (by address, read only).
 * Returns: true while alive and in GOALIE_PHASE_RECOVERY, false otherwise.
 */
bool goalie_in_recovery(const goalie_t *boss)
{
    return boss != NULL && boss->alive && boss->phase == GOALIE_PHASE_RECOVERY;
}

/*
 * Purpose: Draw the warning zone on the arena floor/air during the telegraph
 *          phase so the player knows whether to sidestep, jump, or stay low.
 * Parameters: boss (by address, read only).
 * Returns: nothing.
 */
static void goalie_draw_warning(const goalie_t *boss)
{
    if (!boss->alive || boss->phase != GOALIE_PHASE_WARNING) {
        return;
    }

    const Color warn_fill = Fade((Color){ 179, 58, 43, 255 }, 0.24f);
    const Color warn_line = (Color){ 179, 58, 43, 255 };
    const Color warn_bg = (Color){ 240, 231, 205, 255 };

    float boss_center_x = boss->x + (float)(GOALIE_WIDTH_TILES * TILE_SIZE) * 0.5f;
    float floor_y = boss->y + (float)(GOALIE_HEIGHT_TILES * TILE_SIZE);

    if (boss->attack_type == GOALIE_ATTACK_EXAM) {
        float col_x = boss->attack_target_x - GOALIE_EXAM_COLUMN_W * 0.5f;
        float col_top = floor_y - GOALIE_EXAM_DROP_HEIGHT;
        Rectangle col_rect = { col_x, col_top, GOALIE_EXAM_COLUMN_W, GOALIE_EXAM_DROP_HEIGHT };
        DrawRectangleRec(col_rect, warn_fill);
        DrawRectangleLinesEx(col_rect, 2.0f, warn_line);
        DrawRectangle((int)col_x + 4, (int)col_top + 6, 48, 18, warn_bg);
        DrawText("EXAM!", (int)col_x + 8, (int)col_top + 8, 12, warn_line);
    } else {
        bool is_low = (boss->attack_type == GOALIE_ATTACK_MP_PROJECT);
        float lane_top = is_low ? (floor_y - 34.0f) : (floor_y - 114.0f);
        float lane_h = is_low ? 30.0f : 40.0f;
        float lane_x = boss->attack_dir < 0
                       ? (boss_center_x - GOALIE_WARN_LANE_LENGTH)
                       : boss_center_x;
        Rectangle lane = { lane_x, lane_top, GOALIE_WARN_LANE_LENGTH, lane_h };
        DrawRectangleRec(lane, warn_fill);
        DrawRectangleLinesEx(lane, 2.0f, warn_line);

        const char *label = is_low ? "JUMP!" : "STAY LOW!";
        int label_x = (int)(boss_center_x + (float)boss->attack_dir * 72.0f) - 28;
        DrawRectangle(label_x - 4, (int)lane_top - 18, 76, 16, warn_bg);
        DrawText(label, label_x, (int)lane_top - 16, 12, warn_line);
    }
}

/*
 * Purpose: Draw the professor sprite (run sheet while patrolling, idle pose
 *          during attacks/recovery) and overhead phase/HP indicators.
 * Parameters: boss (by address, read only).
 * Returns: nothing.
 */
static void goalie_draw_boss(const goalie_t *boss)
{
    if (!boss->alive) {
        return;
    }

    Rectangle box = goalie_bounds(boss);
    bool use_run = (boss->phase == GOALIE_PHASE_PATROL && boss->left != boss->right &&
                    boss->sprites.professor_run.id > 0);
    Texture2D tex = use_run ? boss->sprites.professor_run : boss->sprites.professor_idle;

    Color tint = WHITE;
    if (boss->phase == GOALIE_PHASE_WARNING) {
        tint = (Color){ 255, 232, 200, 255 };
    } else if (boss->phase == GOALIE_PHASE_RECOVERY) {
        tint = (Color){ 215, 255, 225, 255 };
    }

    if (tex.id > 0) {
        int frames = use_run ? GOALIE_RUN_FRAMES : 1;
        float frame_w = (float)tex.width / (float)frames;
        int frame_idx = use_run ? (boss->anim_frame % frames) : 0;
        Rectangle src = {
            (float)frame_idx * frame_w,
            0.0f,
            frame_w * (float)(boss->facing >= 0 ? 1 : -1),
            (float)tex.height
        };
        DrawTexturePro(tex, src, box, (Vector2){ 0.0f, 0.0f }, 0.0f, tint);
    } else {
        DrawRectangleRec(box, DARKGRAY);
        DrawRectangleLinesEx(box, 1.0f, BLACK);
    }

    /* Draw world HP pips and a short overhead badge for warning or recovery. */
    for (int i = 0; i < boss->hp; i++) {
        DrawRectangle((int)box.x + 7 + i * 10, (int)box.y - 10, 8, 5, RED);
    }

    if (boss->phase == GOALIE_PHASE_RECOVERY) {
        DrawRectangle((int)box.x + 4, (int)box.y - 28, 56, 15, (Color){ 240, 231, 205, 255 });
        DrawText("OPEN!", (int)box.x + 12, (int)box.y - 26, 12, DARKGREEN);
    } else if (boss->phase == GOALIE_PHASE_WARNING) {
        DrawRectangle((int)box.x + 18, (int)box.y - 28, 28, 15, (Color){ 240, 231, 205, 255 });
        DrawText("!!", (int)box.x + 27, (int)box.y - 26, 12, RED);
    }
}

/*
 * Purpose: Draw one active boss projectile using its matching hazard sprite
 *          on a high-contrast paper slip card.
 * Parameters: boss (by address, read only), shot (by address, read only).
 * Returns: nothing.
 */
static void goalie_draw_shot(const goalie_t *boss, const goalie_shot_t *shot)
{
    Vector2 size = (shot->size.x > 0.0f && shot->size.y > 0.0f)
                   ? shot->size
                   : (Vector2){ 40.0f, 16.0f };
    Rectangle card = {
        shot->position.x - (size.x + 6.0f) * 0.5f,
        shot->position.y - (size.y + 4.0f) * 0.5f,
        size.x + 6.0f,
        size.y + 4.0f
    };

    DrawRectangleRec(card, (Color){ 240, 231, 205, 255 });
    DrawRectangleLinesEx(card, 1.0f, (Color){ 179, 58, 43, 255 });

    Texture2D tex = { 0 };
    const char *fallback = "EXAM";
    switch (shot->kind) {
        case GOALIE_SHOT_EXAM:
            tex = boss->sprites.exam;
            fallback = "EXAM";
            break;
        case GOALIE_SHOT_MP:
            tex = boss->sprites.mp;
            fallback = "MP";
            break;
        case GOALIE_SHOT_PROJECT:
            tex = boss->sprites.project;
            fallback = "PROJECT";
            break;
        case GOALIE_SHOT_QUIZ:
            tex = boss->sprites.quiz;
            fallback = "QUIZ";
            break;
    }

    if (tex.id > 0) {
        Rectangle src = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
        Rectangle dst = {
            shot->position.x - size.x * 0.5f,
            shot->position.y - size.y * 0.5f,
            size.x,
            size.y
        };
        DrawTexturePro(tex, src, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
    } else {
        DrawText(fallback, (int)card.x + 4, (int)card.y + 4, 10, RED);
    }
}

/*
 * Purpose: Render the warning telegraph zone, the professor boss, and all
 *          active Exam / MP / Project / Quiz attack sprites.
 * Parameters: boss (by address, read only), shots (by address, read only),
 *             shot_count (by value).
 * Returns: nothing.
 */
void goalie_draw(const goalie_t *boss, const goalie_shot_t *shots, int shot_count)
{
    if (boss == NULL) {
        return;
    }

    goalie_draw_warning(boss);
    goalie_draw_boss(boss);

    if (shots == NULL) {
        return;
    }
    for (int i = 0; i < shot_count; i++) {
        if (shots[i].active) {
            goalie_draw_shot(boss, &shots[i]);
        }
    }
}

/*
 * Purpose: Deactivate all boss projectiles in the volley pool on boss defeat
 *          or stage reset.
 * Parameters: shots (by address, modified), shot_count (by value).
 * Returns: nothing.
 */
void goalie_clear_shots(goalie_shot_t *shots, int shot_count)
{
    if (shots == NULL) {
        return;
    }

    for (int i = 0; i < shot_count; i++) {
        shots[i].active = false;
    }
}
