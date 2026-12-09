#include "raylib.h"
#include "menu.h"
#include "save.h"

enum {
    MENU_X = 56, MENU_Y = 40, MENU_WIDTH = 656, MENU_HEIGHT = 640,
    ROW_X = 88, ROW_Y = 246, ROW_WIDTH = 592, ROW_HEIGHT = 42, ROW_STEP = 50
};

static const Color PAPER_COLOR = { 240, 231, 205, 255 };
static const Color INK_COLOR = { 36, 22, 18, 255 };
static const Color WOOD_COLOR = { 148, 99, 61, 255 };
static const Color MAROON_COLOR = { 129, 45, 67, 255 };
static const Color CERAMIC_COLOR = { 201, 222, 217, 255 };
static const Color GOLD_COLOR = { 217, 164, 65, 255 };

typedef struct {
    MenuAction action;
    const char *label;
    Rectangle bounds;
} MenuItem;

static MenuItem options[3];
static int option_count;
static int selected;
static score_entry_t best_score;
static bool has_best_score;

/* Give the visible options contiguous rows for both keyboard and mouse. */
static void add_option(MenuAction action, const char *label)
{
    options[option_count] = (MenuItem){ action, label,
        { ROW_X, (float)(ROW_Y + ROW_STEP * option_count), ROW_WIDTH, ROW_HEIGHT } };
    option_count++;
}

/* Prefer resuming a save over replacing it with a new run. */
void init_menu(bool has_save)
{
    option_count = 0;
    if (has_save) add_option(MENU_CONTINUE, "Continue");
    add_option(MENU_PLAY, "Play");
    add_option(MENU_EXIT, "Exit");
    selected = 0;
    has_best_score = scores_load(&best_score, 1) == 1;
}

/* Mouse hover is independent of the keyboard selection. */
MenuAction update_menu(void)
{
    if (IsKeyPressed(KEY_UP)) {
        selected = (selected + option_count - 1) % option_count;
    } else if (IsKeyPressed(KEY_DOWN)) {
        selected = (selected + 1) % option_count;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        return options[selected].action;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 mouse_pos = GetMousePosition();
        for (int i = 0; i < option_count; i++) {
            if (CheckCollisionPointRec(mouse_pos, options[i].bounds)) {
                return options[i].action;
            }
        }
    }
    return MENU_NONE;
}

/* Paint the library window, book spines, and Lee in the reading aisle. */
static void draw_library_scene(void)
{
    const Color book_colors[] = { MAROON_COLOR, GOLD_COLOR, CERAMIC_COLOR, PAPER_COLOR };
    const Color wall = { 100, 66, 49, 255 };
    const Color trim = { 57, 34, 28, 255 };
    DrawRectangle(736, MENU_Y, 488, MENU_HEIGHT, wall);
    DrawRectangle(760, 64, 248, 354, trim);
    DrawRectangle(768, 72, 232, 338, PAPER_COLOR);
    DrawRectangle(882, 72, 4, 338, WOOD_COLOR);
    DrawRectangle(768, 183, 232, 4, WOOD_COLOR);
    DrawRectangle(768, 295, 232, 4, WOOD_COLOR);
    DrawRectangle(736, 544, 488, 136, WOOD_COLOR);
    DrawRectangle(736, 544, 488, 6, trim);

    DrawRectangle(945, 155, 257, 424, WOOD_COLOR);
    DrawRectangle(957, 167, 233, 398, trim);
    for (int row = 0; row < 4; row++) {
        int bottom = 256 + row * 97;
        for (int book = 0; book < 10; book++) {
            int x = 967 + book * 21;
            int height = 41 + ((book * 13 + row * 7) % 30);
            DrawRectangle(x, bottom - height, 17, height, book_colors[(book + row) % 4]);
            DrawRectangle(x + 3, bottom - 13, 11, 2, trim);
        }
        DrawRectangle(953, bottom, 241, 10, WOOD_COLOR);
    }

    /* A small pixel silhouette of Lee in his hood, with a bubble trail. */
    DrawRectangle(803, 529, 86, 8, trim);
    DrawRectangle(821, 478, 23, 55, INK_COLOR);
    DrawRectangle(849, 478, 20, 55, INK_COLOR);
    DrawRectangle(811, 447, 63, 46, CERAMIC_COLOR);
    DrawRectangle(857, 457, 28, 12, CERAMIC_COLOR);
    DrawRectangle(879, 454, 11, 15, GOLD_COLOR);
    DrawRectangle(822, 403, 44, 49, PAPER_COLOR);
    DrawRectangle(841, 411, 27, 34, MAROON_COLOR);
    DrawRectangle(848, 419, 23, 23, GOLD_COLOR);
    DrawRectangle(861, 423, 4, 5, INK_COLOR);
    DrawCircleLines(892, 398, 9, WOOD_COLOR);
    DrawCircleLines(917, 368, 15, WOOD_COLOR);

    DrawRectangle(758, 616, 444, 42, INK_COLOR);
    DrawText("Library  /  Dorm corridor  /  Baths", 774, 628, 18, PAPER_COLOR);
    DrawRectangleLinesEx((Rectangle){ 736, MENU_Y, 488, MENU_HEIGHT }, 2, INK_COLOR);
}

