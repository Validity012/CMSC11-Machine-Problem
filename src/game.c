#include "game.h"
#include "audio.h"
#include "menu.h"
#include "paths.h"
#include "bubble.h"
#include "player.h"
#include "raylib.h"
#include "save.h"
#include "stage1_library.h"

#include <stddef.h>

/* Stage markers: M walker, o bubble, U towel, p toothpaste, G goalie. */
static void spawn_stage_objects(game_t *game) {
    int map_w = stage1_library_get_width();
    int map_h = stage1_library_get_height();

    game->walker_count = 0;
    game->bubble_count = 0;
    game->towel_placed = false;
    game->toothpaste_placed = false;
    game->goalie_placed = false;
    goalie_clear_shots(game->goalie_shots, GOALIE_MAX_SHOTS);
    for (int i = 0; i < PROJECTILE_SLOTS; i++) {
        game->shots[i].remaining = 0.0f;
    }
    bool found_goalie_marker = false;
    for (int row = 0; row < map_h; row++) {
        for (int col = 0; col < map_w; col++) {
            char tile = stage1_library_get_char(col, row);
            if (tile == 'o' && game->tiles[row * map_w + col] != TILE_SOLID) {
                game->bubble_centers[game->bubble_count++] = (Vector2){
                    (col + 0.5f) * TILE_SIZE, (row + 0.5f) * TILE_SIZE
                };
            } else if (tile == 'M' && game->walker_count < STAGE1_MAX_WALKERS &&
                       walker_spawn(&game->walkers[game->walker_count], game->tiles,
                                    map_w, map_h, col, row)) {
                game->walker_count++;
            } else if (tile == 'U' && !game->towel_placed &&
                       game->tiles[row * map_w + col] != TILE_SOLID) {
                game->towel_position = (Vector2){
                    (float)(col * TILE_SIZE), (float)(row * TILE_SIZE)
                };
                game->towel_placed = true;
            } else if (tile == 'p' && !game->toothpaste_placed &&
                       game->tiles[row * map_w + col] != TILE_SOLID) {
                game->toothpaste_position = (Vector2){
                    (float)(col * TILE_SIZE), (float)(row * TILE_SIZE)
                };
                game->toothpaste_placed = true;
            } else if (tile == 'G' && !found_goalie_marker) {
                found_goalie_marker = true;
                int bottom_row = row;
                while (bottom_row + 1 < map_h &&
                       stage1_library_get_char(col, bottom_row + 1) == 'G') {
                    bottom_row++;
                }
                game->goalie_placed = goalie_spawn(&game->goalie, game->tiles,
                                                   map_w, map_h,
                                                   col, bottom_row);
            }
        }
    }
}

/* Advance existing shots and start a new one after the player's cooldown. */
static void update_projectiles(game_t *game, float dt) {
    int map_w = stage1_library_get_width();
    int map_h = stage1_library_get_height();
    projectile_t *free_slot = NULL;

    for (int i = 0; i < PROJECTILE_SLOTS; i++) {
        projectile_t *shot = &game->shots[i];
        projectile_update(shot, game->tiles, map_w, map_h,
                          game->walkers, game->walker_count, dt);
        if (shot->remaining == 0.0f && free_slot == NULL) {
            free_slot = shot;
        }
    }
    if (game->player.shot_fired && free_slot != NULL) {
        projectile_fire(free_slot, &game->player);
    }
}

/* Move each walker and report if any of them hit Lee. */
static bool update_walkers(game_t *game, float old_x, float old_y, float dt) {
    bool hit = false;
    for (int i = 0; i < game->walker_count; i++) {
        walker_t *walker = &game->walkers[i];
        walker_update(walker, dt);
        if (walker_contact(walker, &game->player, old_x, old_y) == WALKER_HIT_PLAYER) {
            hit = true;
        }
    }
    return hit;
}

/* Enter the menu and refresh its save availability and best time. */
static void show_menu(game_t *game) {
    game->current_state = STATE_MENU;
    init_menu(save_exists());
}

/* Read the save before replacing the current run. */
static bool read_saved_run(save_data_t *saved) {
    if (save_read(saved)) {
        return true;
    }
    TraceLog(LOG_WARNING, "Could not read the saved run.");
    return false;
}

/* Remove a saved run that was completed or replaced. */
static void clear_saved_run(void) {
    if (!save_clear()) {
        TraceLog(LOG_WARNING, "Could not clear the saved run.");
    }
}

/* Spawn Stage 1 entities and apply saved progress when resuming a run. */
static void prepare_run(game_t *game, const save_data_t *saved) {
    player_t *player = &game->player;
    player_init(player, game->stage1_spawn.x, game->stage1_spawn.y);
    spawn_stage_objects(game);
    game->level = stage1_library_get_level();
    game->elapsed = 0.0f;
    game->exit_latched = false;
    if (saved != NULL) {
        game->elapsed = saved->elapsed;
        player->hearts = saved->hearts;
        player->lives = saved->lives;
        player->bubbles = saved->bubbles;
        player->has_towel = saved->has_towel;
        player->has_toothpaste = saved->has_toothpaste;
        player->has_soap = saved->has_soap;
    }
}

