#include <stddef.h>
#include <string.h>

#include "game.h"

#define BIRD_X 34
#define BIRD_WIDTH 18
#define BIRD_HEIGHT 14
#define START_SPEED 37.5f
#define SPEED_ACCELERATION 0.36f
#define GROUND_Y 118
#define GATE_WIDTH 18
#define GAP_HEIGHT 54
#define COLOR_CLOUD 0xEFFF
#define COLOR_SUN 0xFFE0
#define COLOR_MOUNTAIN_FAR 0x1D5A
#define COLOR_MOUNTAIN_NEAR 0x2678
#define COLOR_GROUND_SOIL 0x0818
#define COLOR_BIRD_BODY 0xF800
#define COLOR_BIRD_BELLY 0xF986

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
static float scenery_scroll;
static float cloud_scroll;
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
    game_speed = START_SPEED;
    scenery_scroll = 0;
    cloud_scroll = 0;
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
    game_speed += SPEED_ACCELERATION * delta_seconds;
    const float distance = game_speed * delta_seconds;
    scenery_scroll += distance;
    cloud_scroll += distance * 0.28f;
    gate_spawn_distance -= distance;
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

        gate->x -= distance;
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

static void draw_cloud(int x, int y) {
    ui_fill_rect(x + 6, y, 13, 5, COLOR_CLOUD);
    ui_fill_rect(x + 2, y + 3, 22, 5, COLOR_CLOUD);
    ui_fill_rect(x, y + 5, 27, 3, COLOR_CLOUD);
}

static void draw_wrapped_cloud(int x, int y) {
    x %= SCREEN_WIDTH;
    if (x < 0) {
        x += SCREEN_WIDTH;
    }
    draw_cloud(x, y);
    draw_cloud(x - SCREEN_WIDTH, y);
}

static void draw_mountain(int center_x, int peak_y, int half_width, uint16_t color) {
    for (int y = peak_y; y < GROUND_Y; y += 2) {
        const int width = (y - peak_y) * half_width / (GROUND_Y - peak_y);
        ui_fill_rect(center_x - width, y, width * 2 + 1, 2, color);
    }
}

static void draw_background(void) {
    ui_clear_screen(COLOR_SKY);
    ui_fill_rect(119, 28, 12, 12, COLOR_SUN);
    ui_fill_rect(122, 23, 6, 3, COLOR_SUN);
    ui_fill_rect(122, 42, 6, 3, COLOR_SUN);
    ui_fill_rect(113, 31, 4, 5, COLOR_SUN);
    ui_fill_rect(133, 31, 4, 5, COLOR_SUN);

    const int far_shift = (int)(scenery_scroll * 0.12f) % 80;
    for (int center = 30 - far_shift; center < SCREEN_WIDTH + 40; center += 80) {
        draw_mountain(center, 57, 34, COLOR_MOUNTAIN_FAR);
    }
    const int near_shift = (int)(scenery_scroll * 0.24f) % 104;
    for (int center = 48 - near_shift; center < SCREEN_WIDTH + 52; center += 104) {
        draw_mountain(center, 78, 48, COLOR_MOUNTAIN_NEAR);
    }

    const int cloud_offset = (int)cloud_scroll;
    draw_wrapped_cloud(132 - cloud_offset, 38);
    draw_wrapped_cloud(62 - cloud_offset / 2, 56);

    ui_fill_rect(0, GROUND_Y, SCREEN_WIDTH, 2, COLOR_GROUND);
    ui_fill_rect(0, GROUND_Y + 2, SCREEN_WIDTH, SCREEN_HEIGHT - GROUND_Y - 2,
                 COLOR_GROUND_SOIL);
}

static void draw_bird(void) {
    const int x = BIRD_X;
    const int y = (int)bird_y;
    ui_fill_rect(x + 3, y + 3, 12, 10, COLOR_DINO_DARK);
    ui_fill_rect(x + 9, y + 1, 8, 9, COLOR_DINO_DARK);
    ui_fill_rect(x + 1, y + 6, 4, 5, COLOR_DINO_DARK);

    ui_fill_rect(x + 4, y + 4, 10, 8, COLOR_BIRD_BODY);
    ui_fill_rect(x + 10, y + 2, 6, 7, COLOR_BIRD_BODY);
    ui_fill_rect(x + 2, y + 7, 3, 3, COLOR_BIRD_BODY);
    ui_fill_rect(x + 7, y + 9, 6, 3, COLOR_BIRD_BELLY);

    if ((animation_frame & 1u) == 0) {
        ui_fill_rect(x + 4, y + 5, 9, 5, COLOR_DINO_DARK);
        ui_fill_rect(x + 5, y + 6, 7, 3, COLOR_ACCENT);
        ui_fill_rect(x + 6, y + 6, 5, 1, COLOR_BIRD_BELLY);
    } else {
        ui_fill_rect(x + 5, y + 7, 9, 5, COLOR_DINO_DARK);
        ui_fill_rect(x + 6, y + 8, 7, 3, COLOR_ACCENT);
        ui_fill_rect(x + 7, y + 8, 5, 1, COLOR_BIRD_BELLY);
    }

    ui_fill_rect(x + 11, y, 3, 2, COLOR_ACCENT);
    ui_fill_rect(x + 14, y + 3, 2, 2, COLOR_BIRD_BELLY);
    ui_fill_rect(x + 15, y + 3, 1, 1, COLOR_DINO_DARK);
    ui_fill_rect(x + 16, y + 5, 2, 3, COLOR_ACCENT);
    ui_fill_rect(x + 9, y + 13, 2, 1, COLOR_ACCENT);
    ui_fill_rect(x + 13, y + 13, 2, 1, COLOR_ACCENT);
}

static void draw(void) {
    draw_background();
    for (size_t i = 0; i < sizeof(gates) / sizeof(gates[0]); ++i) {
        if (gates[i].active) {
            draw_gate(&gates[i]);
        }
    }
    draw_bird();
    ui_fill_rect(0, 0, SCREEN_WIDTH, 18, COLOR_BLACK);
    ui_draw_text(7, 7, "SCORE", COLOR_TEXT, 1);
    ui_draw_number(43, 7, current_score, COLOR_TEXT);
    ui_draw_text(103, 7, "BEST", COLOR_TEXT, 1);
    ui_draw_number(132, 7, best_score, COLOR_TEXT);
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
