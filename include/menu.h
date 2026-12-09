#ifndef MENU_H
#define MENU_H

#include <stdbool.h>

typedef enum {
    MENU_NONE = 0,
    MENU_PLAY = 1,
    MENU_EXIT = 2,
    MENU_CONTINUE = 3,
    MENU_HOW_TO_PLAY = 4,
    MENU_HIGH_SCORES = 5
} MenuAction;

void load_menu_art(void);
void unload_menu_art(void);
void init_menu(bool has_valid_save);
MenuAction update_menu(void);
void draw_menu(void);

#endif