/* Keep the move list beside the menu instead of adding another screen. */
static void draw_how_to_play(void)
{
    const int controls_x = ROW_X + 192;
    DrawRectangle(ROW_X, 460, ROW_WIDTH, 2, WOOD_COLOR);
    DrawText("How to play", ROW_X, 482, 26, INK_COLOR);
    DrawText("Pop bubbles and find one bath item on each floor.", ROW_X, 520, 19, INK_COLOR);
    DrawText("A / D or Left / Right", ROW_X, 555, 16, MAROON_COLOR);
    DrawText("Move (hold Shift to run)", controls_x, 555, 16, INK_COLOR);
    DrawText("Space", ROW_X, 580, 16, MAROON_COLOR);
    DrawText("Jump (hold to glide with towel)", controls_x, 580, 16, INK_COLOR);
    DrawText("X  /  Q  /  E", ROW_X, 605, 16, MAROON_COLOR);
    DrawText("Shoot with toothpaste  /  Stomp  /  Grab ladder", controls_x, 605, 16, INK_COLOR);
    DrawText("P / Esc", ROW_X, 630, 16, MAROON_COLOR);
    DrawText("Pause", controls_x, 630, 16, INK_COLOR);
}

/* Draw the main checkout slip with a single obvious keyboard focus. */
void draw_menu(void)
{
    DrawRectangle(0, 0, 1280, 720, INK_COLOR);
    DrawRectangle(MENU_X, MENU_Y, MENU_WIDTH, MENU_HEIGHT, PAPER_COLOR);
    DrawRectangleLinesEx((Rectangle){ MENU_X, MENU_Y, MENU_WIDTH, MENU_HEIGHT }, 2, WOOD_COLOR);
    draw_library_scene();

    DrawText("Lee Go!", ROW_X, 68, 86, INK_COLOR);
    DrawText("Lee is overdue for a bath.", ROW_X, 174, 24, INK_COLOR);
    DrawText("Up / Down to select   |   Enter to confirm", ROW_X, 216, 16, MAROON_COLOR);

    Vector2 mouse_pos = GetMousePosition();
    for (int i = 0; i < option_count; i++) {
        const MenuItem *item = &options[i];
        int y = (int)item->bounds.y;
        Color text_color = INK_COLOR;
        if (i == selected) {
            DrawRectangleRec(item->bounds, MAROON_COLOR);
            DrawRectangleLinesEx(item->bounds, 2, INK_COLOR);
            DrawText(">", ROW_X + 15, y + 10, 22, PAPER_COLOR);
            text_color = PAPER_COLOR;
        } else if (CheckCollisionPointRec(mouse_pos, item->bounds)) {
            DrawRectangleLinesEx(item->bounds, 2, WOOD_COLOR);
        }
        DrawText(item->label, ROW_X + 43, y + 9, 24, text_color);
    }

    DrawText("Best run", ROW_X, 417, 18, MAROON_COLOR);
    const char *best = has_best_score
        ? TextFormat("%.2f s  /  %d bubbles", best_score.time, best_score.bubbles)
        : "No completed run yet";
    DrawText(best, ROW_X + 116, 417, 18, INK_COLOR);
    draw_how_to_play();
}
