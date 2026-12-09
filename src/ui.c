#include "ui.h"
#include "paths.h"

#include <stdio.h>
#include <string.h>

enum { CANVAS_WIDTH = 1280, CANVAS_HEIGHT = 720, HUD_HEIGHT = 56 };

/* Paper and ink frame both the library slips and the bath scene. */
static const Color PAPER_COLOR = { 240, 231, 205, 255 };
static const Color PALE_COLOR = { 255, 247, 223, 255 };
static const Color INK_COLOR = { 36, 22, 18, 255 };
static const Color DARK_COLOR = { 53, 34, 33, 255 };
static const Color WOOD_COLOR = { 148, 99, 61, 255 };
static const Color MAROON_COLOR = { 129, 45, 67, 255 };
static const Color WARNING_COLOR = { 105, 33, 55, 255 };
static const Color CERAMIC_COLOR = { 201, 222, 217, 255 };
static const Color WATER_COLOR = { 155, 231, 227, 255 };
static const Color RULE_COLOR = { 171, 151, 117, 255 };

/* The HUD and result screens share the same pickup sprites as the world. */
static struct {
    Texture2D lee;
    Texture2D towel;
    Texture2D toothpaste;
    Texture2D soap;
} ui_art;

/* Keep loading optional so a missing art file still leaves a readable UI. */
static Texture2D load_if_present(const char *path)
{
    const char *full_path = asset_path(path);
    if (!FileExists(full_path)) {
        return (Texture2D){ 0 };
    }
    Texture2D texture = LoadTexture(full_path);
    if (texture.id != 0) {
        SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    }
    return texture;
}

/* Load the shared art once when the window opens. */
void ui_load_assets(void)
{
    ui_art.lee = load_if_present("sprites/character/lee.png");
    ui_art.towel = load_if_present("sprites/collectible/Towel.png");
    ui_art.toothpaste = load_if_present("sprites/collectible/Toothpaste.png");
    ui_art.soap = load_if_present("sprites/collectible/soap.png");
}

/* Release only the textures this module loaded. */
void ui_unload_assets(void)
{
    Texture2D *textures[] = {
        &ui_art.lee, &ui_art.towel, &ui_art.toothpaste, &ui_art.soap
    };
    for (size_t i = 0; i < sizeof textures / sizeof textures[0]; i++) {
        if (textures[i]->id != 0) {
            UnloadTexture(*textures[i]);
        }
        *textures[i] = (Texture2D){ 0 };
    }
}

/* The HUD shows a run clock, not the raw float seconds. */
static void format_time(char *out, size_t size, float seconds)
{
    if (seconds < 0.0f) {
        seconds = 0.0f;
    }
    const int total = (int)seconds;
    snprintf(out, size, "%02d:%02d", total / 60, total % 60);
}

/* Keep the same floor names on the HUD, clear slip, and menu. */
static const char *floor_name(int level)
{
    switch (level) {
        case 1: return "Library";
        case 2: return "Hallway";
        case 3: return "Bathrooms";
        default: return "";
    }
}

/* The strip uses a compact all-caps stage name at (24, 8). */
static const char *stage_name(int level)
{
    switch (level) {
        case 1: return "LIBRARY";
        case 2: return "HALLWAY";
        case 3: return "BATHROOMS";
        default: return "";
    }
}

/* The floor clear slip names the item that unlocked the next floor. */
static const char *item_name(int level)
{
    switch (level) {
        case 1: return "Towel";
        case 2: return "Toothpaste";
        case 3: return "Soap";
        default: return "";
    }
}

/* Each clear slip tells Lee where the next item waits. */
static const char *next_hint(int level)
{
    switch (level) {
        case 1: return "Next: find the toothpaste in the Hallway.";
        case 2: return "Next: find the soap in the Bathrooms.";
        default: return "Next: the bath is open.";
    }
}

/* The right-hand card uses the short floor label from the mockup. */
static const char *next_label(int level)
{
    return level == 1 ? "NEXT: HALLWAY" : "NEXT: BATHROOMS";
}

/* The same action button changes with the floor. */
static const char *continue_label(int level)
{
    return level == 1 ? "Continue to Hallway" : "Continue to Bathrooms";
}

/* Return the pickup texture that belongs to a floor. */
static Texture2D item_texture(int level)
{
    switch (level) {
        case 1: return ui_art.towel;
        case 2: return ui_art.toothpaste;
        default: return ui_art.soap;
    }
}

