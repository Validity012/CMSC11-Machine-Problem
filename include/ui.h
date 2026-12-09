#ifndef UI_H
#define UI_H

#include "raylib.h"
#include "player.h"

/* Frozen interface for the ship build.
 * Gameplay code owns state; this module only draws screens and the HUD. */

/* Draw the in-game paper-slip HUD. */
void ui_draw_hud(const player_t *player, int level, float elapsed,
                 bool goalie_active, int goalie_hp, int goalie_max_hp);

/* Full-screen overlays. */
void ui_draw_pause(void);
void ui_draw_level_clear(int level, float level_time, int bubbles, int lives);
void ui_draw_game_over(void);
void ui_draw_ending(int bubbles, float elapsed);

#endif
