#include "raylib.h"
#include "menu.h"
#include "save.h"

typedef struct menuItems {
    MenuAction action;
    const char *label;
    Rectangle bounds;
} MenuItem;

static MenuItem options[3];
static int option_count;
static int selected;
static score_entry_t best_score;
static bool has_best_score;

/* Build the current menu and cache the best score for drawing. */
void init_menu(bool has_save) {
    option_count = 0;
    options[option_count++] = (MenuItem){ MENU_PLAY, "Play", { 540, 280, 200, 50 } };
    if (has_save) {
        options[option_count++] = (MenuItem){ MENU_CONTINUE, "Continue", { 540, 360, 200, 50 } };
    }
    const float exit_y = 280.0f + 80.0f * option_count;
    options[option_count++] = (MenuItem){ MENU_EXIT, "Exit", { 540, exit_y, 200, 50 } };
    selected = 0;
    has_best_score = scores_load(&best_score, 1) == 1;
}

/* Return the action selected with the mouse or keyboard. */
MenuAction update_menu(void) {
    Vector2 mouse_pos = GetMousePosition();

    for (int i = 0; i < option_count; i++) {
        if (CheckCollisionPointRec(mouse_pos, options[i].bounds) &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            return options[i].action;
        }
    }

    if (IsKeyPressed(KEY_UP)) {
        selected = (selected + option_count - 1) % option_count;
    } else if (IsKeyPressed(KEY_DOWN)) {
        selected = (selected + 1) % option_count;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        return options[selected].action;
    }

    return MENU_NONE;
}

/* Draw the current options and the cached high score, if any. */
void draw_menu(void) {
    Vector2 mouse_pos = GetMousePosition();

    DrawText("Lee Go!", (1280 - MeasureText("Lee Go!", 48)) / 2, 160, 48, BLACK);

    for (int i = 0; i < option_count; i++) {
        Color box_color = DARKGRAY;

        if (i == selected) {
            box_color = MAROON;
        } else if (CheckCollisionPointRec(mouse_pos, options[i].bounds)) {
            box_color = GRAY;
        }

        DrawRectangleRec(options[i].bounds, box_color);
        DrawText(
            options[i].label,
            (int)options[i].bounds.x + 20,
            (int)options[i].bounds.y + 15,
            20,
            WHITE
        );
    }

    if (has_best_score) {
        const char *best_text = TextFormat("Best: %.2fs, %d bubbles",
                                           best_score.time, best_score.bubbles);
        DrawText(best_text, (1280 - MeasureText(best_text, 24)) / 2, 520, 24, BLACK);
    }
}
