#include "raylib.h"
#include "menu.h"
#include "paths.h"
#include "save.h"

#include <stddef.h>
#include <stdio.h>

enum {
    PANEL_WIDTH = 720,
    SCENE_X = 720, SCENE_WIDTH = 560,
    ROW_X = 72, ROW_Y = 318, ROW_WIDTH = 576, ROW_HEIGHT = 46, ROW_STEP = 52,
    FLOOR_Y = 600
};

static const Color PAPER_COLOR = { 240, 231, 205, 255 };
static const Color INK_COLOR = { 36, 22, 18, 255 };
static const Color WOOD_COLOR = { 148, 99, 61, 255 };
static const Color MAROON_COLOR = { 129, 45, 67, 255 };

/* Keep the title textures separate from the ones used by the levels. */
static struct {
    const char *path;
    Texture2D texture;
} title_art[] = {
    { "sprites/block/bg_stage1.png", { 0 } },
    { "sprites/block/floor.png", { 0 } },
    { "sprites/block/shelf.png", { 0 } },
    { "sprites/character/lee.png", { 0 } },
    { "sprites/character/goalie.png", { 0 } },
    { "sprites/collectible/bubble.png", { 0 } },
    { "sprites/collectible/Towel.png", { 0 } },
    { "sprites/collectible/Toothpaste.png", { 0 } },
    { "sprites/collectible/soap.png", { 0 } }
};

enum {
    TITLE_WALL, TITLE_FLOOR, TITLE_SHELF, TITLE_LEE, TITLE_GOALIE,
    TITLE_BUBBLE, TITLE_TOWEL, TITLE_TOOTHPASTE, TITLE_SOAP
};

/* The menu can show one short side panel without changing game state. */
typedef enum {
    PANE_NONE = 0,
    PANE_HOW_TO_PLAY,
    PANE_HIGH_SCORES
} MenuPane;

/* Missing artwork is optional; the title and controls still draw. */
void load_menu_art(void)
{
    for (size_t i = 0; i < sizeof title_art / sizeof title_art[0]; i++) {
        const char *path = asset_path(title_art[i].path);
        if (!FileExists(path)) continue;
        title_art[i].texture = LoadTexture(path);
        if (title_art[i].texture.id != 0) {
            SetTextureFilter(title_art[i].texture, TEXTURE_FILTER_POINT);
        }
    }
}

/* Release only textures that were loaded successfully. */
void unload_menu_art(void)
{
    for (size_t i = 0; i < sizeof title_art / sizeof title_art[0]; i++) {
        if (title_art[i].texture.id != 0) UnloadTexture(title_art[i].texture);
        title_art[i].texture = (Texture2D){ 0 };
    }
}

typedef struct {
    MenuAction action;
    const char *label;
    Rectangle bounds;
} MenuItem;

static MenuItem options[5];
static int option_count;
static int selected;
static MenuPane pane = PANE_NONE;
static score_entry_t best_scores[SAVE_MAX_SCORES];
static int best_score_count;
static save_data_t current_save;
static bool has_current_save;

/* The title screen shows times as mm:ss like the result slips. */
static void format_time(char *out, size_t size, float seconds)
{
    if (seconds < 0.0f) seconds = 0.0f;
    const int total = (int)seconds;
    snprintf(out, size, "%02d:%02d", total / 60, total % 60);
}

/* Give the visible options contiguous rows for both keyboard and mouse. */
static void add_option(MenuAction action, const char *label)
{
    options[option_count] = (MenuItem){ action, label,
        { ROW_X, (float)(ROW_Y + ROW_STEP * option_count), ROW_WIDTH, ROW_HEIGHT } };
    option_count++;
}

