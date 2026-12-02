#include "game.h"
#include "input.h"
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

    game_t game;
    game_init(&game, choice == LAUNCHER_CONTINUE);

    while (!WindowShouldClose() && !game_should_exit(&game)) {
        game_update(&game);
        game_draw(&game);
    }

    game_cleanup(&game);
    CloseWindow();
    return 0;
}
