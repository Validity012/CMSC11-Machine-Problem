#include "campaign.h"

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* Build one progress record so each test reads as a single scenario. */
static campaign_progress_t make_progress(bool towel, bool toothpaste, bool soap,
                                         bool goalie_placed, bool goalie_alive)
{
    campaign_progress_t progress = {
        .has_towel = towel,
        .has_toothpaste = toothpaste,
        .has_soap = soap,
        .goalie_placed = goalie_placed,
        .goalie_alive = goalie_alive,
    };
    return progress;
}

/* Floors 1 and 2 advance only with their own item. */
static void test_early_floor_items(void)
{
    campaign_progress_t empty = make_progress(false, false, false, false, false);
    campaign_progress_t towel = make_progress(true, false, false, false, false);
    campaign_progress_t toothpaste = make_progress(false, true, false, false, false);

    assert(campaign_check_exit(1, &empty) == CAMPAIGN_EXIT_BLOCKED);
    assert(campaign_check_exit(1, &towel) == CAMPAIGN_EXIT_NEXT_LEVEL);
    assert(campaign_check_exit(2, &empty) == CAMPAIGN_EXIT_BLOCKED);
    assert(campaign_check_exit(2, &toothpaste) == CAMPAIGN_EXIT_NEXT_LEVEL);
}

/* The bath needs every item plus a real, defeated boss. */
static void test_bath_gate(void)
{
    campaign_progress_t no_towel = make_progress(false, true, true, true, false);
    campaign_progress_t no_toothpaste = make_progress(true, false, true, true, false);
    campaign_progress_t no_soap = make_progress(true, true, false, true, false);
    campaign_progress_t no_spawn = make_progress(true, true, true, false, false);
    campaign_progress_t alive = make_progress(true, true, true, true, true);
    campaign_progress_t ready = make_progress(true, true, true, true, false);

    assert(campaign_check_exit(3, &no_towel) == CAMPAIGN_EXIT_BLOCKED);
    assert(campaign_check_exit(3, &no_toothpaste) == CAMPAIGN_EXIT_BLOCKED);
    assert(campaign_check_exit(3, &no_soap) == CAMPAIGN_EXIT_BLOCKED);
    assert(campaign_check_exit(3, &no_spawn) == CAMPAIGN_EXIT_BLOCKED);
    assert(campaign_check_exit(3, &alive) == CAMPAIGN_EXIT_BLOCKED);
    assert(campaign_check_exit(3, &ready) == CAMPAIGN_EXIT_WIN);
}

/* Unknown floors and missing data can never open a door or win the run. */
static void test_invalid_inputs(void)
{
    campaign_progress_t ready = make_progress(true, true, true, true, false);

    assert(campaign_check_exit(0, &ready) == CAMPAIGN_EXIT_BLOCKED);
    assert(campaign_check_exit(4, &ready) == CAMPAIGN_EXIT_BLOCKED);
    assert(campaign_check_exit(3, NULL) == CAMPAIGN_EXIT_BLOCKED);
    assert(strcmp(campaign_exit_hint(3, NULL), "The exit is not ready.") == 0);
}

/* Each blocked state gets a sentence that names the missing requirement. */
static void test_exit_hints(void)
{
    campaign_progress_t no_towel = make_progress(false, false, false, false, false);
    campaign_progress_t no_toothpaste = make_progress(true, false, false, false, false);
    campaign_progress_t bath_no_towel = make_progress(false, true, true, true, false);
    campaign_progress_t bath_no_toothpaste = make_progress(true, false, true, true, false);
    campaign_progress_t no_soap = make_progress(true, true, false, true, false);
    campaign_progress_t no_spawn = make_progress(true, true, true, false, false);
    campaign_progress_t alive = make_progress(true, true, true, true, true);

    assert(strstr(campaign_exit_hint(1, &no_towel), "towel") != NULL);
    assert(strstr(campaign_exit_hint(2, &no_toothpaste), "toothpaste") != NULL);
    assert(strstr(campaign_exit_hint(3, &bath_no_towel), "towel") != NULL);
    assert(strstr(campaign_exit_hint(3, &bath_no_toothpaste), "toothpaste") != NULL);
    assert(strstr(campaign_exit_hint(3, &no_soap), "soap") != NULL);
    assert(strstr(campaign_exit_hint(3, &no_spawn), "Professor") != NULL);
    assert(strstr(campaign_exit_hint(3, &alive), "defeat") != NULL);
}

int main(void)
{
    test_early_floor_items();
    test_bath_gate();
    test_invalid_inputs();
    test_exit_hints();
    puts("Campaign exit gate tests passed.");
    return 0;
}
