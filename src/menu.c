#include "raylib.h"
#include "menu.h"
#include "paths.h"
#include "save.h"

#include <stddef.h>

enum {
    MENU_X = 56, MENU_Y = 40, MENU_WIDTH = 656, MENU_HEIGHT = 640,
    ROW_X = 88, ROW_Y = 246, ROW_WIDTH = 592, ROW_HEIGHT = 42, ROW_STEP = 50,
    SCENE_X = 736, SCENE_WIDTH = 488, FLOOR_Y = 544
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

/* Prefer resuming a valid save over replacing it with a new run. */
void init_menu(bool has_valid_save)
{
    option_count = 0;
    if (has_valid_save) add_option(MENU_CONTINUE, "Continue");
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

/* Layer the real game sprites inside the right-hand title panel. */
static void draw_library_scene(void)
{
    const int bottom = MENU_Y + MENU_HEIGHT;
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
    BeginScissorMode(SCENE_X, MENU_Y, SCENE_WIDTH, MENU_HEIGHT);
    DrawRectangle(SCENE_X, MENU_Y, SCENE_WIDTH, MENU_HEIGHT, PAPER_COLOR);

    /* The 640x320 library wall is scaled twice to fill the 488x640 panel. */
    if (wall.id != 0) {
        int wall_x = SCENE_X + SCENE_WIDTH / 2 - wall.width;
        DrawTextureEx(wall, (Vector2){ (float)wall_x, (float)MENU_Y }, 0, 2, WHITE);
    }

    /* The bottom strip uses the same floor tile Lee walks on in the game. */
    DrawRectangle(SCENE_X, FLOOR_Y, SCENE_WIDTH, bottom - FLOOR_Y, WOOD_COLOR);
    if (floor.id != 0) {
        for (int y = FLOOR_Y; y < bottom; y += floor.height * 2) {
            for (int x = SCENE_X; x < SCENE_X + SCENE_WIDTH; x += floor.width * 2) {
                DrawTextureEx(floor, (Vector2){ (float)x, (float)y }, 0, 2, WHITE);
            }
        }
    }

    /* Shelf, Lee, and the Goalie are the real block and character sprites. */
    if (shelf.id != 0) {
        DrawTextureEx(shelf, (Vector2){ 946, (float)(FLOOR_Y - shelf.height * 2) }, 0, 2, WHITE);
    }
    if (lee.id != 0) {
        DrawTextureEx(lee, (Vector2){ 802, (float)(FLOOR_Y - lee.height * 3) }, 0, 3, WHITE);
    }
    if (goalie.id != 0) {
        DrawTextureEx(goalie, (Vector2){ 1110, (float)(FLOOR_Y - goalie.height * 2) }, 0, 2, WHITE);
    }

    /* The three bath items preview the order of the run. */
    if (towel.id != 0) {
        DrawTextureEx(towel, (Vector2){ 930, 292 }, 0, 1.5f, WHITE);
    }
    if (toothpaste.id != 0) {
        DrawTextureEx(toothpaste, (Vector2){ 1000, 292 }, 0, 1.5f, WHITE);
    }
    if (soap.id != 0) {
        DrawTextureEx(soap, (Vector2){ 1070, 292 }, 0, 1.5f, WHITE);
    }

    /* A few bubbles keep the title tied to the collectible theme. */
    if (bubble.id != 0) {
        DrawTexture(bubble, 780, 320, WHITE);
        DrawTextureEx(bubble, (Vector2){ 900, 220 }, 0, 2, WHITE);
        DrawTexture(bubble, 1160, 260, WHITE);
    }
    EndScissorMode();

    /* Keep the route caption and frame over the sprite scene. */
    DrawRectangle(758, 616, 444, 42, INK_COLOR);
    DrawText("Library  /  Dorm corridor  /  Baths", 774, 628, 18, PAPER_COLOR);
    DrawRectangleLinesEx((Rectangle){ SCENE_X, MENU_Y, SCENE_WIDTH, MENU_HEIGHT }, 2, INK_COLOR);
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
