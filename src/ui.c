#include "ui.h"

enum { CANVAS_WIDTH = 1280, CANVAS_HEIGHT = 720, HUD_HEIGHT = 56 };

/* Paper and ink frame both the library slips and the bath scene. */
static const Color PAPER_COLOR = { 240, 231, 205, 255 };
static const Color INK_COLOR = { 36, 22, 18, 255 };
static const Color WOOD_COLOR = { 148, 99, 61, 255 };
static const Color MAROON_COLOR = { 129, 45, 67, 255 };
static const Color CERAMIC_COLOR = { 201, 222, 217, 255 };
static const Color BUBBLE_COLOR = { 155, 231, 227, 255 };
static const Color GOLD_COLOR = { 217, 164, 65, 255 };
static const Color DANGER_COLOR = { 179, 58, 43, 255 };

/* Show the same floor names on the HUD and the checkout slip. */
static const char *floor_name(int level)
{
    switch (level) {
        case 1: return "Library";
        case 2: return "Dorm corridor";
        case 3: return "Dorm baths";
        default: return "";
    }
}

/* Draw the box with a two-pixel border, with the fill inside it. */
static void draw_box(int x, int y, int w, int h, Color fill, Color border)
{
    DrawRectangle(x, y, w, h, border);
    DrawRectangle(x + 2, y + 2, w - 4, h - 4, fill);
}

/* Put a short label above a HUD value. */
static void draw_hud_value(const char *label, const char *value, int x)
{
    DrawText(label, x, 8, 14, MAROON_COLOR);
    DrawText(value, x, 25, 20, INK_COLOR);
}

/* Use solid and faded pixel hearts so maximum health is always visible. */
static void draw_hearts(int x, int y, int hearts)
{
    for (int i = 0; i < PLAYER_MAX_HEARTS; i++) {
        int left = x + i * 26;
        Color color = i < hearts ? MAROON_COLOR : Fade(WOOD_COLOR, 0.38f);
        DrawRectangle(left, y + 2, 8, 4, color);
        DrawRectangle(left + 10, y + 2, 8, 4, color);
        DrawRectangle(left, y + 6, 18, 6, color);
        DrawRectangle(left + 3, y + 12, 12, 3, color);
        DrawRectangle(left + 6, y + 15, 6, 3, color);
    }
}

/* An acquired item has a check mark as well as a filled slot. */
static void draw_item_slot(int x, int width, const char *label, bool acquired)
{
    draw_box(x, 10, width, 34, acquired ? GOLD_COLOR : PAPER_COLOR, WOOD_COLOR);
    if (acquired) {
        const float left = (float)x;
        DrawLineEx((Vector2){ left + 10, 27 }, (Vector2){ left + 14, 31 }, 2, INK_COLOR);
        DrawLineEx((Vector2){ left + 14, 31 }, (Vector2){ left + 20, 22 }, 2, INK_COLOR);
    } else {
        DrawRectangle(x + 11, 26, 8, 2, WOOD_COLOR);
    }
    DrawText(label, x + 27, 19, 16, INK_COLOR);
}

/* Draw the counters and inventory without covering more than 56 pixels. */
void ui_draw_hud(const player_t *player, int level, float elapsed,
                 bool goalie_active, int goalie_hp, int goalie_max_hp)
{
    DrawRectangle(0, 0, CANVAS_WIDTH, HUD_HEIGHT, PAPER_COLOR);
    DrawRectangle(0, HUD_HEIGHT - 2, CANVAS_WIDTH, 2, WOOD_COLOR);

    draw_hud_value(TextFormat("FLOOR %d", level), floor_name(level), 18);
    draw_hud_value("ELAPSED TIME", TextFormat("%.1f s", elapsed), 210);
    draw_hud_value("BUBBLES", TextFormat("%d", player->bubbles), 402);
    draw_hud_value("LIVES", TextFormat("%d", player->lives), 504);
    DrawText("HEARTS", 603, 8, 14, MAROON_COLOR);
    draw_hearts(603, 25, player->hearts);

    draw_item_slot(719, 96, "Towel", player->has_towel);
    draw_item_slot(823, 128, "Toothpaste", player->has_toothpaste);
    draw_item_slot(959, 88, "Soap", player->has_soap);

    if (goalie_active && goalie_max_hp > 0) {
        int hp = goalie_hp < 0 ? 0 : goalie_hp;
        if (hp > goalie_max_hp) hp = goalie_max_hp;
        const char *amount = TextFormat("%d / %d", hp, goalie_max_hp);
        DrawText("GOALIE", 1080, 8, 14, MAROON_COLOR);
        DrawText(amount, 1262 - MeasureText(amount, 14), 8, 14, INK_COLOR);
        draw_box(1080, 26, 182, 16, PAPER_COLOR, INK_COLOR);
        int fill_width = (int)(178.0f * hp / goalie_max_hp);
        if (fill_width > 0) DrawRectangle(1082, 28, fill_width, 12, DANGER_COLOR);
    }
}

