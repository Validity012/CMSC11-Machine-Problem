#include "ui.h"

#include <stdio.h>

/* One palette for the whole run: paper, ink, wood, overdue maroon. */
static const Color PAPER_COLOR = { 240, 231, 205, 255 };
static const Color INK_COLOR = { 36, 22, 18, 255 };
static const Color WOOD_COLOR = { 148, 99, 61, 255 };
static const Color MAROON_COLOR = { 129, 45, 67, 255 };
static const Color GOLD_COLOR = { 217, 164, 65, 255 };

/* Draw a centered line of text. */
static void draw_centered(const char *text, int y, int size, Color color)
{
    DrawText(text, (1280 - MeasureText(text, size)) / 2, y, size, color);
}

/* Draw the paper strip and the run's counters. */
void ui_draw_hud(const player_t *player, int level, float elapsed,
                 bool goalie_active, int goalie_hp, int goalie_max_hp)
{
    DrawRectangle(0, 0, 1280, 56, PAPER_COLOR);
    DrawRectangle(0, 56, 1280, 2, WOOD_COLOR);

    DrawText(TextFormat("FLOOR %d", level), 16, 16, 24, INK_COLOR);
    DrawText(TextFormat("TIME %05.1f", elapsed), 160, 16, 24, INK_COLOR);
    DrawText(TextFormat("BUBBLES %d", player->bubbles), 340, 16, 24, INK_COLOR);
    DrawText(TextFormat("LIVES %d", player->lives), 540, 16, 24, INK_COLOR);
    DrawText(TextFormat("HEARTS %d", player->hearts), 680, 16, 24, MAROON_COLOR);
    DrawText(player->has_towel ? "TOWEL" : "TOWEL -", 840, 16, 20, INK_COLOR);
    DrawText(player->has_toothpaste ? "PASTE" : "PASTE -", 950, 16, 20, INK_COLOR);
    DrawText(player->has_soap ? "SOAP" : "SOAP -", 1060, 16, 20, INK_COLOR);

    if (goalie_active && goalie_max_hp > 0) {
        DrawText("GOALIE", 1160, 8, 16, MAROON_COLOR);
        DrawRectangle(1160, 30, 100, 12, INK_COLOR);
        DrawRectangle(1162, 32, (98 * goalie_hp) / goalie_max_hp, 8, GOLD_COLOR);
    }
}

/* Freeze the scene under a paper panel. */
void ui_draw_pause(void)
{
    DrawRectangle(0, 0, 1280, 720, (Color){ 0, 0, 0, 120 });
    DrawRectangle(390, 220, 500, 260, PAPER_COLOR);
    DrawRectangleLines(390, 220, 500, 260, INK_COLOR);
    draw_centered("PAUSED", 260, 48, INK_COLOR);
    draw_centered("P / ESC  RESUME", 360, 24, MAROON_COLOR);
    draw_centered("R  RESTART FLOOR", 400, 24, INK_COLOR);
}

/* Show the floor results on a checkout slip. */
void ui_draw_level_clear(int level, float level_time, int bubbles, int lives)
{
    DrawRectangle(0, 0, 1280, 720, PAPER_COLOR);
    draw_centered(TextFormat("FLOOR %d CLEARED", level), 220, 48, INK_COLOR);
    draw_centered(TextFormat("TIME %.1f s", level_time), 320, 28, WOOD_COLOR);
    draw_centered(TextFormat("BUBBLES %d", bubbles), 370, 28, WOOD_COLOR);
    draw_centered(TextFormat("LIVES LEFT %d", lives), 420, 28, WOOD_COLOR);
    draw_centered("ENTER  CONTINUE", 540, 24, MAROON_COLOR);
}

/* No score is written on death; the run simply ends. */
void ui_draw_game_over(void)
{
    DrawRectangle(0, 0, 1280, 720, (Color){ 36, 22, 18, 255 });
    draw_centered("OUT OF LIVES", 260, 56, PAPER_COLOR);
    draw_centered("OVERDUE", 340, 40, MAROON_COLOR);
    draw_centered("ENTER  RETRY", 500, 24, GOLD_COLOR);
}

/* The bath ending, with the proposal's two lines. */
void ui_draw_ending(int bubbles, float elapsed)
{
    DrawRectangle(0, 0, 1280, 720, (Color){ 201, 222, 217, 255 });
    draw_centered("THE BATH", 160, 48, INK_COLOR);
    draw_centered("Goalie: But that's my bath :<", 300, 28, INK_COLOR);
    draw_centered("Lee: Maybe the real bath was the friends we made along the way.", 350, 24, INK_COLOR);
    draw_centered(TextFormat("BUBBLES %d   TIME %.1f s", bubbles, elapsed), 480, 24, MAROON_COLOR);
    draw_centered("THANKS FOR PLAYING", 600, 28, WOOD_COLOR);
}
