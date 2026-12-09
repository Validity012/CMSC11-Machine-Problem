#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "save.h"

#define SAVE_TEST_PATH "save_test_run.tmp"
#define SCORES_TEST_PATH "save_test_scores.tmp"

/* Write a fixture without going through the save or score writers. */
static void write_fixture(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    assert(fputs(text, file) >= 0);
    assert(fclose(file) == 0);
}

/* Check each field without relying on the struct's padding. */
static void assert_save_matches(const save_data_t *actual, const save_data_t *expected)
{
    assert(actual->level == expected->level);
    assert(actual->hearts == expected->hearts);
    assert(actual->lives == expected->lives);
    assert(actual->bubbles == expected->bubbles);
    assert(actual->elapsed == expected->elapsed);
    assert(actual->has_towel == expected->has_towel);
    assert(actual->has_toothpaste == expected->has_toothpaste);
    assert(actual->has_soap == expected->has_soap);
}

/* A save round-trip preserves progress, time, and inventory. */
static void test_save_round_trip(void)
{
    const save_data_t saved = { 2, 1, 4, 72, 12.345678f, true, false, true };
    save_data_t loaded = { 0 };
    assert(save_write_file(SAVE_TEST_PATH, &saved));
    assert(save_read_file(SAVE_TEST_PATH, &loaded));
    assert_save_matches(&loaded, &saved);
    assert(remove(SAVE_TEST_PATH) == 0);
}

/* Neither reader invents data for a missing file. */
static void test_missing_files(void)
{
    remove(SAVE_TEST_PATH);
    remove(SCORES_TEST_PATH);
    save_data_t saved;
    score_entry_t scores[SAVE_MAX_SCORES];
    assert(!save_read_file(SAVE_TEST_PATH, &saved));
    assert(scores_load_file(SCORES_TEST_PATH, scores, SAVE_MAX_SCORES) == 0);
}

/* Incomplete, duplicate, unknown, or malformed fields invalidate the whole save. */
static void test_corrupt_save(void)
{
    const char *prefix = "level=1\nhearts=2\nlives=3\nbubbles=4\n"
                         "elapsed=5\ntowel=0\ntoothpaste=1\n";
    const char *bad_endings[] = {
        "", "soap=yes\n", "soap=1garbage\n", "soap=2\n", "level=2\nsoap=0\n",
        "soap=0\nunknown=1\n", "soap=0\nsoap=1\n"
    };
    const save_data_t original = { 3, 1, 4, 70, 23.5f, true, false, true };
    save_data_t loaded = original;
    for (size_t i = 0; i < sizeof bad_endings / sizeof bad_endings[0]; i++) {
        char fixture[160];
        snprintf(fixture, sizeof fixture, "%s%s", prefix, bad_endings[i]);
        write_fixture(SAVE_TEST_PATH, fixture);
        assert(!save_read_file(SAVE_TEST_PATH, &loaded));
        assert_save_matches(&loaded, &original);
    }
    assert(remove(SAVE_TEST_PATH) == 0);
}

/* Out-of-range numeric fields are clamped, even in reordered CRLF input. */
static void test_clamped_save(void)
{
    save_data_t loaded;
    const save_data_t expected = { 1, 3, 2, 0, 0.0f, false, true, false };
    write_fixture(SAVE_TEST_PATH,
                  "hearts=9\r\nlevel=0\r\nlives=2\r\nbubbles=-7\r\n"
                  "elapsed=-0.75\r\ntowel=0\r\ntoothpaste=1\r\nsoap=0");
    assert(save_read_file(SAVE_TEST_PATH, &loaded));
    assert_save_matches(&loaded, &expected);
    write_fixture(SAVE_TEST_PATH,
                  "level=1\nhearts=-2\nlives=1\nbubbles=0\n"
                  "elapsed=1\ntowel=0\ntoothpaste=0\nsoap=0\n");
    assert(save_read_file(SAVE_TEST_PATH, &loaded));
    assert(loaded.hearts == 0);
    assert(remove(SAVE_TEST_PATH) == 0);
}

/* A terminal checkpoint cannot be resumed and must not overwrite the caller. */
static void test_zero_lives_rejected(void)
{
    const save_data_t original = { 2, 2, 2, 10, 4.0f, true, false, false };
    save_data_t loaded = original;
    write_fixture(SAVE_TEST_PATH,
                  "level=2\nhearts=2\nlives=0\nbubbles=10\n"
                  "elapsed=4\ntowel=1\ntoothpaste=0\nsoap=0\n");
    assert(!save_read_file(SAVE_TEST_PATH, &loaded));
    assert_save_matches(&loaded, &original);
    assert(remove(SAVE_TEST_PATH) == 0);
}