/* Draw the box with a two-pixel border, with the fill inside it. */
static void draw_box(int x, int y, int w, int h, Color fill, Color border)
{
    DrawRectangle(x, y, w, h, border);
    DrawRectangle(x + 2, y + 2, w - 4, h - 4, fill);
}

/* The empty hearts use the same outline as the filled hearts. */
static void draw_hearts(int x, int y, int hearts)
{
    static const char *shape[] = {
        " oo  oo  ", "o++oo++o ", "o++++++o ", "o++++++o ",
        " o++++o  ", "  o++o   ", "   oo    "
    };
    for (int i = 0; i < PLAYER_MAX_HEARTS; i++) {
        for (int row = 0; row < 7; row++) {
            for (int col = 0; col < 8; col++) {
                char pixel = shape[row][col];
                if (pixel == 'o' || (pixel == '+' && i < hearts)) {
                    DrawRectangle(x + i * 28 + col * 3, y + row * 3, 3, 3,
                                  MAROON_COLOR);
                }
            }
        }
    }
}

/* Show the fraction and compact pips together on the active encounter panel. */
static void draw_boss_panel(int hp, int max_hp)
{
    if (max_hp <= 0) {
        return;
    }

    DrawRectangle(971, 67, 285, 44, DARK_COLOR);
    DrawText("Professor HP", 985, 79, 18, PALE_COLOR);
    const char *fraction = TextFormat("%d/%d", hp, max_hp);
    DrawText(fraction, 1240 - MeasureText(fraction, 18), 79, 18, PALE_COLOR);

    for (int i = 0; i < max_hp; i++) {
        int x = 1112 + i * 18;
        DrawRectangleLines(x, 82, 14, 14, PALE_COLOR);
        if (i < hp) {
            DrawRectangle(x + 1, 83, 12, 12, PALE_COLOR);
        }
    }
}

/* Draw the compact strip and the optional boss panel below it. */
void ui_draw_hud(const player_t *player, int level, float elapsed,
                 const char *objective, bool boss_active,
                 int boss_hp, int boss_max_hp)
{
    if (player == NULL) {
        return;
    }

    DrawRectangle(0, 0, CANVAS_WIDTH, HUD_HEIGHT, PAPER_COLOR);
    DrawRectangle(0, HUD_HEIGHT - 2, CANVAS_WIDTH, 2, RULE_COLOR);

    /* Left group: stage name and the one current objective. */
    DrawText(stage_name(level), 24, 8, 15, MAROON_COLOR);
    if (objective != NULL) {
        DrawText(objective, 24, 26, 22, INK_COLOR);
        DrawText(objective, 25, 26, 22, INK_COLOR);
    }

    /* The run clock sits in the gap before the right-hand status groups. */
    char clock_text[8];
    char run_text[24];
    format_time(clock_text, sizeof clock_text, elapsed);
    snprintf(run_text, sizeof run_text, "RUN %s", clock_text);
    DrawText(run_text, 726 - MeasureText(run_text, 16), 20, 16, MAROON_COLOR);

    /* Keep all three labels and values on the same baseline across the strip. */
    DrawRectangle(738, 12, 2, 32, RULE_COLOR);
    DrawText("Health", 760, 19, 18, INK_COLOR);
    draw_hearts(822, 18, player->hearts);
    DrawText(TextFormat("%d/%d", player->hearts, PLAYER_MAX_HEARTS),
             913, 19, 18, INK_COLOR);

    DrawRectangle(963, 12, 2, 32, RULE_COLOR);
    DrawText("Lives", 982, 19, 18, INK_COLOR);
    const char *lives = TextFormat("%d", player->lives);
    const int lives_size = MeasureText(lives, 23) > 50 ? 10 : 23;
    const int lives_x = lives_size == 23 ? 1041 : 1084 - MeasureText(lives, lives_size);
    DrawText(lives, lives_x, (56 - lives_size) / 2, lives_size, INK_COLOR);

    DrawRectangle(1097, 12, 2, 32, RULE_COLOR);
    DrawText("Bubbles", 1116, 19, 18, INK_COLOR);
    const char *bubbles = TextFormat("%d", player->bubbles);
    const int bubbles_size = MeasureText(bubbles, 23) > 65 ? 12 : 23;
    const int bubbles_x = bubbles_size == 23 ? 1200 : 1256 - MeasureText(bubbles, bubbles_size);
    DrawText(bubbles, bubbles_x, (56 - bubbles_size) / 2, bubbles_size, INK_COLOR);

    if (boss_active) {
        draw_boss_panel(boss_hp, boss_max_hp);
    }
}