/* Prefer resuming a valid save over replacing it with a new run. */
void init_menu(bool has_valid_save)
{
    option_count = 0;
    pane = PANE_NONE;
    has_current_save = has_valid_save && save_read(&current_save);
    if (has_current_save) add_option(MENU_CONTINUE, "Continue");
    add_option(MENU_PLAY, "Play");
    add_option(MENU_HOW_TO_PLAY, "How to Play");
    add_option(MENU_HIGH_SCORES, "High Scores");
    add_option(MENU_EXIT, "Exit");
    selected = 0;
    best_score_count = scores_load(best_scores, SAVE_MAX_SCORES);
}

/* Select a row and open its side panel when it is not a game action. */
static MenuAction choose_row(int index)
{
    selected = index;
    if (options[index].action == MENU_HOW_TO_PLAY) {
        pane = PANE_HOW_TO_PLAY;
        return MENU_NONE;
    }
    if (options[index].action == MENU_HIGH_SCORES) {
        pane = PANE_HIGH_SCORES;
        return MENU_NONE;
    }
    return options[index].action;
}

/* Mouse hover is independent of the keyboard selection. */
MenuAction update_menu(void)
{
    /* Enter or Esc closes a help/score panel before it can start a run. */
    if (pane != PANE_NONE) {
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) ||
            IsKeyPressed(KEY_ESCAPE)) {
            pane = PANE_NONE;
        }
        return MENU_NONE;
    }

    if (IsKeyPressed(KEY_UP)) {
        selected = (selected + option_count - 1) % option_count;
    } else if (IsKeyPressed(KEY_DOWN)) {
        selected = (selected + 1) % option_count;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        return choose_row(selected);
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 mouse_pos = GetMousePosition();
        for (int i = 0; i < option_count; i++) {
            if (CheckCollisionPointRec(mouse_pos, options[i].bounds)) {
                return choose_row(i);
            }
        }
    }
    return MENU_NONE;
}

/* Layer the real game sprites inside the right-hand title panel. */
static void draw_library_scene(void)
{
    const Texture2D wall = title_art[TITLE_WALL].texture;
    const Texture2D floor = title_art[TITLE_FLOOR].texture;
    const Texture2D shelf = title_art[TITLE_SHELF].texture;
    const Texture2D lee = title_art[TITLE_LEE].texture;
    const Texture2D goalie = title_art[TITLE_GOALIE].texture;
    const Texture2D bubble = title_art[TITLE_BUBBLE].texture;
    const Texture2D towel = title_art[TITLE_TOWEL].texture;
    const Texture2D toothpaste = title_art[TITLE_TOOTHPASTE].texture;
    const Texture2D soap = title_art[TITLE_SOAP].texture;

    /* Paper and wood stay visible if an art file is missing. */
    BeginScissorMode(SCENE_X, 0, SCENE_WIDTH, FLOOR_Y + 120);
    DrawRectangle(SCENE_X, 0, SCENE_WIDTH, FLOOR_Y + 120, PAPER_COLOR);

    /* The 640x320 library wall fills the panel at 2x and is clipped. */
    if (wall.id != 0) {
        int wall_x = SCENE_X + SCENE_WIDTH / 2 - wall.width;
        DrawTextureEx(wall, (Vector2){ (float)wall_x, 0.0f }, 0.0f, 2.0f, WHITE);
    }

    /* The floor strip uses the same tile Lee walks on in the game. */
    DrawRectangle(SCENE_X, FLOOR_Y, SCENE_WIDTH, 120, WOOD_COLOR);
    if (floor.id != 0) {
        for (int y = FLOOR_Y; y < 720; y += floor.height * 2) {
            for (int x = SCENE_X; x < SCENE_X + SCENE_WIDTH; x += floor.width * 2) {
                DrawTextureEx(floor, (Vector2){ (float)x, (float)y }, 0.0f, 2.0f, WHITE);
            }
        }
    }

    /* Shelf, Lee, and the Goalie are the real block and character sprites. */
    if (shelf.id != 0) {
        DrawTextureEx(shelf, (Vector2){ 820, (float)(FLOOR_Y - shelf.height * 2.2f) },
                      0.0f, 2.2f, WHITE);
    }
    if (lee.id != 0) {
        DrawTextureEx(lee, (Vector2){ 752, (float)(FLOOR_Y - lee.height * 3.5f) },
                      0.0f, 3.5f, WHITE);
    }
    if (goalie.id != 0) {
        DrawTextureEx(goalie, (Vector2){ 1120, (float)(FLOOR_Y - goalie.height * 3.0f) },
                      0.0f, 3.0f, WHITE);
    }

    /* The three bath items preview the order of the run on the shelf. */
    if (towel.id != 0) {
        DrawTextureEx(towel, (Vector2){ 850, 330 }, 0.0f, 1.5f, WHITE);
    }
    if (toothpaste.id != 0) {
        DrawTextureEx(toothpaste, (Vector2){ 930, 330 }, 0.0f, 1.5f, WHITE);
    }
    if (soap.id != 0) {
        DrawTextureEx(soap, (Vector2){ 1010, 330 }, 0.0f, 1.5f, WHITE);
    }

    /* A few bubbles keep the title tied to the collectible theme. */
    if (bubble.id != 0) {
        DrawTexture(bubble, 800, 230, WHITE);
        DrawTextureEx(bubble, (Vector2){ 1060, 250 }, 0.0f, 1.5f, WHITE);
        DrawTexture(bubble, 1180, 350, WHITE);
    }
    EndScissorMode();

    /* Keep the route caption and frame over the sprite scene. */
    DrawRectangle(740, 650, 520, 50, INK_COLOR);
    DrawText("LIBRARY  /  DORM CORRIDOR  /  DORM BATHS", 756, 666, 15, PAPER_COLOR);
    DrawRectangleLinesEx((Rectangle){ SCENE_X, 0, SCENE_WIDTH, FLOOR_Y + 120 }, 2, INK_COLOR);
}

