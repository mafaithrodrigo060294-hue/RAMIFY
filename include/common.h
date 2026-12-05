#ifndef RAMIFY_COMMON_H
#define RAMIFY_COMMON_H

/*
 * Shared RAMIFY data model.
 *
 * This file intentionally has no individual member label: it is shared by the
 * whole group. Keep common structures and enums here so modules do not create
 * conflicting copies of Game, Maze, Player, or Enemy.
 */

#include "raylib.h"
#include <stdbool.h>
#include <stdint.h>

#define SCREEN_WIDTH             1920
#define SCREEN_HEIGHT            1080
#define MAX_ROWS                 64
#define MAX_COLS                 64
#define MAX_CELLS                (MAX_ROWS * MAX_COLS)
#define MAX_CARVE_EVENTS         (MAX_CELLS * 2)
#define ENEMY_COUNT              2
#define STARTING_HEARTS          3
#define SAVE_SLOT_COUNT          3
#define LETTER_LEVEL_COUNT       10
#define DEFAULT_SQUARE_SIZE      40
#define PLAYER_BASE_SPEED        6.0f
#define ARCHIVIST_SPEED_MULT     1.5f
#define ENEMY_SPEED              5.0f
#define PLAYER_RESPAWN_PROTECT   1.25f
#define CAMERA_GAME_ZOOM         1.75f
#define CAMERA_TRANSITION_SPEED  2.2f

/* A direction is also the index used by wall bitmasks and DR/DC arrays. */
typedef enum Direction {
    DIR_UP = 0,
    DIR_RIGHT = 1,
    DIR_DOWN = 2,
    DIR_LEFT = 3,
    DIR_NONE = -1
} Direction;

#define WALL_UP    (1u << DIR_UP)
#define WALL_RIGHT (1u << DIR_RIGHT)
#define WALL_DOWN  (1u << DIR_DOWN)
#define WALL_LEFT  (1u << DIR_LEFT)
#define WALL_ALL   (WALL_UP | WALL_RIGHT | WALL_DOWN | WALL_LEFT)

/* Which character the player selected on the character-selection screen. */
typedef enum CharacterType {
    CHARACTER_LANCELOT = 0,
    CHARACTER_ARCHIVIST = 1
} CharacterType;

/* The main screen/state machine. */
typedef enum GameScreen {
    SCREEN_TITLE = 0,
    SCREEN_CHARACTER_SELECT,
    SCREEN_SAVE_SLOTS,
    SCREEN_GENERATING,
    SCREEN_CAMERA_IN,
    SCREEN_PLAYING,
    SCREEN_PAUSED,
    SCREEN_RETURN_PROMPT,
    SCREEN_CAMERA_OUT,
    SCREEN_WIN,
    SCREEN_LOSE
} GameScreen;

typedef enum EnemyState {
    ENEMY_IDLE = 0,
    ENEMY_CHASING,
    ENEMY_RETURNING
} EnemyState;

typedef enum SaveReturnTarget {
    SAVE_RETURN_PAUSE = 0,
    SAVE_RETURN_TITLE
} SaveReturnTarget;

typedef enum UIAction {
    UI_ACTION_NONE = 0,
    UI_ACTION_START,
    UI_ACTION_OPEN_SAVES,
    UI_ACTION_EXIT,
    UI_ACTION_CONFIRM_CHARACTER,
    UI_ACTION_SLOT_CHOSEN,
    UI_ACTION_RESUME,
    UI_ACTION_SAVE,
    UI_ACTION_RESTART,
    UI_ACTION_RETURN_TO_TITLE,
    UI_ACTION_PROMPT_YES,
    UI_ACTION_PROMPT_NO,
    UI_ACTION_PROMPT_CANCEL,
    UI_ACTION_NEXT_LEVEL,
    UI_ACTION_LOSE_RESTART,
    UI_ACTION_LOSE_TITLE
} UIAction;