/* One box handles prompts, warnings, save errors, and door hints. */
void ui_draw_message(const char *text, bool warning)
{
    if (text == NULL || text[0] == '\0') {
        return;
    }

    /* The first token is a keycap only for ladder controls or a named warning. */
    const char *key = NULL;
    if (strncmp(text, "E  ", 3) == 0) {
        key = "E";
        text += 3;
    } else if (strncmp(text, "W/S  ", 5) == 0) {
        key = "W/S";
        text += 5;
    } else if (strncmp(text, "! ", 2) == 0) {
        key = "!";
        text += 2;
    }

    /* Size the card around the live message, including its keycap if present. */
    const int size = warning ? 23 : 20;
    const int key_width = key != NULL ? MeasureText(key, 17) + 18 : 0;
    const int text_x = 34 + (key != NULL ? key_width + 10 : 0);
    const int width = text_x - 24 + MeasureText(text, size) + 12;
    const Color fill = warning ? WARNING_COLOR : DARK_COLOR;
    DrawRectangle(24, 67, width, 44, fill);
    if (key != NULL) {
        if (warning) {
            DrawRectangle(34, 76, key_width, 26, PALE_COLOR);
        } else {
            DrawRectangleLines(34, 76, key_width, 26, PALE_COLOR);
        }
        DrawText(key, 43, 81, 17, warning ? fill : PALE_COLOR);
    }
    DrawText(text, text_x, warning ? 77 : 78, size, PALE_COLOR);
}

/* Keep the world visible but quiet under a checkout slip. */
static void dim_scene(void)
{
    DrawRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, Fade(INK_COLOR, 0.72f));
}

/* Label a keyboard shortcut like a small key on the receipt. */
static void draw_key_hint(int x, int y, const char *key, const char *action,
                          Color fill, Color text)
{
    const int key_width = MeasureText(key, 16) + 20;
    draw_box(x, y, key_width, 28, fill, text);
    DrawText(key, x + 10, y + 6, 16, text);
    DrawText(action, x + key_width + 14, y + 4, 20, text);
}

/* Draw the paper card with the six-pixel maroon rule from the mockups. */
static void draw_result_card(int x, int y, int w, int h)
{
    DrawRectangle(x + 6, y + 6, w, h, INK_COLOR);
    DrawRectangle(x, y, w, h, PAPER_COLOR);
    DrawRectangle(x, y, w, 6, MAROON_COLOR);
}

/* The focused row combines a maroon fill with a > marker. */
static void draw_action_row(int x, int y, int w, int h, const char *label)
{
    DrawRectangle(x, y, w, h, MAROON_COLOR);
    DrawRectangleLinesEx((Rectangle){ (float)x, (float)y, (float)w, (float)h }, 2, INK_COLOR);
    DrawText(">", x + 18, y + 12, 22, PAPER_COLOR);
    DrawText(label, x + 44, y + 11, 24, PAPER_COLOR);
}

/* The pause card shows the controls without accepting input itself. */
void ui_draw_pause(void)
{
    dim_scene();
    draw_box(384, 196, 512, 328, PAPER_COLOR, INK_COLOR);
    DrawText("Paused", 416, 228, 52, INK_COLOR);
    DrawText("Lee's bath can wait.", 416, 294, 20, INK_COLOR);
    DrawRectangle(416, 330, 448, 2, WOOD_COLOR);
    draw_key_hint(416, 354, "P / Esc", "Resume", PAPER_COLOR, MAROON_COLOR);
    draw_key_hint(416, 405, "R", "Restart floor", PAPER_COLOR, INK_COLOR);
    draw_key_hint(416, 456, "Q", "Save and return to menu", PAPER_COLOR, INK_COLOR);
}

