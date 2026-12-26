#include <stddef.h>
#include <string.h>

#include "game.h"

#define BIRD_X 34
#define BIRD_WIDTH 13
#define BIRD_HEIGHT 10
#define GROUND_Y 118
#define GATE_WIDTH 18
#define GAP_HEIGHT 54

typedef struct {
    float x;
    int gap_center;
    bool active;
    bool scored;
} gate_t;

static gate_t gates[3];
static float bird_y;
static float bird_velocity;
static float gate_spawn_distance;
static float game_speed;
static uint32_t current_score;
static uint32_t best_score;
static uint32_t random_state = 0x729A4D13u;
static uint8_t animation_frame;
static bool game_over;

static uint32_t next_random(void) {
    random_state = random_state * 1664525u + 1013904223u;
    return random_state;
}

static void skyhopper_start(void) {
    memset(gates, 0, sizeof(gates));
    bird_y = 55;
    bird_velocity = 0;
    gate_spawn_distance = 95;
    game_speed = 1.25f;
    current_score = 0;
    animation_frame = 0;
    game_over = false;
}

static void spawn_gate(void) {
    for (size_t i = 0; i < sizeof(gates) / sizeof(gates[0]); ++i) {
        if (!gates[i].active) {
            gates[i].x = SCREEN_WIDTH + 4;
            gates[i].gap_center = 42 + (int)(next_random() % 45);
            gates[i].active = true;
            gates[i].scored = false;
            gate_spawn_distance = (float)(88 + next_random() % 32);
            return;
        }
    }
    gate_spawn_distance = 24;
}

static void update(float delta_seconds, game_input_t input) {
    if (game_over) {
        return;
    }
    if (input.pressed) {
        bird_velocity = -92.0f;
    }
    bird_velocity += 180.0f * delta_seconds;
    bird_y += bird_velocity * delta_seconds;
    game_speed += 0.012f * delta_seconds;
    gate_spawn_distance -= game_speed;
    if (gate_spawn_distance <= 0) {
        spawn_gate();
    }

    const int bird_top = (int)bird_y;
    const int bird_bottom = bird_top + BIRD_HEIGHT;
    if (bird_top < 0 || bird_bottom >= GROUND_Y) {
        if (current_score > best_score) {
            best_score = current_score;
        }
        game_over = true;
        return;
    }

    for (size_t i = 0; i < sizeof(gates) / sizeof(gates[0]); ++i) {
        gate_t *gate = &gates[i];
        if (!gate->active) {
            continue;
        }

        gate->x -= game_speed;
        const int gate_x = (int)gate->x;
        const int gap_top = gate->gap_center - GAP_HEIGHT / 2;
        const int gap_bottom = gate->gap_center + GAP_HEIGHT / 2;
        const int gate_left = gate_x - 3;
        const int gate_right = gate_x + GATE_WIDTH + 3;

        if (!gate->scored && gate_right < BIRD_X) {
            gate->scored = true;
            ++current_score;
        }
        if (gate->x < -GATE_WIDTH - 4) {
            gate->active = false;
        } else if (BIRD_X + BIRD_WIDTH > gate_left && BIRD_X < gate_right &&
                   (bird_top < gap_top || bird_bottom > gap_bottom)) {
            if (current_score > best_score) {
                best_score = current_score;
            }
            game_over = true;
            return;
        }
    }
    ++animation_frame;
}

static void draw_gate(const gate_t *gate) {
    const int x = (int)gate->x;
    const int gap_top = gate->gap_center - GAP_HEIGHT / 2;
    const int gap_bottom = gate->gap_center + GAP_HEIGHT / 2;
    ui_fill_rect(x, 0, GATE_WIDTH, gap_top, COLOR_GATE);
    ui_fill_rect(x - 3, gap_top - 6, GATE_WIDTH + 6, 6, COLOR_GATE_LIGHT);
    ui_fill_rect(x + 4, 0, 3, gap_top - 6, COLOR_GATE_LIGHT);
    ui_fill_rect(x, gap_bottom, GATE_WIDTH, GROUND_Y - gap_bottom, COLOR_GATE);
    ui_fill_rect(x - 3, gap_bottom, GATE_WIDTH + 6, 6, COLOR_GATE_LIGHT);
    ui_fill_rect(x + 4, gap_bottom + 6, 3, GROUND_Y - gap_bottom - 6,
                 COLOR_GATE_LIGHT);
}

static void draw_bird(void) {
    const int y = (int)bird_y;
    ui_fill_rect(BIRD_X + 2, y, 8, 2, COLOR_BIRD);
    ui_fill_rect(BIRD_X, y + 2, 12, 6, COLOR_BIRD);
    ui_fill_rect(BIRD_X + 2, y + 8, 8, 2, COLOR_BIRD);
    if ((animation_frame & 1u) == 0) {
        ui_fill_rect(BIRD_X + 3, y + 4, 5, 3, COLOR_ACCENT);
    } else {
        ui_fill_rect(BIRD_X + 3, y + 3, 5, 3, COLOR_ACCENT);
    }
    ui_fill_rect(BIRD_X + 9, y + 2, 2, 2, COLOR_DINO_DARK);
    ui_fill_rect(BIRD_X + 12, y + 5, 3, 2, COLOR_ACCENT);
}

static void draw(void) {
    ui_clear_screen(COLOR_SKY);
    ui_fill_rect(0, 0, SCREEN_WIDTH, 18, COLOR_BLACK);
    ui_fill_rect(19, 25, 20, 2, COLOR_TEXT);
    ui_fill_rect(24, 22, 12, 2, COLOR_TEXT);
    ui_fill_rect(105, 42, 24, 2, COLOR_TEXT);
    ui_fill_rect(111, 39, 12, 2, COLOR_TEXT);

    ui_draw_text(7, 7, "SCORE", COLOR_TEXT, 1);
    ui_draw_number(43, 7, current_score, COLOR_TEXT);
    ui_draw_text(103, 7, "BEST", COLOR_TEXT, 1);
    ui_draw_number(132, 7, best_score, COLOR_TEXT);
    for (size_t i = 0; i < sizeof(gates) / sizeof(gates[0]); ++i) {
        if (gates[i].active) {
            draw_gate(&gates[i]);
        }
    }
    ui_fill_rect(0, GROUND_Y, SCREEN_WIDTH, 2, COLOR_GROUND);
    ui_fill_rect(0, GROUND_Y + 2, SCREEN_WIDTH, SCREEN_HEIGHT - GROUND_Y - 2,
                 COLOR_BG);
    draw_bird();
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

const game_t skyhopper_game = {
    .name = "SKY HOPPER",
    .start = skyhopper_start,
    .update = update,
    .draw = draw,
    .is_over = is_over,
    .score = score,
    .best_score = high_score
};
