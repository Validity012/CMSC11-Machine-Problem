#ifndef MENU_H
#define MENU_H

#include <stdbool.h>

typedef enum {
    MENU_NONE = 0,
    MENU_PLAY = 1,
    MENU_EXIT = 2,
    MENU_CONTINUE = 3
} MenuAction;

void load_menu_art(void);
void unload_menu_art(void);
void init_menu(bool has_valid_save);
MenuAction update_menu(void);
void draw_menu(void);

#endif
