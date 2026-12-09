#ifndef GOALIE_H
#define GOALIE_H

#include "projectile.h"

#define GOALIE_MAX_HP 5
#define GOALIE_MAX_SHOTS 12

/* The three professor attacks from the Stage 3 design board. */
typedef enum {
    GOALIE_ATTACK_EXAM = 0,
    GOALIE_ATTACK_MP_PROJECT,
    GOALIE_ATTACK_QUIZ
} goalie_attack_t;

/* Boss loop phases: pace -> warning tell -> active attack -> open recovery. */
typedef enum {
    GOALIE_PHASE_PATROL = 0,
    GOALIE_PHASE_WARNING,
    GOALIE_PHASE_ATTACK,
    GOALIE_PHASE_RECOVERY
} goalie_phase_t;

/* Identifies which hazard sprite a boss projectile draws. */
typedef enum {
    GOALIE_SHOT_EXAM = 0,
    GOALIE_SHOT_MP,
    GOALIE_SHOT_PROJECT,
    GOALIE_SHOT_QUIZ
} goalie_shot_kind_t;

/* Sprite textures stored inside goalie_t to avoid global state variables. */
typedef struct {
    Texture2D professor_idle;
    Texture2D professor_run;
    Texture2D exam;
    Texture2D mp;
    Texture2D project;
    Texture2D quiz;
    unsigned int load_tag;
} goalie_sprites_t;

/* All state for the Floor 3 Professor Goalie boss. */
typedef struct {
    float x, y;
    float left, right;
    int direction;          /* Patrol movement direction: -1 left, 1 right. */
    int facing;             /* Visual/attack facing: -1 left, 1 right. */
    int hp;
    float fire_timer;       /* Countdown timer for the current phase. */
    float attack_elapsed;   /* Time elapsed inside the active attack phase. */
    float anim_timer;
    int anim_frame;
    goalie_attack_t attack_type;
    goalie_phase_t phase;
    bool fired_primary;     /* True once the lead projectile(s) spawned. */
    bool fired_secondary;   /* True once the follow-up projectile spawned. */
    bool has_target_x;      /* True once the game loop passes Lee's X. */
    float target_x;         /* Latest player center X from goalie_set_target_x. */
    float attack_target_x;  /* Locked column X for the Exam drop warning. */
    int attack_dir;         /* Locked horizontal travel direction (-1 or 1). */
    bool alive;
    goalie_sprites_t sprites;
} goalie_t;

/* One active professor attack projectile in the boss shot pool. */
typedef struct {
    Vector2 position;
    Vector2 velocity;
    Vector2 size;
    goalie_shot_kind_t kind;
    bool active;
} goalie_shot_t;

bool goalie_spawn(goalie_t *boss, const int *tiles, int cols, int rows,
                  int col, int bottom_row);
void goalie_init_sprites(goalie_t *boss);
void goalie_unload_sprites(goalie_t *boss);
void goalie_set_target_x(goalie_t *boss, float player_center_x);
bool goalie_encounter_active(const goalie_t *boss, float player_center_x);

/* A defeated boss clears the volley pool instead of advancing it. */
void goalie_update(goalie_t *boss, goalie_shot_t *shots, int shot_count,
                   const int *tiles, int cols, int rows, float dt);
Rectangle goalie_bounds(const goalie_t *boss);
bool goalie_touches_player(const goalie_t *boss, Rectangle player);
bool goalie_shots_hit_player(goalie_shot_t *shots, int shot_count, Rectangle player);
void goalie_take_player_shots(goalie_t *boss, projectile_t *shots, int shot_count,
                              const bool *shot_was_active);
const char *goalie_get_telegraph(const goalie_t *boss);
bool goalie_in_recovery(const goalie_t *boss);
void goalie_draw(const goalie_t *boss, const goalie_shot_t *shots, int shot_count);
void goalie_clear_shots(goalie_shot_t *shots, int shot_count);

#endif
