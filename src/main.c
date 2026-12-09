#include "game.h"
#include "input.h"
#include "menu.h"
#include "raylib.h"

/* Purpose: Run the launcher, then the game window and frame loop.
- Parameters: None.
- Returns: 0 on normal exit.
- TG 26: Creating the initial Scaffold
- TG 27: Implementing the main loop
- TG 28: Implementing collision detection and a LOT of testing t-t
- TG 40: Console launcher before the window
 */
int main(void)
{
    const launcher_choice choice = launcher_run();
    if (choice == LAUNCHER_QUIT) {
        return 0;
    }

    const char *title = "Lee Go!";
    InitWindow(1280, 720, title);
    SetTargetFPS(60);
    SetExitKey(KEY_NULL); // Lets ESC return to menu instead of instantly closing the window

    /* Title textures live as long as the window, not just one menu visit. */
    load_menu_art();
    game_t game;
    game_start_mode_t start_mode = GAME_START_NEW;
    if (choice == LAUNCHER_CONTINUE) {
        start_mode = GAME_START_CONTINUE;
    } else if (choice == LAUNCHER_TITLE) {
        // The launcher had no console input; keep the save for the menu.
        start_mode = GAME_START_TITLE;
    }
    game_init(&game, start_mode);

    while (!WindowShouldClose() && !game_should_exit(&game)) {
        game_update(&game);
        game_draw(&game);
    }

    game_cleanup(&game);
    unload_menu_art();
    CloseWindow();
    return 0;
}