/* Load the next level and keep the run's hearts, lives, bubbles, and items. */
static bool game_load_level(game_t *game, int level) {
    if (level < 1 || level > GAME_LEVEL_COUNT) {
        return false;
    }
    if (!stage1_library_load(level, game->tiles, &game->stage1_spawn)) {
        return false;
    }
    game->level = level;
    game->exit_latched = false;
    spawn_stage_objects(game);
    player_enter_level(&game->player, game->stage1_spawn.x, game->stage1_spawn.y);
    return true;
}

/* Save the run's progress, not its position or the enemies' state. */
static bool save_run(const game_t *game) {
    const player_t *player = &game->player;
    const save_data_t saved = {
        .level = game->level,
        .hearts = player->hearts,
        .lives = player->lives,
        .bubbles = player->bubbles,
        .elapsed = game->elapsed,
        .has_towel = player->has_towel,
        .has_toothpaste = player->has_toothpaste,
        .has_soap = player->has_soap,
    };
    if (!save_write(&saved)) {
        TraceLog(LOG_WARNING, "Could not save the current run.");
        return false;
    }
    return true;
}

/* Load Stage 1 and either resume the launcher save or open the menu. */
void game_init(game_t *game, bool continue_saved) {
    audio_init();
    game->exit_requested = false;
    game->save_error_timer = 0.0f;
    game->bubble_texture = LoadTexture(asset_path("sprites/collectible/bubble.png"));
    stage1_library_init(game->tiles, &game->stage1_spawn);

    save_data_t saved;
    const bool resumed = continue_saved && read_saved_run(&saved);
    if (!continue_saved) {
        clear_saved_run();
    }
    if (resumed && saved.level != stage1_library_get_level()) {
        if (!stage1_library_load(saved.level, game->tiles, &game->stage1_spawn)) {
            TraceLog(LOG_WARNING, "Saved level %d is unavailable; using level 1.",
                     saved.level);
        }
    }
    prepare_run(game, resumed ? &saved : NULL);
    if (resumed) {
        game->current_state = STATE_GAMEPLAY;
    } else {
        show_menu(game);
    }
}

/* Handle the menu or advance the player, enemies, and hazards one frame. */
void game_update(game_t *game) {
    audio_update();
    switch (game->current_state) {
        case STATE_MENU: {
            MenuAction action = update_menu();
            if (action == MENU_PLAY || action == MENU_CONTINUE) {
                save_data_t saved;
                const bool continuing = action == MENU_CONTINUE;
                if (continuing && !read_saved_run(&saved)) {
                    show_menu(game);
                    break;
                }
                if (!continuing) {
                    clear_saved_run();
                }
                stage1_library_cleanup();
                stage1_library_init(game->tiles, &game->stage1_spawn);
                if (continuing && saved.level != stage1_library_get_level() &&
                    !stage1_library_load(saved.level, game->tiles,
                                         &game->stage1_spawn)) {
                    TraceLog(LOG_WARNING,
                             "Saved level %d is unavailable; using level 1.",
                             saved.level);
                }
                prepare_run(game, continuing ? &saved : NULL);
                game->current_state = STATE_GAMEPLAY;
            } else if (action == MENU_EXIT) {
                game->exit_requested = true;
            }
            break;
        }

        case STATE_GAMEPLAY: {
            float dt = GetFrameTime();

            if (game->save_error_timer > 0.0f) {
                game->save_error_timer -= dt;
            }
            if (IsKeyPressed(KEY_ESCAPE)) {
                if (save_run(game)) {
                    show_menu(game);
                } else {
                    game->save_error_timer = 2.5f;
                }
                break;
            }

            if (dt > 0.05f) {
                dt = 0.05f;
            }
            game->elapsed += dt;

            int map_w = stage1_library_get_width();
            int map_h = stage1_library_get_height();

            player_t *player = &game->player;
            float old_x = player->x;
            float old_y = player->y;
            player_input_t input;
            player_read_input(&input);
            player_update(player, &input, game->tiles, map_w, map_h, dt);

            bool shot_was_active[PROJECTILE_SLOTS];
            for (int i = 0; i < PROJECTILE_SLOTS; i++) {
                shot_was_active[i] = game->shots[i].remaining > 0.0f;
            }
            update_projectiles(game, dt);
            bool walker_hit = update_walkers(game, old_x, old_y, dt);
            bool goalie_hit = false;
            if (game->goalie_placed) {
                goalie_take_player_shots(&game->goalie, game->shots, PROJECTILE_SLOTS,
                                         shot_was_active);
                goalie_update(&game->goalie, game->goalie_shots, GOALIE_MAX_SHOTS,
                              game->tiles, map_w, map_h, dt);
                Rectangle lee = { player->x, player->y, PLAYER_WIDTH, PLAYER_HEIGHT };
                bool shot_hit = goalie_shots_hit_player(game->goalie_shots,
                                                        GOALIE_MAX_SHOTS, lee);
                goalie_hit = shot_hit || goalie_touches_player(&game->goalie, lee);
            }
            bubbles_collect(game->bubble_centers, &game->bubble_count, player);
            if (game->towel_placed && !player->has_towel) {
                player_try_pick_up_towel(player, game->towel_position.x,
                                         game->towel_position.y);
            }
            if (game->toothpaste_placed && !player->has_toothpaste) {
                projectile_pick_up_toothpaste(player, game->toothpaste_position);
            }
            bool hazard_hit = stage1_library_update(player, dt);
            bool fell = player_fell(player, game->tiles, map_w, map_h);
            int prev_lives = player->lives;
            if (player_update_health(player, walker_hit || goalie_hit || hazard_hit, fell,
                                     game->stage1_spawn.x, game->stage1_spawn.y)) {
                if (!scores_add(game->elapsed, player->bubbles)) {
                    TraceLog(LOG_WARNING, "Could not save the final score.");
                }
                clear_saved_run();
                show_menu(game);
            } else if (player->lives < prev_lives) {
                stage1_library_reset();
            }

            if (stage1_library_player_at_exit(player)) {
                if (!game->exit_latched) {
                    game->exit_latched = true;
                    if (game->level < GAME_LEVEL_COUNT) {
                        if (!game_load_level(game, game->level + 1)) {
                            TraceLog(LOG_WARNING,
                                     "Level %d is not available yet.",
                                     game->level + 1);
                        }
                    }
                }
            } else {
                game->exit_latched = false;
            }
            break;
        }
    }
}

