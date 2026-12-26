#include <stddef.h>
#include <string.h>

#include "game.h"

#define GRID_SIZE 8
#define GRID_COLUMNS (SCREEN_WIDTH / GRID_SIZE)
#define GRID_ROWS ((SCREEN_HEIGHT - 16) / GRID_SIZE)
#define GRID_TOP 16
#define MAX_SNAKE_LENGTH (GRID_COLUMNS * GRID_ROWS)
#define START_LENGTH 4

#define COLOR_SNAKE_BACKGROUND 0x0214
#define COLOR_SNAKE_GRID 0x0A3A
#define COLOR_SNAKE_HEAD 0xAFE5
#define COLOR_SNAKE_BODY 0x07E0
#define COLOR_SNAKE_BODY_ALT 0x05A0
#define COLOR_FOOD 0xF800

typedef struct {
    uint8_t x;
    uint8_t y;
} segment_t;

enum direction {
    DIR_RIGHT,
    DIR_DOWN,
    DIR_LEFT,
    DIR_UP
};

static segment_t snake[MAX_SNAKE_LENGTH];
static segment_t food;
static size_t snake_length;
static enum direction direction;
static float move_timer;
static float move_interval;
static uint32_t current_score;
static uint32_t best_score;
static uint32_t random_state = 0x5C841A2Du;
static bool game_over;

static uint32_t next_random(void) {
    random_state = random_state * 1664525u + 1013904223u;
    return random_state;
}

static bool cell_is_occupied(uint8_t x, uint8_t y) {
    for (size_t i = 0; i < snake_length; ++i) {
        if (snake[i].x == x && snake[i].y == y) {
            return true;
        }
    }
    return false;
}

static bool place_food(void) {
    if (snake_length >= MAX_SNAKE_LENGTH) {
        return false;
    }
    do {
        food.x = (uint8_t)(next_random() % GRID_COLUMNS);
        food.y = (uint8_t)(next_random() % GRID_ROWS);
    } while (cell_is_occupied(food.x, food.y));
    return true;
}

static void snake_start(void) {
    snake_length = START_LENGTH;
    for (size_t i = 0; i < snake_length; ++i) {
        snake[i].x = (uint8_t)(8 - i);
        snake[i].y = 7;
    }
    direction = DIR_RIGHT;
    move_timer = 0;
    move_interval = 0.18f;
    current_score = 0;
    game_over = false;
    place_food();
}

static void finish_game(void) {
    if (current_score > best_score) {
        best_score = current_score;
    }
    game_over = true;
}

static void update(float delta_seconds, game_input_t input) {
    if (game_over) {
        return;
    }
    if (input.pressed) {
        direction = (enum direction)((direction + 1) % 4);
    }

    move_timer += delta_seconds;
    if (move_timer < move_interval) {
        return;
    }
    move_timer -= move_interval;

    segment_t next_head = snake[0];
    if (direction == DIR_RIGHT) {
        ++next_head.x;
    } else if (direction == DIR_DOWN) {
        ++next_head.y;
    } else if (direction == DIR_LEFT) {
        --next_head.x;
    } else {
        --next_head.y;
    }

    if (next_head.x >= GRID_COLUMNS || next_head.y >= GRID_ROWS) {
        finish_game();
        return;
    }

    const bool eating = next_head.x == food.x && next_head.y == food.y;
    const size_t collision_length = eating ? snake_length : snake_length - 1;
    for (size_t i = 0; i < collision_length; ++i) {
        if (snake[i].x == next_head.x && snake[i].y == next_head.y) {
            finish_game();
            return;
        }
    }

    const size_t segments_to_shift = snake_length - (eating ? 0 : 1);
    memmove(&snake[1], &snake[0], segments_to_shift * sizeof(snake[0]));
    snake[0] = next_head;
    if (eating) {
        ++snake_length;
        ++current_score;
        move_interval -= 0.004f;
        if (move_interval < 0.095f) {
            move_interval = 0.095f;
        }
        if (!place_food()) {
            finish_game();
        }
    }
}

static void draw_food(void) {
    const int x = food.x * GRID_SIZE;
    const int y = GRID_TOP + food.y * GRID_SIZE;
    ui_fill_rect(x + 1, y + 2, 6, 5, COLOR_FOOD);
    ui_fill_rect(x + 2, y + 1, 4, 1, COLOR_FOOD);
    ui_fill_rect(x + 4, y, 1, 2, COLOR_SNAKE_HEAD);
}

static void draw_snake(void) {
    for (size_t i = snake_length; i > 0; --i) {
        const size_t segment_index = i - 1;
        const int x = snake[segment_index].x * GRID_SIZE;
        const int y = GRID_TOP + snake[segment_index].y * GRID_SIZE;
        const uint16_t color = segment_index == 0
            ? COLOR_SNAKE_HEAD
            : (segment_index & 1u) == 0 ? COLOR_SNAKE_BODY : COLOR_SNAKE_BODY_ALT;
        ui_fill_rect(x + 1, y + 1, GRID_SIZE - 2, GRID_SIZE - 2, color);
    }

    const int head_x = snake[0].x * GRID_SIZE;
    const int head_y = GRID_TOP + snake[0].y * GRID_SIZE;
    if (direction == DIR_RIGHT || direction == DIR_LEFT) {
        const int eye_x = direction == DIR_RIGHT ? head_x + 5 : head_x + 2;
        ui_fill_rect(eye_x, head_y + 2, 1, 1, COLOR_BG);
        ui_fill_rect(eye_x, head_y + 5, 1, 1, COLOR_BG);
    } else {
        const int eye_y = direction == DIR_DOWN ? head_y + 5 : head_y + 2;
        ui_fill_rect(head_x + 2, eye_y, 1, 1, COLOR_BG);
        ui_fill_rect(head_x + 5, eye_y, 1, 1, COLOR_BG);
    }
}

static void draw(void) {
    ui_clear_screen(COLOR_SNAKE_BACKGROUND);
    ui_fill_rect(0, 0, SCREEN_WIDTH, GRID_TOP, COLOR_BLACK);
    ui_draw_text(5, 5, "SCORE", COLOR_ACCENT, 1);
    ui_draw_number(41, 5, current_score, COLOR_TEXT);
    ui_draw_text(94, 5, "BEST", COLOR_ACCENT, 1);
    ui_draw_number(122, 5, best_score, COLOR_TEXT);

    for (int x = 0; x < SCREEN_WIDTH; x += GRID_SIZE) {
        ui_fill_rect(x, GRID_TOP, 1, SCREEN_HEIGHT - GRID_TOP, COLOR_SNAKE_GRID);
    }
    for (int y = GRID_TOP; y < SCREEN_HEIGHT; y += GRID_SIZE) {
        ui_fill_rect(0, y, SCREEN_WIDTH, 1, COLOR_SNAKE_GRID);
    }

    draw_food();
    draw_snake();
}

static bool is_over(void) {
    return game_over;
}

static uint32_t score(void) {
    return current_score;
}

static uint32_t high_score(void) {
    return best_score;
}

const game_t snake_game = {
    .name = "SNAKE",
    .start = snake_start,
    .update = update,
    .draw = draw,
    .is_over = is_over,
    .score = score,
    .best_score = high_score
};