/* The help pane uses the actual bindings and keeps the title visible. */
static void draw_how_to_play(void)
{
    DrawRectangle(ROW_X - 8, 300, ROW_WIDTH + 16, 306, PAPER_COLOR);
    DrawRectangleLinesEx((Rectangle){ ROW_X - 8, 300, ROW_WIDTH + 16, 306 }, 2, WOOD_COLOR);
    DrawText("How to play", ROW_X, 316, 30, INK_COLOR);

    DrawText("A / D or Left / Right", ROW_X, 366, 15, MAROON_COLOR);
    DrawText("Move (hold Shift to run)", ROW_X + 210, 366, 16, INK_COLOR);
    DrawText("Space", ROW_X, 394, 15, MAROON_COLOR);
    DrawText("Jump (hold to glide with towel)", ROW_X + 210, 394, 16, INK_COLOR);
    DrawText("E", ROW_X, 422, 15, MAROON_COLOR);
    DrawText("Grab or release a ladder", ROW_X + 210, 422, 16, INK_COLOR);
    DrawText("W / S", ROW_X, 450, 15, MAROON_COLOR);
    DrawText("Climb while attached", ROW_X + 210, 450, 16, INK_COLOR);
    DrawText("X / Q", ROW_X, 478, 15, MAROON_COLOR);
    DrawText("Shoot with toothpaste / Dive or stomp", ROW_X + 210, 478, 16, INK_COLOR);
    DrawText("P / Esc", ROW_X, 506, 15, MAROON_COLOR);
    DrawText("Pause (Q in pause saves and exits)", ROW_X + 210, 506, 16, INK_COLOR);
    DrawText("ENTER or ESC  Back", ROW_X, 556, 15, MAROON_COLOR);
}