typedef struct MazeCarveEvent {
    uint8_t row;
    uint8_t col;
    int8_t direction;       /* -1 means the visited cell made no carve. */
    uint8_t connector;      /* 0 = binary-tree choice, 1 = extra connector. */
} MazeCarveEvent;

typedef struct MazeCell {
    bool valid;
    uint8_t walls;          /* A set bit means a wall is present. */
    uint8_t binary_open;    /* Open edges selected by the binary-tree step. */
    uint8_t connector_open; /* Extra edges used only to join forest pieces. */
    int16_t parent_index;   /* Binary-tree parent, or -1 for a root. */
    uint16_t edge_order[4]; /* Carving event that opens each edge (0 = closed). */
} MazeCell;

typedef struct Maze {
    int rows;
    int cols;
    int valid_cell_count;
    int binary_event_count;
    int connector_event_count;
    int event_count;
    int edge_count;
    int level_number;
    char level_letter;
    uint32_t seed;
    MazeCell cells[MAX_ROWS][MAX_COLS];
    MazeCarveEvent events[MAX_CARVE_EVENTS];
} Maze;

typedef struct Player {
    int row;
    int col;
    int spawn_row;
    int spawn_col;
    int target_row;
    int target_col;
    float visual_row;
    float visual_col;
    float move_progress;
    float move_duration;
    float invulnerability_timer;
    float respawn_pop_timer;
    bool moving;
    bool has_key;
    Direction facing;
    Direction requested_direction;
} Player;

typedef struct Enemy {
    int row;
    int col;
    int spawn_row;
    int spawn_col;
    int target_row;
    int target_col;
    float visual_row;
    float visual_col;
    float move_progress;
    float move_duration;
    float decision_timer;
    bool moving;
    EnemyState state;
    Direction facing;
} Enemy;

typedef struct SpawnResult {
    int player_row;
    int player_col;
    int exit_row;
    int exit_col;
    int chest_row;
    int chest_col;
    int enemy_rows[ENEMY_COUNT];
    int enemy_cols[ENEMY_COUNT];
    int diameter_length;
    int chest_detour_cells;
} SpawnResult;

typedef struct FogState {
    bool enabled;
    bool seen[MAX_ROWS][MAX_COLS];
    bool visible[MAX_ROWS][MAX_COLS];
} FogState;

typedef struct SaveData {
    bool occupied;
    int highest_cleared_level;
    CharacterType character;
} SaveData;

typedef struct Game {
    GameScreen screen;
    GameScreen screen_before_save_slots;
    GameScreen screen_before_prompt;
    CharacterType selected_character;
    Maze maze;
    Player player;
    Enemy enemies[ENEMY_COUNT];
    SpawnResult placement;
    FogState fog;
    Camera2D camera;

    int current_level;
    int highest_cleared_level;
    int hearts;
    bool chest_open;
    bool exit_unlocked;
    bool should_close;

    float cell_size;
    float maze_origin_x;
    float maze_origin_y;
    float camera_target_zoom;
    Vector2 camera_target_position;
    float camera_transition_elapsed;
    float camera_transition_start_zoom;
    Vector2 camera_transition_start_position;

    float game_time;
    float carve_elapsed;
    float carve_duration;
    int visible_carve_events;
    bool slow_carve_replay;
    bool resume_after_carving;

    int ui_selection;
    int selected_save_slot;
    bool save_menu_mode;
    bool return_to_title_after_save;
    float notice_timer;
    char notice_text[128];

    float running_sfx_timer;
} Game;

/* Shared direction offsets, matching the original movement source. */
static const int RAMIFY_DR[4] = { -1, 0, 1, 0 };
static const int RAMIFY_DC[4] = { 0, 1, 0, -1 };

static inline int maze_index(int row, int col) {
    return row * MAX_COLS + col;
}

static inline bool maze_dimensions_valid(int rows, int cols) {
    return rows > 0 && cols > 0 && rows <= MAX_ROWS && cols <= MAX_COLS;
}

#endif /* RAMIFY_COMMON_H */
