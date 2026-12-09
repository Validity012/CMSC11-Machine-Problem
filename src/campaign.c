#include "campaign.h"

#include <stddef.h>

/*
 * Purpose: Decide what touching a floor exit means.
 * Parameters: level (by value) is the floor number; progress (by address)
 * holds the items Lee has and the Professor's state.
 * Returns: BLOCKED, NEXT_LEVEL, or WIN.
 */
campaign_exit_t campaign_check_exit(int level, const campaign_progress_t *progress)
{
    // A missing progress record or an unknown floor can never open a door.
    if (progress == NULL || level < 1 || level > CAMPAIGN_LEVEL_COUNT) {
        return CAMPAIGN_EXIT_BLOCKED;
    }

    // Floor 1 teaches the glide, so its door needs the towel.
    if (level == 1) {
        return progress->has_towel ? CAMPAIGN_EXIT_NEXT_LEVEL : CAMPAIGN_EXIT_BLOCKED;
    }

    // Floor 2 teaches shooting, so its door needs the toothpaste.
    if (level == 2) {
        return progress->has_toothpaste ? CAMPAIGN_EXIT_NEXT_LEVEL : CAMPAIGN_EXIT_BLOCKED;
    }

    // The bath needs every item and a boss that spawned and then died.
    if (progress->has_towel && progress->has_toothpaste &&
        progress->has_soap && progress->goalie_placed && !progress->goalie_alive) {
        return CAMPAIGN_EXIT_WIN;
    }
    return CAMPAIGN_EXIT_BLOCKED;
}

/*
 * Purpose: Explain why a floor exit did not open.
 * Parameters: level (by value) is the floor number; progress (by address)
 * holds the item and boss facts used by the gate.
 * Returns: a static sentence for the HUD; never NULL.
 */
const char *campaign_exit_hint(int level, const campaign_progress_t *progress)
{
    if (progress == NULL) {
        return "The exit is not ready.";
    }

    // Each early floor names the one item that the player still needs.
    if (level == 1 && !progress->has_towel) {
        return "Find the towel before leaving the library.";
    }
    if (level == 2 && !progress->has_toothpaste) {
        return "Find the toothpaste before leaving the corridor.";
    }

    // The final door reports the exact missing bath requirement.
    if (level == 3) {
        if (!progress->has_towel) {
            return "The bath is locked: find the towel.";
        }
        if (!progress->has_toothpaste) {
            return "The bath is locked: find the toothpaste.";
        }
        if (!progress->has_soap) {
            return "The bath is locked: find the soap.";
        }
        if (!progress->goalie_placed) {
            return "The bath is locked: the Professor did not appear.";
        }
        if (progress->goalie_alive) {
            return "The bath is locked: defeat the Professor.";
        }
    }

    return "The exit is not ready.";
}
