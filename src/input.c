#include "input.h"
#include "save.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define LAUNCHER_INPUT_SIZE 20

/* Purpose: Discards every character left on the current input line so the
 * next read starts clean.
 * Parameters: None.
 * Returns: Nothing. */
void flush_input_buffer(void)
{
    int character;

    while ((character = getchar()) != '\n' && character != EOF) {
    }
}

/* Purpose: Compares the player's token with one accepted word, ignoring case.
 * Parameters: input (by value) is the NUL-terminated token the player typed;
 * word (by value) is the accepted command.
 * Returns: true when both strings match ignoring ASCII case. */
static bool token_matches(const char *input, const char *word)
{
    while (*input != '\0' && *word != '\0') {
        if (tolower((unsigned char)*input) != tolower((unsigned char)*word)) {
            return false;
        }
        input++;
        word++;
    }

    return *input == '\0' && *word == '\0';
}

/* Map one launcher token to an available choice, or -1 if invalid. */
static int parse_choice(const char *input, bool has_save)
{
    if (token_matches(input, "1") || token_matches(input, "n") ||
        token_matches(input, "new") || token_matches(input, "play")) {
        return LAUNCHER_NEW_GAME;
    }

    if (has_save && (token_matches(input, "2") || token_matches(input, "c") ||
                     token_matches(input, "continue"))) {
        return LAUNCHER_CONTINUE;
    }

    if (token_matches(input, "0") || token_matches(input, "q") ||
        token_matches(input, "quit") || token_matches(input, "exit")) {
        return LAUNCHER_QUIT;
    }

    return -1;
}

/* Purpose: Shows the console launcher and validates the player's answer.
 * Parameters: None. Reads from stdin.
 * Returns: the chosen launcher_choice; end of input ends as Quit. */
launcher_choice launcher_run(void)
{
    char input[LAUNCHER_INPUT_SIZE];

    for (;;) {
        const bool has_save = save_is_valid();
        const char *instructions = has_save ?
            "Enter 1 for a new game, 2 to continue, or 0 to quit." :
            "Enter 1 for a new game or 0 to quit.";
        printf("\n=== Lee Go! ===\n");
        printf("[1] New Game\n");
        if (has_save) {
            printf("[2] Continue\n");
        }
        printf("[0] Quit\n");
        printf("Enter your choice: ");
        fflush(stdout);

        const int read = scanf("%19s", input);
        if (read == EOF) {
            /* Launched without a console, so there is no choice to read.
             * Open the windowed title screen instead of exiting silently. */
            printf("\nNo console input. Opening the title screen.\n");
            return LAUNCHER_TITLE;
        }

        if (read != 1) {
            flush_input_buffer();
            printf("Invalid choice. %s\n", instructions);
            continue;
        }

        flush_input_buffer();

        const int choice = parse_choice(input, has_save);
        if (choice != -1) {
            return (launcher_choice)choice;
        }

        printf("Invalid choice '%s'. %s\n", input, instructions);
    }
}