/* The score pane mirrors the saved top-five table. */
static void draw_high_scores(void)
{
    DrawRectangle(ROW_X - 8, 300, ROW_WIDTH + 16, 306, PAPER_COLOR);
    DrawRectangleLinesEx((Rectangle){ ROW_X - 8, 300, ROW_WIDTH + 16, 306 }, 2, WOOD_COLOR);
    DrawText("High scores", ROW_X, 316, 30, INK_COLOR);

    if (best_score_count == 0) {
        DrawText("No completed run yet.", ROW_X, 380, 20, INK_COLOR);
    } else {
        DrawText("RUN", ROW_X, 366, 13, MAROON_COLOR);
        DrawText("TIME", ROW_X + 100, 366, 13, MAROON_COLOR);
        DrawText("BUBBLES", ROW_X + 260, 366, 13, MAROON_COLOR);
        for (int i = 0; i < best_score_count; i++) {
            char clock_text[8];
            format_time(clock_text, sizeof clock_text, best_scores[i].time);
            const int y = 392 + i * 32;
            DrawText(TextFormat("%d", i + 1), ROW_X, y, 20, INK_COLOR);
            DrawText(clock_text, ROW_X + 100, y, 20, INK_COLOR);
            DrawText(TextFormat("%d", best_scores[i].bubbles), ROW_X + 260, y, 20, INK_COLOR);
        }
    }
    DrawText("ENTER or ESC  Back", ROW_X, 556, 15, MAROON_COLOR);
}

/* Draw the main checkout slip with a single obvious keyboard focus. */
void draw_menu(void)
{
    DrawRectangle(0, 0, 1280, 720, INK_COLOR);
    DrawRectangle(0, 0, PANEL_WIDTH, 720, PAPER_COLOR);
    draw_library_scene();

    /* Kicker, two-line title, and the run's promise. */
    DrawText("CMSC 11 / MACHINE PROBLEM", ROW_X, 52, 14, MAROON_COLOR);
    DrawText("LEE", ROW_X, 78, 64, INK_COLOR);
    DrawText("GO!", ROW_X, 140, 64, INK_COLOR);
    DrawText("Lee is overdue for a bath.", ROW_X, 224, 21, INK_COLOR);
    DrawText("Three floors stand in the way.", ROW_X, 250, 21, INK_COLOR);
    DrawRectangle(ROW_X, 292, ROW_WIDTH, 2, WOOD_COLOR);

    if (pane == PANE_HOW_TO_PLAY) {
        draw_how_to_play();
    } else if (pane == PANE_HIGH_SCORES) {
        draw_high_scores();
    } else {
        Vector2 mouse_pos = GetMousePosition();
        for (int i = 0; i < option_count; i++) {
            const MenuItem *item = &options[i];
            const int y = (int)item->bounds.y;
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

            /* Continue carries the saved floor and time on its row. */
            if (item->action == MENU_CONTINUE && has_current_save) {
                char saved_clock[8];
                format_time(saved_clock, sizeof saved_clock, current_save.elapsed);
                const char *where = TextFormat("FLOOR %d / %s",
                                               current_save.level, saved_clock);
                DrawText(where, ROW_X + ROW_WIDTH - MeasureText(where, 14) - 16,
                         y + 18, 14, i == selected ? PAPER_COLOR : MAROON_COLOR);
            }
        }

        /* The best completed run stays visible below the rows. */
        DrawText("BEST COMPLETED RUN", ROW_X, 600, 13, MAROON_COLOR);
        const char *best = "No completed run yet";
        char best_text[40];
        if (best_score_count > 0) {
            char best_clock[8];
            format_time(best_clock, sizeof best_clock, best_scores[0].time);
            snprintf(best_text, sizeof best_text, "%s  /  %d bubbles",
                     best_clock, best_scores[0].bubbles);
            best = best_text;
        }
        DrawText(best, ROW_X, 622, 16, INK_COLOR);
    }

    /* Keyboard help stays at the bottom of the paper panel. */
    DrawText("UP / DOWN  SELECT", ROW_X, 672, 13, MAROON_COLOR);
    DrawText("ENTER  CONFIRM", ROW_X + 300, 672, 13, MAROON_COLOR);
}