/* Draw world objects that do not have a sprite. */
static void draw_walkers_and_pickups(const game_t *game) {
    for (int i = 0; i < game->walker_count; i++) {
        if (game->walkers[i].alive) {
            DrawRectangleRec(walker_bounds(&game->walkers[i]), BROWN);
        }
    }
    if (game->towel_placed && !game->player.has_towel) {
        Vector2 pos = game->towel_position;
        DrawRectangle((int)pos.x + 4, (int)pos.y + 9, 24, 14, SKYBLUE);
    }
    if (game->toothpaste_placed && !game->player.has_toothpaste) {
        Vector2 pos = game->toothpaste_position;
        DrawRectangle((int)pos.x + 5, (int)pos.y + 11, 17, 10, LIME);
        DrawRectangle((int)pos.x + 22, (int)pos.y + 13, 5, 6, WHITE);
    }
}

/* Draw the current menu or the existing Stage 1 presentation. */
void game_draw(const game_t *game) {
    BeginDrawing();

    switch (game->current_state) {
        case STATE_MENU:
            ClearBackground(RAYWHITE);
            draw_menu();
            break;

        case STATE_GAMEPLAY:
            ClearBackground((Color){ 235, 226, 210, 255 });

            BeginMode2D(stage1_library_get_camera());
                stage1_library_render(&game->player);
                bubbles_draw(game->bubble_texture, game->bubble_centers, game->bubble_count);
                draw_walkers_and_pickups(game);
                for (int i = 0; i < PROJECTILE_SLOTS; i++) {
                    projectile_draw(&game->shots[i]);
                }
                if (game->goalie_placed) {
                    goalie_draw(&game->goalie, game->goalie_shots, GOALIE_MAX_SHOTS);
                }
            EndMode2D();

            /* HUD strip over the top of the map. */
            DrawRectangle(0, 0, 1280, 56, Fade(BLACK, 0.55f));
            DrawText(TextFormat("Hearts: %d   Lives: %d   Bubbles: %d",
                                game->player.hearts, game->player.lives, game->player.bubbles),
                     16, 8, 20, WHITE);
            DrawText("Arrows/WASD move   Shift run   Space jump   X shoot   Q stomp   E ladder   Esc menu",
                     16, 32, 16, LIGHTGRAY);
            if (game->save_error_timer > 0.0f) {
                DrawText("Save failed - staying in game", 16, 60, 16, RED);
            }
            break;
    }

    EndDrawing();
}

/* Tell the window loop if Exit was selected. */
bool game_should_exit(const game_t *game) {
    return game->exit_requested;
}

/* Release the textures owned by the game and Stage 1. */
void game_cleanup(game_t *game) {
    if (game->current_state == STATE_GAMEPLAY) {
        save_run(game);
    }
    UnloadTexture(game->bubble_texture);
    stage1_library_cleanup();
    audio_cleanup();
}
