#ifndef PLAYER_LEE_H
#define PLAYER_LEE_H

#include "player.h" // Or wherever player_t is defined

void player_lee_init(void);
void player_lee_update(const player_t *p, float dt);
void player_lee_render(const player_t *p);
void player_lee_cleanup(void);

#endif
