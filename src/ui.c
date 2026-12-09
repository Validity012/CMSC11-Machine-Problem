#include "ui.h"
#include "paths.h"

#include <math.h>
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
static const Color DANGER_COLOR = { 179, 58, 43, 255 };

/* The HUD and result screens share the same pickup sprites as the world. */
static struct {
    Texture2D lee;
    Texture2D towel;
    Texture2D toothpaste;
    Texture2D soap;
    Texture2D bubble;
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
    ui_art.bubble = load_if_present("sprites/collectible/bubble.png");
}

/* Release only the textures this module loaded. */
void ui_unload_assets(void)
{
    Texture2D *textures[] = {
        &ui_art.lee, &ui_art.towel, &ui_art.toothpaste, &ui_art.soap, &ui_art.bubble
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
        case 2: return "Dorm corridor";
        case 3: return "Dorm baths";
        default: return "";
    }
}

/* The strip uses a compact all-caps stage name at (24, 8). */
static const char *stage_name(int level)
{
    switch (level) {
        case 1: return "LIBRARY";
        case 2: return "DORM CORRIDOR";
        case 3: return "DORM BATHS";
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
        case 1: return "Next: find the toothpaste in the corridor.";
        case 2: return "Next: find the soap in the baths.";
        default: return "Next: the bath is open.";
    }
}

/* The right-hand card uses the short floor label from the mockup. */
static const char *next_label(int level)
{
    return level == 1 ? "NEXT: CORRIDOR" : "NEXT: BATHS";
}