/* Draw the pickup icon in the clear slip's right-hand card. */
static void draw_clear_item(int level)
{
    const Texture2D texture = item_texture(level);
    const Rectangle card = { 854, 150, 250, 148 };

    DrawRectangleRec(card, CERAMIC_COLOR);
    if (texture.id != 0) {
        const Rectangle src = { 0, 0, (float)texture.width, (float)texture.height };
        const Rectangle dst = { card.x + 65, card.y + 14, 120, 120 };
        DrawTexturePro(texture, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
    } else {
        DrawRectangle(904, 184, 150, 92, MAROON_COLOR);
    }

    DrawText(TextFormat("%s collected", item_name(level)), 854, 356, 22, INK_COLOR);
    DrawText(next_label(level), 854, 397, 16, MAROON_COLOR);
}

/* Present the completed floor like an item checked off at the library. */
void ui_draw_level_clear(int level, float floor_time, float run_time,
                         int floor_bubbles, int lives)
{
    char floor_clock[8];
    char run_clock[8];
    format_time(floor_clock, sizeof floor_clock, floor_time);
    format_time(run_clock, sizeof run_clock, run_time);

    dim_scene();
    draw_result_card(136, 96, 1008, 508);

    DrawText(TextFormat("FLOOR %d / COMPLETE", level), 182, 140, 16, MAROON_COLOR);
    DrawText(TextFormat("%s cleared", floor_name(level)), 182, 174, 46, INK_COLOR);
    DrawText(next_hint(level), 182, 278, 22, INK_COLOR);

    DrawRectangle(182, 342, 584, 2, WOOD_COLOR);
    DrawText(TextFormat("%s  FLOOR TIME   /   %d BUBBLES", floor_clock, floor_bubbles),
             182, 364, 16, INK_COLOR);
    DrawText(TextFormat("RUN %s   /   %d LIVES LEFT", run_clock, lives),
             182, 390, 14, MAROON_COLOR);

    draw_action_row(182, 429, 380, 52, continue_label(level));
    DrawText("ENTER  CONFIRM", 582, 440, 14, INK_COLOR);
    DrawText("ESC  SAVE & MENU", 582, 464, 12, MAROON_COLOR);

    /* The vertical rule splits the stats from the collected item. */
    DrawRectangle(815, 115, 2, 443, WOOD_COLOR);
    draw_clear_item(level);
}

/* Keep the retry card in the same paper layout as the floor results. */
void ui_draw_game_over(int level, float run_time, int bubbles)
{
    char run_clock[8];
    format_time(run_clock, sizeof run_clock, run_time);

    dim_scene();
    draw_result_card(136, 96, 1008, 508);

    /* The left column gives the run summary and actual keyboard shortcuts. */
    DrawText("GAME OVER", 182, 140, 16, MAROON_COLOR);
    DrawText("Out of lives", 182, 174, 46, INK_COLOR);
    DrawText("Retry to start a new run from the Library.", 182, 263, 22, INK_COLOR);
    DrawRectangle(182, 323, 584, 2, RULE_COLOR);
    DrawText(TextFormat("%s  /  %s RUN TIME  /  %d BUBBLES",
                        floor_name(level), run_clock, bubbles),
             182, 350, 17, INK_COLOR);
    draw_action_row(182, 407, 360, 52, "Retry from Library");
    DrawText("ENTER  CONFIRM", 562, 425, 14, INK_COLOR);
    draw_key_hint(182, 480, "Esc", "Return to menu", PAPER_COLOR, INK_COLOR);

    /* The right column echoes the mockup's lives readout. */
    DrawRectangle(815, 115, 2, 443, RULE_COLOR);
    DrawText("0", 979 - MeasureText("0", 96) / 2, 224, 96, MAROON_COLOR);
    const char *label = "Lives remaining";
    DrawText(label, 979 - MeasureText(label, 22) / 2, 336, 22, INK_COLOR);
}

/* Tile the room and draw solo Lee in the tub with the run's bath items. */
static void draw_bath_scene(void)
{
    const Color grout = { 183, 208, 203, 255 };
    const Color floor = { 159, 192, 186, 255 };
    const Color rim_shadow = { 83, 119, 117, 255 };
    const Color enamel = { 232, 238, 219, 255 };
    const Color basin = { 127, 181, 190, 255 };

    /* The ceramic wall ends at the floor seam behind the tub. */
    DrawRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, (Color){ 196, 218, 214, 255 });
    for (int y = 0; y < 456; y += 128) {
        DrawRectangle(0, y, CANVAS_WIDTH, 4, grout);
    }
    for (int x = 4; x < CANVAS_WIDTH; x += 128) {
        DrawRectangle(x, 0, 4, 456, grout);
    }
    DrawRectangle(0, 456, CANVAS_WIDTH, 264, floor);
    DrawRectangle(0, 452, CANVAS_WIDTH, 8, rim_shadow);

    /* Set the towel on the right-hand shelf. */
    DrawRectangle(832, 192, 180, 12, rim_shadow);
    DrawRectangle(832, 184, 180, 8, enamel);
    if (ui_art.towel.id != 0) {
        DrawTextureEx(ui_art.towel, (Vector2){ 862, 88 }, 0.0f, 3.0f, WHITE);
    }

    /* Draw the feet and tub body before painting the rim and water. */
    DrawEllipse(640, 525, 380, 21, Fade(rim_shadow, 0.38f));
    DrawRectangle(364, 495, 32, 29, rim_shadow);
    DrawRectangle(892, 495, 32, 29, rim_shadow);
    DrawRectangleRounded((Rectangle){ 260, 358, 760, 150 }, 0.7f, 8, rim_shadow);
    DrawRectangleRounded((Rectangle){ 268, 358, 744, 138 }, 0.7f, 8, enamel);
    DrawRectangleRounded((Rectangle){ 292, 358, 696, 126 }, 0.62f, 8,
                         (Color){ 207, 223, 213, 255 });

    DrawRectangleRounded((Rectangle){ 244, 316, 792, 84 }, 1.0f, 10, rim_shadow);
    DrawRectangleRounded((Rectangle){ 252, 316, 776, 76 }, 1.0f, 10, enamel);
    DrawRectangleRounded((Rectangle){ 272, 328, 736, 48 }, 1.0f, 10, basin);
    DrawRectangle(308, 340, 148, 4, WATER_COLOR);
    DrawRectangle(732, 348, 168, 4, WATER_COLOR);

    /* Crop Lee at the waterline and overlap the crop with foreground foam. */
    if (ui_art.lee.id != 0) {
        const Rectangle src = { 0, 0, (float)ui_art.lee.width, 39 };
        const Rectangle dst = { 461, 185, src.width * 4.5f, src.height * 4.5f };
        DrawTexturePro(ui_art.lee, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
    }

    for (int x = 496; x <= 640; x += 144) {
        DrawEllipse(x, 360, 36, 12, PALE_COLOR);
        DrawCircle(x - 16, 352, 12, PALE_COLOR);
        DrawCircle(x + 3, 346, 14, PALE_COLOR);
        DrawCircle(x + 19, 354, 13, PALE_COLOR);
    }
    if (ui_art.soap.id != 0) {
        DrawTextureEx(ui_art.soap, (Vector2){ 895, 302 }, 0.0f, 1.25f, WHITE);
    }
}

/* Give the last word to Lee and keep the credits clear of the bath. */
void ui_draw_ending(int bubbles, float elapsed)
{
    char run_clock[8];
    format_time(run_clock, sizeof run_clock, elapsed);

    draw_bath_scene();

    /* Keep the run details and menu controls out of the dialogue panel. */
    DrawText("RUN COMPLETE", 104, 36, 16, MAROON_COLOR);
    DrawText(TextFormat("%s RUN TIME  /  %d BUBBLES", run_clock, bubbles),
             104, 61, 18, INK_COLOR);
    DrawText("Chrivin C. Omega, Rich S. Plaza, Joseph Franco Senaca",
             104, 91, 15, INK_COLOR);
    DrawText("CMSC 11 team  /  Built with raylib", 104, 113, 14, INK_COLOR);
    draw_key_hint(918, 39, "Enter / Esc", "Return to menu", CERAMIC_COLOR, INK_COLOR);

    /* A maroon speaker badge and two lines of dialogue anchor the scene. */
    DrawRectangle(112, 552, 1056, 140, Fade(INK_COLOR, 0.25f));
    draw_box(104, 544, 1056, 140, PAPER_COLOR, INK_COLOR);
    DrawRectangle(143, 565, 59, 28, MAROON_COLOR);
    DrawText("LEE", 157, 571, 16, PALE_COLOR);
    DrawText("Maybe the real bath was the projects", 143, 603, 29, INK_COLOR);
    DrawText("crammed along the way.", 143, 640, 29, INK_COLOR);
}