/* A level beyond the campaign cannot be resumed, even if the file parses. */
static void test_future_level_rejected(void)
{
    const save_data_t original = { 2, 2, 2, 10, 4.0f, true, false, false };
    save_data_t loaded = original;
    write_fixture(SAVE_TEST_PATH,
                  "level=4\nhearts=2\nlives=2\nbubbles=10\n"
                  "elapsed=4\ntowel=1\ntoothpaste=0\nsoap=0\n");
    assert(!save_read_file(SAVE_TEST_PATH, &loaded));
    assert_save_matches(&loaded, &original);
    assert(remove(SAVE_TEST_PATH) == 0);
}

/* Faster runs come first; bubble counts break ties. */
static void test_score_order(void)
{
    assert(scores_add_file(SCORES_TEST_PATH, 20.0f, 90));
    assert(scores_add_file(SCORES_TEST_PATH, 10.0f, 10));
    assert(scores_add_file(SCORES_TEST_PATH, 10.0f, 40));
    score_entry_t scores[SAVE_MAX_SCORES];
    assert(scores_load_file(SCORES_TEST_PATH, scores, SAVE_MAX_SCORES) == 3);
    assert(scores[0].time == 10.0f && scores[0].bubbles == 40);
    assert(scores[1].time == 10.0f && scores[1].bubbles == 10);
    assert(scores[2].time == 20.0f && scores[2].bubbles == 90);
    assert(remove(SCORES_TEST_PATH) == 0);
}

/* Only five sorted runs are written, and callers can request fewer. */
static void test_score_trimming(void)
{
    for (int time = 8; time > 0; time--) {
        assert(scores_add_file(SCORES_TEST_PATH, (float)time, time * 10));
    }
    assert(scores_add_file(SCORES_TEST_PATH, 9.0f, 100));
    score_entry_t scores[8] = { 0 };
    assert(scores_load_file(SCORES_TEST_PATH, scores, 8) == 5);
    assert(scores[0].time == 1.0f && scores[4].time == 5.0f);
    assert(scores_load_file(SCORES_TEST_PATH, scores, 2) == 2);

    FILE *file = fopen(SCORES_TEST_PATH, "r");
    assert(file != NULL);
    int lines = 0;
    for (int ch = fgetc(file); ch != EOF; ch = fgetc(file)) {
        if (ch == '\n') {
            lines++;
        }
    }
    assert(lines == 5 && !ferror(file));
    assert(fclose(file) == 0);
    assert(remove(SCORES_TEST_PATH) == 0);
}

/* Partial pairs, trailing junk, non-finite and negative scores are skipped. */
static void test_malformed_scores(void)
{
    write_fixture(SCORES_TEST_PATH,
                  "12 2\r\nnope\n9\n5 8 junk\n3-2\nnan 8\n-1 99\n2 -3\n"
                  "3 2147483648\n4 2\n6 23");
    score_entry_t scores[SAVE_MAX_SCORES];
    assert(scores_load_file(SCORES_TEST_PATH, scores, SAVE_MAX_SCORES) == 3);
    assert(scores[0].time == 4.0f && scores[0].bubbles == 2);
    assert(scores[1].time == 6.0f && scores[1].bubbles == 23);
    assert(scores[2].time == 12.0f && scores[2].bubbles == 2);
    assert(remove(SCORES_TEST_PATH) == 0);
}

/* A failed open reports an I/O error rather than claiming to add a score. */
static void test_score_io_failure(void)
{
    assert(!scores_add_file("save_test_missing_dir/scores.txt", 1.0f, 2));
}

/* The default save path must use a writable per-user directory. */
static void test_user_data_path(void)
{
    const char *base = "save_test_localappdata";
    const save_data_t saved = { 1, 2, 3, 4, 5.0f, true, false, true };
    save_data_t loaded = { 0 };

#ifdef _WIN32
    assert(_mkdir(base) == 0);
    assert(_putenv_s("LOCALAPPDATA", base) == 0);
#else
    assert(mkdir(base, 0700) == 0);
    assert(setenv("HOME", base, 1) == 0);
#endif

    assert(save_write(&saved));
    assert(save_exists());
    assert(save_is_valid());
    assert(save_read(&loaded));
    assert_save_matches(&loaded, &saved);
    assert(save_clear());
    assert(!save_exists());
    assert(!save_is_valid());

#ifdef _WIN32
    assert(_rmdir("save_test_localappdata\\Lee Go") == 0);
    assert(_rmdir(base) == 0);
#else
    assert(rmdir("save_test_localappdata/.lee-go") == 0);
    assert(rmdir(base) == 0);
#endif
}

/* Exercise the real files using dedicated names in the build directory. */
int main(void)
{
    test_missing_files();
    test_save_round_trip();
    test_corrupt_save();
    test_clamped_save();
    test_zero_lives_rejected();
    test_future_level_rejected();
    test_score_order();
    test_score_trimming();
    test_malformed_scores();
    test_score_io_failure();
    test_user_data_path();
    puts("Save round-trip, validation, and high score tests passed.");
    return 0;
}
