#ifndef INPUT_H
#define INPUT_H

/* What the console launcher decided to do. */
typedef enum launcher_choice {
    LAUNCHER_QUIT = 0,
    LAUNCHER_NEW_GAME = 1,
    LAUNCHER_CONTINUE = 2,
    LAUNCHER_TITLE = 3
} launcher_choice;

/* Asks for New Game, Continue if available, or Quit until the answer is valid.
 * End of input opens the windowed title screen instead of quitting. */
launcher_choice launcher_run(void);

/* Throws away the rest of the current input line. */
void flush_input_buffer(void);

#endif