/* Draw the boss tell as a wide slip so it is readable while dodging. */
void ui_draw_telegraph(const char *text)
{
    if (text == NULL || text[0] == '\0') {
        return;
    }

    int width = MeasureText(text, 24);
    int x = (CANVAS_WIDTH - width) / 2;
    draw_box(x - 20, 590, width + 40, 42, PAPER_COLOR, DANGER_COLOR);
    DrawText(text, x, 599, 24, DANGER_COLOR);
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
    int key_width = MeasureText(key, 16) + 20;
    draw_box(x, y, key_width, 28, fill, text);
    DrawText(key, x + 10, y + 6, 16, text);
    DrawText(action, x + key_width + 14, y + 4, 20, text);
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

/* Align the amounts with the right-hand edge of the slip. */
static void draw_slip_row(int y, const char *label, const char *amount)
{
    DrawText(label, 392, y, 22, INK_COLOR);
    DrawText(amount, 888 - MeasureText(amount, 22), y, 22, INK_COLOR);
}

/* Present the completed floor like an item checked off at the library. */
void ui_draw_level_clear(int level, float level_time, int bubbles, int lives)
{
    dim_scene();
    draw_box(360, 174, 560, 372, PAPER_COLOR, INK_COLOR);
    DrawText(floor_name(level), 392, 214, 22, INK_COLOR);
    DrawText(TextFormat("Floor %d cleared", level), 392, 249, 42, INK_COLOR);
    draw_box(771, 209, 117, 32, PAPER_COLOR, MAROON_COLOR);
    DrawText("CLEARED", 787, 217, 18, MAROON_COLOR);
    DrawRectangle(392, 307, 496, 2, WOOD_COLOR);
    draw_slip_row(328, "Floor time", TextFormat("%.1f s", level_time));
    draw_slip_row(368, "Bubbles", TextFormat("%d", bubbles));
    draw_slip_row(408, "Lives left", TextFormat("%d", lives));
    DrawRectangle(392, 449, 496, 2, WOOD_COLOR);
    draw_key_hint(392, 479, "Enter", "Continue", PAPER_COLOR, MAROON_COLOR);
}

/* Stamp the dark slip and show both ways out of the game-over screen. */
void ui_draw_game_over(void)
{
    DrawRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, INK_COLOR);
    draw_box(330, 184, 620, 352, MAROON_COLOR, PAPER_COLOR);
    DrawText("OUT OF LIVES", 366, 226, 48, PAPER_COLOR);
    DrawText("Lee didn't make it to the bath.", 366, 290, 21, PAPER_COLOR);
    draw_box(750, 332, 164, 44, PAPER_COLOR, DANGER_COLOR);
    DrawText("OVERDUE", 771, 342, 24, DANGER_COLOR);
    DrawRectangle(366, 392, 548, 2, PAPER_COLOR);
    draw_key_hint(366, 416, "Enter", "Retry from Floor 1", MAROON_COLOR, PAPER_COLOR);
    draw_key_hint(366, 466, "Esc", "Return to menu", MAROON_COLOR, PAPER_COLOR);
}

/* Tile the room and draw two pixel-art bathers behind the high tub wall. */
static void draw_bath_scene(void)
{
    DrawRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, CERAMIC_COLOR);
    for (int y = 0; y < 412; y += 80) {
        DrawRectangle(0, y, CANVAS_WIDTH, 2, Fade(WOOD_COLOR, 0.24f));
    }
    for (int x = 0; x < CANVAS_WIDTH; x += 128) {
        DrawRectangle(x, 0, 2, 412, Fade(WOOD_COLOR, 0.24f));
    }
    DrawRectangle(0, 412, CANVAS_WIDTH, 308, INK_COLOR);

    draw_box(272, 241, 736, 157, BUBBLE_COLOR, INK_COLOR);
    DrawRectangle(305, 265, 670, 2, CERAMIC_COLOR);
    DrawRectangle(542, 219, 12, 24, INK_COLOR);
    DrawRectangle(542, 219, 42, 10, INK_COLOR);

    /* Lee's hair and Goalie's mask keep the two heads distinct. */
    draw_box(399, 195, 51, 57, GOLD_COLOR, INK_COLOR);
    DrawRectangle(394, 190, 52, 19, INK_COLOR);
    DrawRectangle(394, 209, 16, 16, INK_COLOR);
    DrawRectangle(435, 218, 4, 6, INK_COLOR);
    draw_box(814, 194, 48, 58, PAPER_COLOR, INK_COLOR);
    DrawRectangle(810, 193, 56, 12, MAROON_COLOR);
    DrawRectangle(822, 217, 8, 4, INK_COLOR);
    DrawRectangle(847, 217, 8, 4, INK_COLOR);
    DrawRectangle(834, 234, 9, 4, INK_COLOR);

    DrawCircle(475, 229, 10, BUBBLE_COLOR);
    DrawCircle(777, 210, 9, BUBBLE_COLOR);
    DrawCircle(757, 233, 14, BUBBLE_COLOR);
    draw_box(252, 281, 776, 28, PAPER_COLOR, INK_COLOR);
    draw_box(270, 307, 740, 92, CERAMIC_COLOR, INK_COLOR);
    DrawRectangle(304, 352, 672, 2, Fade(WOOD_COLOR, 0.38f));
}

/* Give the last word to the proposal's dialogue, then credit the team. */
void ui_draw_ending(int bubbles, float elapsed)
{
    draw_bath_scene();
    DrawText("Finally, a bath.", 96, 62, 60, INK_COLOR);
    draw_box(96, 426, 1088, 102, PAPER_COLOR, WOOD_COLOR);
    DrawText("Lee: Maybe the real bath was the projects crammed along the way.",
             120, 466, 23, INK_COLOR);

    DrawText(TextFormat("Bubbles: %d     Run time: %.1f s", bubbles, elapsed),
             96, 555, 22, GOLD_COLOR);
    DrawText("THANKS FOR PLAYING", 96, 597, 30, PAPER_COLOR);
    DrawText("Chrivin C. Omega, Rich S. Plaza, Joseph Franco Senaca",
             96, 646, 18, PAPER_COLOR);
    DrawText("CMSC 11 team  /  Built with raylib", 96, 676, 16, CERAMIC_COLOR);
    draw_key_hint(928, 644, "Enter", "Return to menu", INK_COLOR, PAPER_COLOR);
}
