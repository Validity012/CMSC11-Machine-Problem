#ifndef UI_H
#define UI_H

#include "raylib.h"
#include "player.h"

/* Frozen interface for the ship build.
 * Gameplay code owns state; this module only draws screens and the HUD. */

/* Load the shared HUD/result sprites once with the rest of the game art. */
void ui_load_assets(void);
void ui_unload_assets(void);

/* Draw the compact paper HUD strip and the optional active-boss panel. */
void ui_draw_hud(const player_t *player, int level, float elapsed,
                 const char *objective, bool boss_active,
                 int boss_hp, int boss_max_hp);

/* Draw the one contextual message slot under the HUD strip. */
void ui_draw_message(const char *text, bool warning);

/* Full-screen overlays. */
void ui_draw_pause(void);
void ui_draw_level_clear(int level, float floor_time, float run_time,
                         int floor_bubbles, int lives);
void ui_draw_game_over(int level, float run_time, int bubbles);
void ui_draw_ending(int bubbles, float elapsed);

#endif
