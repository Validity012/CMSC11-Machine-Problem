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
void game_spawn_encounters(game_t *game, bool spawn_collectibles) {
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
    game->level_clear_save_failed = false;
    game_spawn_encounters(game, true);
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

/* The HUD names the one thing Lee should do next on this floor. */
static const char *hud_objective(const game_t *game) {
    if (game->level == 1) {
        return game->player.has_towel ? "Reach the exit" : "Find the towel";
    }
    if (game->level == 2) {
        return game->player.has_toothpaste ? "Reach the exit" : "Find the toothpaste";
    }

    // Lead with the Professor, then show the remaining bath objective.
    if (game->goalie_placed && game->goalie.alive) {
        return "Defeat the Professor";
    }
    return game->player.has_soap ? "Reach the bath" : "Find the soap";
}

/* Warning text names the professor's next move before it lands. */
static const char *boss_warning(const goalie_t *goalie) {
    if (goalie->phase != GOALIE_PHASE_WARNING) {
        return NULL;
    }
    switch (goalie->attack_type) {
        case GOALIE_ATTACK_EXAM: return "! Exam incoming";
        case GOALIE_ATTACK_MP_PROJECT: return "! MP Project incoming";
        case GOALIE_ATTACK_QUIZ: return "! Quiz incoming";
        default: return NULL;
    }
}

/*
 * Pick the single message under the HUD: attack warning first, then a save
 * error, then the door rule, then the contextual ladder control.
 */
static const char *game_message(const game_t *game, bool *warning) {
    *warning = false;
    if (game->goalie_placed && game->goalie.alive) {
        const char *next_attack = boss_warning(&game->goalie);
        if (next_attack != NULL) {
            *warning = true;
            return next_attack;
        }
        const char *telegraph = goalie_get_telegraph(&game->goalie);
        if (telegraph[0] != '\0') {
            *warning = game->goalie.phase == GOALIE_PHASE_ATTACK;
            return telegraph;
        }
    }
    if (game->save_error_timer > 0.0f) {
        *warning = true;
        return "Could not save the run";
    }
    if (stage1_library_player_at_exit(&game->player)) {
        campaign_progress_t progress = game_progress(game);
        if (campaign_check_exit(game->level, &progress) == CAMPAIGN_EXIT_BLOCKED) {
            return campaign_exit_hint(game->level, &progress);
        }
    }
    if (game->player.climbing) {
        return "W/S  Climb";
    }

    const int map_w = stage1_library_get_width();
    const int map_h = stage1_library_get_height();
    if (player_can_grab_ladder(&game->player, game->tiles, map_w, map_h)) {
        return "E  Grab ladder";
    }
    return NULL;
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
void game_init(game_t *game, game_start_mode_t mode) {
    audio_init();
    game->exit_requested = false;
    game->goalie = (goalie_t){ 0 }; /* No window textures are loaded yet. */
    game->save_error_timer = 0.0f;
    game->level_clear_error_timer = 0.0f;
    game->level_clear_save_failed = false;
    game->bubble_texture = LoadTexture(asset_path("sprites/collectible/bubble.png"));
    game->towel_texture = LoadTexture(asset_path("sprites/collectible/Towel.png"));
    game->toothpaste_texture = LoadTexture(asset_path("sprites/collectible/Toothpaste.png"));
    game->soap_texture = LoadTexture(asset_path("sprites/collectible/soap.png"));
    ui_load_assets();
    stage1_library_init(game->tiles, &game->stage1_spawn);

    save_data_t saved;
    if (mode == GAME_START_CONTINUE) {
        // A Continue that cannot load falls back to the menu, not a half-run.
        if (read_saved_run(&saved) && start_run(game, &saved)) {
            return;
        }
    } else if (mode == GAME_START_NEW) {
        // New Game replaces any old save only after the player asks for it.
        clear_saved_run();
    }
    // GAME_START_TITLE keeps the save so the menu can still offer Continue.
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

/* Pick the loop that matches the current screen. NULL means silence. */
static const char *music_for_state(const game_t *game) {
    switch (game->current_state) {
        case STATE_MENU:
            return "music/Menu Music.mp3";
        case STATE_GAMEPLAY:
        case STATE_PAUSED:
        case STATE_LEVEL_CLEAR:
            return game->goalie_placed ? "music/Boss Fight.mp3"
                                       : "music/Mid Game Music.mp3";
        case STATE_ENDING:
            return "music/After Credits (When player finishes game).mp3";
        case STATE_GAME_OVER:
            return NULL;
    }
    return NULL;
}

/* Handle the menu or advance the player, enemies, and hazards one frame. */
void game_update(game_t *game) {
    audio_update();
    if (IsKeyPressed(KEY_M)) {
        audio_toggle_mute();
    }
    const char *track = music_for_state(game);
    if (track != NULL) {
        audio_play_music(track);
    } else {
        audio_stop_music();
    }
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
            const bool jumped = input.jump_pressed &&
                                (player->on_ground || player->climbing);
            player_update(player, &input, game->tiles, map_w, map_h, dt);
            if (jumped) {
                audio_play_sfx("music/Quick Jump.wav");
            }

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
            const int lives_before_bubbles = player->lives;
            bubbles_collect(game->bubble_centers, &game->bubble_count, player);
            if (player->lives > lives_before_bubbles) {
                audio_play_sfx("music/1up Sound.wav");
            }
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
                game_spawn_encounters(game, false);
            }
            if (out_of_lives) {
                clear_saved_run();
                audio_stop_music();
                audio_play_sfx("music/Game over sound effect.wav");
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
                if (game->level_clear_error_timer <= 0.0f) {
                    game->level_clear_save_failed = false;
                }
            }
            if (IsKeyPressed(KEY_ESCAPE)) {
                // Keep the cleared floor so Continue resumes on the next one.
                if (save_run(game)) {
                    show_menu(game);
                } else {
                    game->level_clear_error_timer = 4.0f;
                    game->level_clear_save_failed = true;
                }
            } else if (enter_pressed()) {
                game->level_clear_save_failed = false;
                if (!game_load_level(game, game->level + 1)) {
                    // Stay on the clear screen and say why instead of skipping ahead.
                    game->level_clear_error_timer = 4.0f;
                    TraceLog(LOG_WARNING, "Could not open Floor %d.", game->level + 1);
                }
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
            if (enter_pressed() || IsKeyPressed(KEY_ESCAPE)) {
                show_menu(game);
            }
            break;
    }
}

/* Draw one pickup with its real sprite, or a small colored fallback. */
static void draw_pickup(Texture2D texture, Vector2 position) {
    if (texture.id != 0) {
        Rectangle source = { 0.0f, 0.0f, (float)texture.width, (float)texture.height };
        Rectangle destination = { position.x, position.y, TILE_SIZE, TILE_SIZE };
        DrawTexturePro(texture, source, destination, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
    } else {
        DrawRectangle((int)position.x + 4, (int)position.y + 10, 24, 14, MAROON);
    }
}

/*
 * A walker is a small closed book: cover, page edge, eyes, and feet that
 * alternate with the patrol direction. No new art file is needed.
 */
static void draw_book_walker(const walker_t *walker) {
    const Rectangle bounds = walker_bounds(walker);
    const int x = (int)bounds.x;
    const int y = (int)bounds.y;
    const int step = walker->direction >= 0 ? 2 : -2;
    const Color ink = { 36, 22, 18, 255 };
    const Color paper = { 240, 231, 205, 255 };
    const Color cover = { 129, 45, 67, 255 };
    const Color spine = { 90, 30, 44, 255 };

    // Feet first so they peek out under the cover.
    DrawRectangle(x + 5 + step, y + 27, 8, 5, ink);
    DrawRectangle(x + 19 - step, y + 27, 8, 5, ink);

    // Page block and two-pixel border read as a closed book.
    DrawRectangle(x + 24, y + 7, 6, 21, paper);
    DrawRectangleLines(x + 24, y + 7, 6, 21, ink);

    // Cover and dark spine.
    DrawRectangle(x + 3, y + 6, 23, 23, cover);
    DrawRectangle(x + 3, y + 6, 4, 23, spine);
    DrawRectangleLines(x + 3, y + 6, 23, 23, ink);

    // Eyes and a small mouth make the book read as an enemy.
    DrawRectangle(x + 11, y + 13, 4, 5, paper);
    DrawRectangle(x + 18, y + 13, 4, 5, paper);
    DrawRectangle(x + 12, y + 14, 2, 3, ink);
    DrawRectangle(x + 19, y + 14, 2, 3, ink);
    DrawRectangle(x + 13, y + 22, 5, 2, ink);
}

/* Draw world objects with the shipped sprites and the book walker. */
static void draw_walkers_and_pickups(const game_t *game) {
    for (int i = 0; i < game->walker_count; i++) {
        if (game->walkers[i].alive) {
            draw_book_walker(&game->walkers[i]);
        }
    }
    if (game->towel_placed && !game->player.has_towel) {
        draw_pickup(game->towel_texture, game->towel_position);
    }
    if (game->toothpaste_placed && !game->player.has_toothpaste) {
        draw_pickup(game->toothpaste_texture, game->toothpaste_position);
    }
    if (game->soap_placed && !game->player.has_soap) {
        draw_pickup(game->soap_texture, game->soap_position);
    }
}

/* Draw the frozen world behind gameplay and both result cards. */
static void draw_world(const game_t *game) {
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
}

/* Draw the current screen; result cards keep the frozen world behind them. */
void game_draw(const game_t *game) {
    BeginDrawing();

    switch (game->current_state) {
        case STATE_MENU:
            ClearBackground(RAYWHITE);
            draw_menu();
            break;

        case STATE_GAMEPLAY:
        case STATE_PAUSED: {
            draw_world(game);

            const float player_center_x = game->player.x + PLAYER_WIDTH * 0.5f;
            const bool boss_active = game->goalie_placed &&
                goalie_encounter_active(&game->goalie, player_center_x);
            ui_draw_hud(&game->player, game->level, game->elapsed, hud_objective(game),
                        boss_active, game->goalie_placed ? game->goalie.hp : 0,
                        GOALIE_MAX_HP);

            if (game->current_state == STATE_GAMEPLAY) {
                bool warning = false;
                const char *message = game_message(game, &warning);
                if (message != NULL) {
                    ui_draw_message(message, warning);
                }
            } else {
                ui_draw_pause();
                if (game->save_error_timer > 0.0f) {
                    ui_draw_message("Could not save the run", true);
                }
            }
            break;
        }

        case STATE_LEVEL_CLEAR:
            draw_world(game);
            ui_draw_level_clear(game->level, game->floor_elapsed, game->elapsed,
                                game->player.bubbles - game->floor_entry_player.bubbles,
                                game->player.lives);
            if (game->level_clear_error_timer > 0.0f) {
                // Keep the failed transition or save visible until the timer runs out.
                const char *warning = game->level_clear_save_failed
                    ? "Could not save this floor. Enter continues; Esc retries the save."
                    : TextFormat("Could not open Floor %d. Enter retries, Esc returns to the menu.",
                                 game->level + 1);
                DrawRectangle(0, 646, 1280, 34, (Color){ 129, 45, 67, 240 });
                DrawText(warning, (1280 - MeasureText(warning, 18)) / 2, 653,
                         18, RAYWHITE);
            }
            break;

        case STATE_GAME_OVER:
            draw_world(game);
            ui_draw_game_over(game->level, game->elapsed, game->player.bubbles);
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
    UnloadTexture(game->towel_texture);
    UnloadTexture(game->toothpaste_texture);
    UnloadTexture(game->soap_texture);
    ui_unload_assets();
    goalie_unload_sprites(&game->goalie);
    stage1_library_cleanup();
    audio_cleanup();
}