/* The same action button changes with the floor. */
static const char *continue_label(int level)
{
    return level == 1 ? "Continue to corridor" : "Continue to baths";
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

/* Use solid and faded pixel hearts so maximum health is always visible. */
static void draw_hearts(int x, int y, int hearts)
{
    for (int i = 0; i < PLAYER_MAX_HEARTS; i++) {
        const int left = x + i * 20;
        const Color color = i < hearts ? MAROON_COLOR : Fade(WOOD_COLOR, 0.35f);
        DrawRectangle(left, y + 1, 7, 4, color);
        DrawRectangle(left + 9, y + 1, 7, 4, color);
        DrawRectangle(left, y + 5, 16, 5, color);
        DrawRectangle(left + 3, y + 10, 10, 3, color);
        DrawRectangle(left + 6, y + 13, 4, 2, color);
    }
}

/* Draw the boss HP panel only while the fight is actually active. */
static void draw_boss_panel(int hp, int max_hp)
{
    if (max_hp <= 0) {
        return;
    }
    if (hp < 0) hp = 0;
    if (hp > max_hp) hp = max_hp;

    DrawRectangle(971, 67, 285, 44, DARK_COLOR);
    DrawRectangle(971, 67, 285, 2, MAROON_COLOR);
    DrawText("PROFESSOR HP", 987, 76, 14, PAPER_COLOR);

    const char *fraction = TextFormat("%d/%d", hp, max_hp);
    DrawText(fraction, 1240 - MeasureText(fraction, 14), 76, 14, PAPER_COLOR);

    /* Each block repeats the numeric fraction without relying on color alone. */
    for (int i = 0; i < max_hp; i++) {
        const Color fill = i < hp ? DANGER_COLOR : Fade(PAPER_COLOR, 0.25f);
        DrawRectangle(987 + i * 51, 95, 45, 8, fill);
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
    DrawRectangle(0, HUD_HEIGHT - 2, CANVAS_WIDTH, 2, WOOD_COLOR);

    /* Left group: stage name and the one current objective. */
    DrawText(stage_name(level), 24, 8, 15, MAROON_COLOR);
    DrawText(objective != NULL ? objective : "", 24, 26, 22, INK_COLOR);

    /* The run clock sits in the gap before the right-hand status groups. */
    char clock_text[8];
    char run_text[24];
    format_time(clock_text, sizeof clock_text, elapsed);
    snprintf(run_text, sizeof run_text, "RUN %s", clock_text);
    DrawText(run_text, 726 - MeasureText(run_text, 16), 20, 16, MAROON_COLOR);

    DrawRectangle(736, 8, 2, 40, Fade(WOOD_COLOR, 0.55f));
    DrawText("HEALTH", 760, 8, 14, MAROON_COLOR);
    draw_hearts(760, 27, player->hearts);
    const char *health = TextFormat("%d/%d", player->hearts, PLAYER_MAX_HEARTS);
    DrawText(health, 828, 25, 20, INK_COLOR);

    DrawRectangle(960, 8, 2, 40, Fade(WOOD_COLOR, 0.55f));
    DrawText("LIVES", 982, 8, 14, MAROON_COLOR);
    DrawText(TextFormat("%d", player->lives), 982, 25, 24, INK_COLOR);

    DrawRectangle(1094, 8, 2, 40, Fade(WOOD_COLOR, 0.55f));
    DrawText("BUBBLES", 1116, 8, 14, MAROON_COLOR);
    DrawText(TextFormat("%d", player->bubbles), 1116, 25, 24, INK_COLOR);

    /* A small bubble icon repeats the bubble counter without new art. */
    if (ui_art.bubble.id != 0) {
        Rectangle src = { 0, 0, (float)ui_art.bubble.width,
                          (float)ui_art.bubble.height };
        Rectangle dst = { 1184, 27, 20, 20 };
        DrawTexturePro(ui_art.bubble, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
    }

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

    const int size = warning ? 21 : 20;
    const int width = MeasureText(text, size) + 28;
    const Color fill = warning ? WARNING_COLOR : DARK_COLOR;
    const Color border = warning ? DANGER_COLOR : PAPER_COLOR;

    draw_box(24, 67, width, 42, fill, border);
    DrawText(text, 38, 77, size, PAPER_COLOR);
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

/* Rotate one point around the stamp center. */
static Vector2 rotate_point(Vector2 point, float radians)
{
    const float cosine = cosf(radians);
    const float sine = sinf(radians);
    return (Vector2){
        point.x * cosine - point.y * sine,
        point.x * sine + point.y * cosine
    };
}

/* The rotated OVERDUE stamp keeps its own drawn border, no new art. */
static void draw_stamp(int center_x, int center_y, const char *text, Color color)
{
    const int width = MeasureText(text, 24) + 28;
    const int height = 44;
    const float angle = -8.0f * DEG2RAD;
    const Vector2 local[4] = {
        { -width * 0.5f, -height * 0.5f },
        {  width * 0.5f, -height * 0.5f },
        {  width * 0.5f,  height * 0.5f },
        { -width * 0.5f,  height * 0.5f }
    };
    Vector2 corners[4];

    for (int i = 0; i < 4; i++) {
        Vector2 rotated = rotate_point(local[i], angle);
        corners[i] = (Vector2){ center_x + rotated.x, center_y + rotated.y };
    }
    for (int i = 0; i < 4; i++) {
        DrawLineEx(corners[i], corners[(i + 1) % 4], 3.0f, color);
    }

    const Vector2 origin = { MeasureText(text, 24) * 0.5f, 12.0f };
    DrawTextPro(GetFontDefault(), text, (Vector2){ (float)center_x, (float)center_y },
                origin, angle, 24, 2.0f, color);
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

    draw_action_row(182, 429, 335, 52, continue_label(level));
    DrawText("ENTER  CONFIRM", 537, 448, 14, INK_COLOR);
    DrawText("ESC  MENU", 537, 470, 12, MAROON_COLOR);

    /* The vertical rule splits the stats from the collected item. */
    DrawRectangle(815, 115, 2, 443, WOOD_COLOR);
    draw_clear_item(level);
}

/* Stamp the dark slip and show both ways out of the game-over screen. */
void ui_draw_game_over(int level, float run_time, int bubbles)
{
    char run_clock[8];
    format_time(run_clock, sizeof run_clock, run_time);

    dim_scene();
    draw_result_card(314, 157, 620, 393);

    DrawText("RUN ENDED", 354, 183, 14, MAROON_COLOR);
    DrawText("OUT OF LIVES.", 354, 202, 40, INK_COLOR);
    DrawText("Lee never made it to the bath.", 354, 265, 19, INK_COLOR);
    DrawText(TextFormat("Floor %d  /  %s  /  %d bubbles", level, run_clock, bubbles),
             354, 291, 19, INK_COLOR);

    DrawRectangle(354, 326, 544, 2, INK_COLOR);
    draw_action_row(354, 345, 550, 49, "Retry from Floor 1");
    DrawText("ENTER", 831, 363, 14, PAPER_COLOR);
    draw_key_hint(354, 410, "Esc", "Return to main menu", PAPER_COLOR, INK_COLOR);
    DrawText("No high score is added for a run that did not reach the bath.",
             354, 482, 13, INK_COLOR);
    DrawText("Continue remains available only if a save exists.",
             354, 500, 13, INK_COLOR);

    draw_stamp(838, 210, "OVERDUE", MAROON_COLOR);
}

/* Tile the room and draw solo Lee in the tub with the run's bath items. */
static void draw_bath_scene(void)
{
    const Color grout = { 183, 208, 203, 255 };
    const Color floor = { 159, 192, 186, 255 };
    const Color rim_shadow = { 83, 119, 117, 255 };
    const Color enamel = { 232, 238, 219, 255 };
    const Color basin = { 127, 181, 190, 255 };

    DrawRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, CERAMIC_COLOR);
    for (int y = 0; y < 456; y += 128) {
        DrawRectangle(0, y, CANVAS_WIDTH, 4, grout);
    }
    for (int x = 4; x < CANVAS_WIDTH; x += 128) {
        DrawRectangle(x, 0, 4, 456, grout);
    }
    DrawRectangle(0, 456, CANVAS_WIDTH, 264, floor);
    DrawRectangle(0, 452, CANVAS_WIDTH, 8, rim_shadow);

    DrawRectangle(832, 194, 180, 12, rim_shadow);
    DrawRectangle(832, 186, 180, 8, enamel);
    if (ui_art.towel.id != 0) {
        DrawTextureEx(ui_art.towel, (Vector2){ 862, 115 }, 0.0f, 2.0f, WHITE);
    }

    DrawEllipse(640, 500, 380, 21, Fade(rim_shadow, 0.38f));
    DrawRectangle(363, 476, 32, 29, rim_shadow);
    DrawRectangle(885, 476, 32, 29, rim_shadow);
    DrawRectangleRounded((Rectangle){ 260, 350, 760, 150 }, 0.7f, 8, rim_shadow);
    DrawRectangleRounded((Rectangle){ 268, 350, 744, 140 }, 0.7f, 8, enamel);
    DrawRectangleRounded((Rectangle){ 292, 350, 696, 125 }, 0.62f, 8,
                         (Color){ 207, 223, 213, 255 });

    DrawRectangleRounded((Rectangle){ 244, 310, 792, 84 }, 1.0f, 10, rim_shadow);
    DrawRectangleRounded((Rectangle){ 252, 310, 776, 75 }, 1.0f, 10, enamel);
    DrawRectangleRounded((Rectangle){ 272, 322, 736, 49 }, 1.0f, 10, basin);
    DrawRectangle(308, 336, 132, 4, WATER_COLOR);
    DrawRectangle(738, 349, 136, 4, WATER_COLOR);

    if (ui_art.lee.id != 0) {
        const Rectangle src = { 0, 0, (float)ui_art.lee.width,
                                (float)ui_art.lee.height * 0.67f };
        const Rectangle dst = { 500, 222, src.width * 3, src.height * 3 };
        DrawTexturePro(ui_art.lee, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
    }
    DrawEllipse(514, 354, 37, 13, PALE_COLOR);
    DrawEllipse(615, 353, 40, 13, PALE_COLOR);
    if (ui_art.soap.id != 0) {
        DrawTextureEx(ui_art.soap, (Vector2){ 895, 310 }, 0.0f, 1.3f, WHITE);
    }
    if (ui_art.bubble.id != 0) {
        DrawTextureEx(ui_art.bubble, (Vector2){ 463, 309 }, 0.0f, 1.0f, WHITE);
        DrawTextureEx(ui_art.bubble, (Vector2){ 669, 286 }, 0.0f, 1.4f, WHITE);
    }
}

/* Give the last word to the approved solo dialogue, then credit the team. */
void ui_draw_ending(int bubbles, float elapsed)
{
    char run_clock[8];
    format_time(run_clock, sizeof run_clock, elapsed);

    draw_bath_scene();
    DrawText("RUN COMPLETE", 96, 36, 16, MAROON_COLOR);
    DrawText("FINALLY.", 96, 58, 56, INK_COLOR);
    DrawText(TextFormat("THE BATH  /  %s  /  %d BUBBLES", run_clock, bubbles),
             96, 124, 18, INK_COLOR);

    /* The dialogue slip uses the maroon LEE badge from the bath revision. */
    DrawRectangle(102, 512, 1090, 152, INK_COLOR);
    DrawRectangle(96, 506, 1090, 152, PAPER_COLOR);
    DrawRectangleLinesEx((Rectangle){ 96, 506, 1090, 152 }, 2, WOOD_COLOR);
    DrawRectangle(120, 526, 64, 26, MAROON_COLOR);
    DrawText("LEE", 132, 531, 16, PAPER_COLOR);
    DrawText("Maybe the real bath was the projects crammed along the way.",
             120, 566, 22, INK_COLOR);

    DrawText("THANKS FOR PLAYING", 120, 602, 15, MAROON_COLOR);
    DrawText("Chrivin C. Omega, Rich S. Plaza, Joseph Franco Senaca",
             120, 622, 13, INK_COLOR);
    DrawText("CMSC 11 team  /  Built with raylib", 120, 640, 12, WOOD_COLOR);

    // The footer sits on its own dark strip so the pale action text is readable.
    DrawRectangle(988, 660, 214, 36, DARK_COLOR);
    draw_key_hint(1000, 664, "Enter / Esc", "Menu", DARK_COLOR, PAPER_COLOR);
}
