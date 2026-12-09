#include "game.h"
#include "audio.h"
#include "menu.h"
#include "paths.h"
#include "bubble.h"
#include "player.h"
#include "raylib.h"
#include "save.h"
#include "stage1_library.h"
#include "ui.h"

#include <stddef.h>

/* Restore the encounters, keeping collected bubbles and items on life loss. */
static void spawn_stage_objects(game_t *game, bool spawn_collectibles) {
    int map_w = stage1_library_get_width();
    int map_h = stage1_library_get_height();

    game->walker_count = 0;
    if (spawn_collectibles) {
        game->bubble_count = 0;
        game->towel_placed = false;
        game->toothpaste_placed = false;
        game->soap_placed = false;
    }
    game->goalie_placed = false;
    goalie_clear_shots(game->goalie_shots, GOALIE_MAX_SHOTS);
    for (int i = 0; i < PROJECTILE_SLOTS; i++) {
        game->shots[i].remaining = 0.0f;
    }
    bool found_goalie_marker = false;
    for (int row = 0; row < map_h; row++) {
        for (int col = 0; col < map_w; col++) {
            char tile = stage1_library_get_char(col, row);
            if (tile == 'M' && game->walker_count < STAGE1_MAX_WALKERS &&
                walker_spawn(&game->walkers[game->walker_count], game->tiles,
                             map_w, map_h, col, row)) {
                game->walker_count++;
            } else if (spawn_collectibles &&
                       (tile == 'o' || tile == 'U' || tile == 'p' || tile == 's') &&
                       game->tiles[row * map_w + col] != TILE_SOLID) {
                Vector2 position = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE) };
                if (tile == 'o') {
                    game->bubble_centers[game->bubble_count++] = (Vector2){
                        position.x + TILE_SIZE / 2.0f, position.y + TILE_SIZE / 2.0f
                    };
                } else if (tile == 'U' && !game->towel_placed) {
                    game->towel_position = position;
                    game->towel_placed = true;
                } else if (tile == 'p' && !game->toothpaste_placed) {
                    game->toothpaste_position = position;
                    game->toothpaste_placed = true;
                } else if (tile == 's' && !game->soap_placed) {
                    game->soap_position = position;
                    game->soap_placed = true;
                }
            }
            if (tile == 'G' && !found_goalie_marker) {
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
    init_menu(save_is_valid());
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

/* Start tracking a floor and save the progress Lee entered with. */
static void begin_floor(game_t *game) {
    game->level = stage1_library_get_level();
    game->floor_entry_player = game->player;
    game->floor_elapsed = 0.0f;
    game->save_error_timer = 0.0f;
    game->level_clear_error_timer = 0.0f;
    spawn_stage_objects(game, true);
    game->current_state = STATE_GAMEPLAY;
}

/* Start a fresh run or restore progress from a saved run. */
static bool start_run(game_t *game, const save_data_t *saved) {
    int level = saved != NULL ? saved->level : 1;
    if (!stage1_library_load(level, game->tiles, &game->stage1_spawn)) {
        return false;
    }

    player_t *player = &game->player;
    player_init(player, game->stage1_spawn.x, game->stage1_spawn.y);
    game->elapsed = 0.0f;
    if (saved != NULL) {
        game->elapsed = saved->elapsed;
        player->hearts = saved->hearts;
        player->lives = saved->lives;
        player->bubbles = saved->bubbles;
        player->has_towel = saved->has_towel;
        player->has_toothpaste = saved->has_toothpaste;
        player->has_soap = saved->has_soap;
    }
    begin_floor(game);
    return true;
}

/* Load the next level and keep the run's hearts, lives, bubbles, and items. */
static bool game_load_level(game_t *game, int level) {
    if (!stage1_library_load(level, game->tiles, &game->stage1_spawn)) {
        return false;
    }
    player_enter_level(&game->player, game->stage1_spawn.x, game->stage1_spawn.y);
    begin_floor(game);
    return true;
}

/* A manual restart restores the whole floor, not just the encounters. */
static void restart_floor(game_t *game) {
    stage1_library_reset();
    game->player = game->floor_entry_player;
    begin_floor(game);
}

/* Collect the item and boss facts that the campaign rules need. */
static campaign_progress_t game_progress(const game_t *game) {
    campaign_progress_t progress = {
        .has_towel = game->player.has_towel,
        .has_toothpaste = game->player.has_toothpaste,
        .has_soap = game->player.has_soap,
        .goalie_placed = game->goalie_placed,
        .goalie_alive = game->goalie_placed && game->goalie.alive,
    };
    return progress;
}

/* Ask the campaign rules whether this floor's door opens, advances, or wins. */
static campaign_exit_t game_exit_result(const game_t *game) {
    campaign_progress_t progress = game_progress(game);
    return campaign_check_exit(game->level, &progress);
}

/* The ending state prevents the same win from recording another score. */
static void finish_run(game_t *game) {
    game->current_state = STATE_ENDING;
    if (!scores_add(game->elapsed, game->player.bubbles)) {
        TraceLog(LOG_WARNING, "Could not save the final score.");
    }
    clear_saved_run();
}

/* Save the run's progress, not its position or the enemies' state. */
static bool save_run(const game_t *game) {
    const player_t *player = &game->player;
    const save_data_t saved = {
        .level = game->level + (game->current_state == STATE_LEVEL_CLEAR),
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
    game->goalie = (goalie_t){ 0 }; /* No window textures are loaded yet. */
    game->save_error_timer = 0.0f;
    game->level_clear_error_timer = 0.0f;
    game->bubble_texture = LoadTexture(asset_path("sprites/collectible/bubble.png"));
    stage1_library_init(game->tiles, &game->stage1_spawn);

    save_data_t saved;
    if (continue_saved) {
        // A Continue that cannot load falls back to the menu, not a half-run.
        if (read_saved_run(&saved) && start_run(game, &saved)) {
            return;
        }
    } else {
        // New Game replaces any old save only after the player asks for it.
        clear_saved_run();
    }
    show_menu(game);
}

/* Either Enter key advances a results screen. */
static bool enter_pressed(void) {
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
}

/* Both pause keys toggle between play and pause. */
static bool pause_pressed(void) {
    return IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE);
}

/* Handle the menu or advance the player, enemies, and hazards one frame. */
void game_update(game_t *game) {
    audio_update();
    switch (game->current_state) {
        case STATE_MENU: {
            MenuAction action = update_menu();
            if (action == MENU_PLAY) {
                if (start_run(game, NULL)) {
                    clear_saved_run();
                }
            } else if (action == MENU_CONTINUE) {
                save_data_t saved;
                if (!read_saved_run(&saved) || !start_run(game, &saved)) {
                    show_menu(game);
                }
            } else if (action == MENU_EXIT) {
                game->exit_requested = true;
            }
            break;
        }

        case STATE_GAMEPLAY: {
            if (pause_pressed()) {
                game->current_state = STATE_PAUSED;
                break;
            }

            float dt = GetFrameTime();

            if (dt > 0.05f) {
                dt = 0.05f;
            }
            game->elapsed += dt;
            game->floor_elapsed += dt;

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
                // The boss only starts attacking after it knows where Lee is.
                goalie_set_target_x(&game->goalie, player->x + PLAYER_WIDTH * 0.5f);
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
            if (game->soap_placed && !player->has_soap) {
                player_try_pick_up_soap(player, game->soap_position);
            }
            bool hazard_hit = stage1_library_update(player, dt);
            bool fell = player_fell(player, game->tiles, map_w, map_h);
            int prev_lives = player->lives;
            bool out_of_lives = player_update_health(player, walker_hit || goalie_hit || hazard_hit,
                                                      fell, game->stage1_spawn.x, game->stage1_spawn.y);
            if (player->lives < prev_lives) {
                stage1_library_reset();
                spawn_stage_objects(game, false);
            }
            if (out_of_lives) {
                clear_saved_run();
                game->current_state = STATE_GAME_OVER;
                break;
            }

            /* A respawn cannot clear a floor on the same frame. */
            if (player->lives == prev_lives &&
                stage1_library_player_at_exit(player)) {
                campaign_exit_t exit_result = game_exit_result(game);
                if (exit_result == CAMPAIGN_EXIT_WIN) {
                    finish_run(game);
                } else if (exit_result == CAMPAIGN_EXIT_NEXT_LEVEL) {
                    game->current_state = STATE_LEVEL_CLEAR;
                }
            }
            break;
        }

        case STATE_PAUSED:
            if (game->save_error_timer > 0.0f) {
                game->save_error_timer -= GetFrameTime();
            }
            if (pause_pressed()) {
                game->save_error_timer = 0.0f;
                game->current_state = STATE_GAMEPLAY;
            } else if (IsKeyPressed(KEY_R)) {
                restart_floor(game);
            } else if (IsKeyPressed(KEY_Q)) {
                if (save_run(game)) {
                    show_menu(game);
                } else {
                    game->save_error_timer = 2.5f;
                }
            }
            break;

        case STATE_LEVEL_CLEAR:
            if (game->level_clear_error_timer > 0.0f) {
                game->level_clear_error_timer -= GetFrameTime();
            }
            if (IsKeyPressed(KEY_ESCAPE)) {
                // Keep the cleared floor so Continue resumes on the next one.
                save_run(game);
                show_menu(game);
            } else if (enter_pressed() && !game_load_level(game, game->level + 1)) {
                // Stay on the clear screen and say why instead of skipping ahead.
                game->level_clear_error_timer = 4.0f;
                TraceLog(LOG_WARNING, "Could not open Floor %d.", game->level + 1);
            }
            break;

        case STATE_GAME_OVER:
            if (enter_pressed()) {
                start_run(game, NULL);
            } else if (IsKeyPressed(KEY_ESCAPE)) {
                show_menu(game);
            }
            break;

        case STATE_ENDING:
            if (enter_pressed()) {
                show_menu(game);
            }
            break;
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
    if (game->soap_placed && !game->player.has_soap) {
        Vector2 pos = game->soap_position;
        DrawRectangle((int)pos.x + 4, (int)pos.y + 10, 24, 14, RAYWHITE);
        DrawRectangleLines((int)pos.x + 4, (int)pos.y + 10, 24, 14, BLUE);
        DrawCircle((int)pos.x + 12, (int)pos.y + 16, 2.0f, SKYBLUE);
        DrawCircle((int)pos.x + 20, (int)pos.y + 13, 2.0f, SKYBLUE);
    }
}

/* Show the campaign rule that is keeping the current door shut. */
static void draw_exit_hint(const game_t *game) {
    // Only an exit that Lee is standing on can show a lock message.
    if (!stage1_library_player_at_exit(&game->player)) {
        return;
    }

    campaign_progress_t progress = game_progress(game);
    if (campaign_check_exit(game->level, &progress) != CAMPAIGN_EXIT_BLOCKED) {
        return;
    }

    const char *hint = campaign_exit_hint(game->level, &progress);
    int width = MeasureText(hint, 20);
    int x = (1280 - width) / 2;
    DrawRectangle(x - 12, 646, width + 24, 34, (Color){ 36, 22, 18, 235 });
    DrawText(hint, x, 653, 20, (Color){ 240, 231, 205, 255 });
}

/* Draw the current screen; pause leaves the frozen world visible. */
void game_draw(const game_t *game) {
    BeginDrawing();

    switch (game->current_state) {
        case STATE_MENU:
            ClearBackground(RAYWHITE);
            draw_menu();
            break;

        case STATE_GAMEPLAY:
        case STATE_PAUSED:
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

            ui_draw_hud(&game->player, game->level, game->elapsed,
                        game->goalie_placed && game->goalie.alive,
                        game->goalie_placed ? game->goalie.hp : 0, GOALIE_MAX_HP);
            if (game->current_state == STATE_GAMEPLAY) {
                if (game->goalie_placed && game->goalie.alive) {
                    ui_draw_telegraph(goalie_get_telegraph(&game->goalie));
                }
                draw_exit_hint(game);
            }
            if (game->current_state == STATE_PAUSED) {
                ui_draw_pause();
                if (game->save_error_timer > 0.0f) {
                    DrawText("Could not save the run", 16, 60, 16, RED);
                }
            }
            break;

        case STATE_LEVEL_CLEAR:
            ui_draw_level_clear(game->level, game->floor_elapsed,
                                game->player.bubbles - game->floor_entry_player.bubbles,
                                game->player.lives);
            if (game->level_clear_error_timer > 0.0f) {
                // Keep the failed transition visible until the timer runs out.
                const char *warning = TextFormat(
                    "Could not open Floor %d. Enter retries, Esc returns to the menu.",
                    game->level + 1);
                DrawRectangle(0, 646, 1280, 34, (Color){ 129, 45, 67, 240 });
                DrawText(warning, (1280 - MeasureText(warning, 18)) / 2, 653,
                         18, RAYWHITE);
            }
            break;

        case STATE_GAME_OVER:
            ui_draw_game_over();
            break;

        case STATE_ENDING:
            ui_draw_ending(game->player.bubbles, game->elapsed);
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
    if (game->current_state == STATE_GAMEPLAY || game->current_state == STATE_PAUSED ||
        game->current_state == STATE_LEVEL_CLEAR) {
        save_run(game);
    }
    UnloadTexture(game->bubble_texture);
    goalie_unload_sprites(&game->goalie);
    stage1_library_cleanup();
    audio_cleanup();
}
