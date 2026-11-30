#include "game.h"
#include "menu.h"
#include "paths.h"
#include "bubble.h"
#include "player.h"
#include "raylib.h"
#include "stage1_library.h"

/* Stage markers: M for a walker, lowercase o for a bubble, U for the towel. */
static void spawn_stage_objects(game_t *game) {
    game->walker_count = 0;
    game->bubble_count = 0;
    game->towel_placed = false;
    for (int row = 0; row < CHUNK1_ROWS; row++) {
        for (int col = 0; col < CHUNK1_COLS; col++) {
            char tile = stage1_library_get_char(col, row);
            if (tile == 'o' && game->tiles[row * CHUNK1_COLS + col] != TILE_SOLID) {
                game->bubble_centers[game->bubble_count++] = (Vector2){
                    (col + 0.5f) * TILE_SIZE, (row + 0.5f) * TILE_SIZE
                };
            } else if (tile == 'M' && game->walker_count < STAGE1_MAX_WALKERS &&
                       walker_spawn(&game->walkers[game->walker_count], game->tiles,
                                    CHUNK1_COLS, CHUNK1_ROWS, col, row)) {
                game->walker_count++;
            } else if (tile == 'U' && !game->towel_placed &&
                       game->tiles[row * CHUNK1_COLS + col] != TILE_SOLID) {
                game->towel_position = (Vector2){
                    (float)(col * TILE_SIZE), (float)(row * TILE_SIZE)
                };
                game->towel_placed = true;
            }
        }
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

/* Set up the first menu and load the Stage 1 resources. */
void game_init(game_t *game) {
    game->current_state = STATE_MENU;
    game->exit_requested = false;
    game->walker_count = 0;
    game->bubble_count = 0;
    game->towel_placed = false;
    game->bubble_texture = LoadTexture(asset_path("sprites/collectible/bubble.png"));
    stage1_library_init(game->tiles, &game->stage1_spawn);
    player_init(&game->player, game->stage1_spawn.x, game->stage1_spawn.y);
    init_menu();
}

/* Handle the menu or advance the player, enemies, and hazards one frame. */
void game_update(game_t *game) {
    switch (game->current_state) {
        case STATE_MENU: {
            MenuAction action = update_menu();
            if (action == MENU_PLAY) {
                stage1_library_cleanup();
                stage1_library_init(game->tiles, &game->stage1_spawn);
                player_init(&game->player, game->stage1_spawn.x, game->stage1_spawn.y);
                spawn_stage_objects(game);
                game->current_state = STATE_GAMEPLAY;
            } else if (action == MENU_EXIT) {
                game->exit_requested = true;
            }
            break;
        }

        case STATE_GAMEPLAY: {
            float dt;

            if (IsKeyPressed(KEY_ESCAPE)) {
                game->current_state = STATE_MENU;
                break;
            }

            dt = GetFrameTime();
            if (dt > 0.05f) {
                dt = 0.05f;
            }

            player_t *player = &game->player;
            float old_x = player->x;
            float old_y = player->y;
            player_input_t input;
            player_read_input(&input);
            player_update(player, &input, game->tiles, CHUNK1_COLS, CHUNK1_ROWS, dt);

            bool walker_hit = update_walkers(game, old_x, old_y, dt);
            bubbles_collect(game->bubble_centers, &game->bubble_count, player);
            if (game->towel_placed && !player->has_towel) {
                player_try_pick_up_towel(player, game->towel_position.x,
                                         game->towel_position.y);
            }
            bool hazard_hit = stage1_library_update(player, dt);
            bool fell = player->y >= CHUNK1_ROWS * TILE_SIZE;
            if (player_update_health(player, walker_hit || hazard_hit, fell,
                                     game->stage1_spawn.x, game->stage1_spawn.y)) {
                game->current_state = STATE_MENU;
            }
            break;
        }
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
            EndMode2D();

            /* HUD strip over the top of the map. */
            DrawRectangle(0, 0, 1280, 56, Fade(BLACK, 0.55f));
            DrawText(TextFormat("Hearts: %d   Lives: %d   Bubbles: %d",
                                game->player.hearts, game->player.lives, game->player.bubbles),
                     16, 8, 20, WHITE);
            DrawText("Arrows/WASD move   Shift run   Space jump   Q stomp   E ladder   Esc menu",
                     16, 32, 16, LIGHTGRAY);
            break;
    }

    EndDrawing();
}

/* Tell the window loop if Exit was selected. */
bool game_should_exit(const game_t *game) {
    return game->exit_requested;
}

/* Release the textures owned by the game and Stage 1. */
void game_cleanup(const game_t *game) {
    UnloadTexture(game->bubble_texture);
    stage1_library_cleanup();
}
