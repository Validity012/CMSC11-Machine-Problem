#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include <stdbool.h>

/* One complete run is the library, the hallway, and the bathrooms. */
#define CAMPAIGN_LEVEL_COUNT 3

/* What touching a floor exit should do next. */
typedef enum {
    CAMPAIGN_EXIT_BLOCKED = 0, /* The door stays shut. */
    CAMPAIGN_EXIT_NEXT_LEVEL,  /* Load the next floor. */
    CAMPAIGN_EXIT_WIN         /* Enter the bath ending. */
} campaign_exit_t;

/* The item and boss facts needed to judge a floor exit. */
typedef struct {
    bool has_towel;
    bool has_toothpaste;
    bool has_soap;
    bool goalie_placed; /* True only when the boss really spawned. */
    bool goalie_alive;
} campaign_progress_t;

/* Decide what touching a floor exit means for the current run. */
campaign_exit_t campaign_check_exit(int level, const campaign_progress_t *progress);

/* Explain why a floor exit did not open. Always returns a static sentence. */
const char *campaign_exit_hint(int level, const campaign_progress_t *progress);

#endif
