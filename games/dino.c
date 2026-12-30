#include <stddef.h>
#include <string.h>

#include "game.h"

#define GROUND_Y 105
#define DINO_X 22
#define DINO_WIDTH 20
#define DINO_HEIGHT 22
#define START_SPEED 50.0f
#define SPEED_ACCELERATION 1.5f
#define MAX_SPEED 85.0f
#define SCORE_PER_PIXEL 0.2f
#define COLOR_DINO_BELLY 0xD69A
#define COLOR_CLOUD 0xEFFF
#define COLOR_SUN 0xFFE0
#define COLOR_MOUNTAIN_FAR 0x1D5A
#define COLOR_MOUNTAIN_NEAR 0x2678
#define COLOR_GROUND_TOP 0xD6BA
#define COLOR_GROUND_SOIL 0x9B74
#define COLOR_CACTUS_DARK 0x0320
#define COLOR_CACTUS_SHADE 0x04A0

typedef struct {
    float x;
    int width;
    int height;
    bool active;
} obstacle_t;

static obstacle_t obstacles[3];
static float dino_y;
static float dino_velocity;
static float game_speed;
static float spawn_distance;
static float score_progress;
static float scenery_scroll;
static float cloud_scroll;
static uint32_t current_score;
static uint32_t best_score;
static uint32_t random_state = 0x42D1A93Bu;
static uint8_t animation_frame;
static bool game_over;

static uint32_t next_random(void) {
    random_state = random_state * 1664525u + 1013904223u;
    return random_state;
}

static void dino_start(void) {
    memset(obstacles, 0, sizeof(obstacles));
    dino_y = GROUND_Y - DINO_HEIGHT;
    dino_velocity = 0;
    game_speed = START_SPEED;
    spawn_distance = 64;
    score_progress = 0;
    scenery_scroll = 0;
    cloud_scroll = 0;
    current_score = 0;
    animation_frame = 0;
    game_over = false;
}

static void spawn_obstacle(void) {
    for (size_t i = 0; i < sizeof(obstacles) / sizeof(obstacles[0]); ++i) {
        if (!obstacles[i].active) {
            obstacles[i].x = SCREEN_WIDTH + 4;
            obstacles[i].width = 8 + (int)(next_random() % 5);
            obstacles[i].height = 16 + (int)(next_random() % 13);
            obstacles[i].active = true;
            spawn_distance = (float)(72 + next_random() % 60);
            return;
        }
    }
    spawn_distance = 24;
}

static bool collision_with(const obstacle_t *obstacle, int dino_top) {
    const int left = DINO_X + 3;
    const int right = DINO_X + DINO_WIDTH - 2;
    const int obstacle_left = (int)obstacle->x + 1;
    const int obstacle_right = (int)obstacle->x + obstacle->width - 1;
    const int obstacle_top = GROUND_Y - obstacle->height;
    return right > obstacle_left && left < obstacle_right &&
           dino_top + DINO_HEIGHT - 2 > obstacle_top;
}

static void update(float delta_seconds, game_input_t input) {
    if (game_over) {
        return;
    }
    if (input.pressed && dino_y >= GROUND_Y - DINO_HEIGHT) {
        dino_velocity = -190.0f;
    }

    dino_velocity += 380.0f * delta_seconds;
    dino_y += dino_velocity * delta_seconds;
    if (dino_y > GROUND_Y - DINO_HEIGHT) {
        dino_y = GROUND_Y - DINO_HEIGHT;
        dino_velocity = 0;
    }

    game_speed += SPEED_ACCELERATION * delta_seconds;
    if (game_speed > MAX_SPEED) {
        game_speed = MAX_SPEED;
    }
    const float distance = game_speed * delta_seconds;
    score_progress += distance * SCORE_PER_PIXEL;
    current_score = (uint32_t)score_progress;
    scenery_scroll += distance;
    cloud_scroll += distance * 0.28f;
    spawn_distance -= distance;
    if (spawn_distance <= 0) {
        spawn_obstacle();
    }

    for (size_t i = 0; i < sizeof(obstacles) / sizeof(obstacles[0]); ++i) {
        obstacle_t *obstacle = &obstacles[i];
        if (!obstacle->active) {
            continue;
        }
        obstacle->x -= distance;
        if (obstacle->x < -obstacle->width) {
            obstacle->active = false;
        } else if (collision_with(obstacle, (int)dino_y)) {
            if (current_score > best_score) {
                best_score = current_score;
            }
            game_over = true;
            return;
        }
    }
    ++animation_frame;
}

static void draw_dino(int x, int y, bool running) {
    if (y < GROUND_Y - DINO_HEIGHT) {
        const int jump_height = GROUND_Y - DINO_HEIGHT - y;
        const int shadow_width = jump_height > 34 ? 8 : 18 - jump_height / 4;
        ui_fill_rect(x + 11 - shadow_width / 2, GROUND_Y + 3,
                     shadow_width, 2, COLOR_GROUND_SOIL);
    }

    ui_fill_rect(x + 4, y + 8, 12, 10, COLOR_DINO_DARK);
    ui_fill_rect(x + 5, y + 7, 11, 10, COLOR_DINO);
    ui_fill_rect(x + 10, y + 2, 10, 9, COLOR_DINO_DARK);
    ui_fill_rect(x + 11, y + 2, 9, 8, COLOR_DINO);
    ui_fill_rect(x + 17, y + 6, 5, 4, COLOR_DINO);
    ui_fill_rect(x + 1, y + 11, 5, 4, COLOR_DINO_DARK);
    ui_fill_rect(x + 2, y + 11, 4, 3, COLOR_DINO);
    ui_fill_rect(x + 7, y + 11, 7, 4, COLOR_DINO_BELLY);
    ui_fill_rect(x + 13, y + 12, 5, 2, COLOR_DINO);
    ui_fill_rect(x + 14, y + 4, 4, 4, COLOR_CLOUD);
    ui_fill_rect(x + 16, y + 5, 2, 2, COLOR_DINO_DARK);
    ui_fill_rect(x + 19, y + 7, 1, 1, COLOR_DINO_DARK);
    ui_fill_rect(x + 6, y + 6, 3, 3, COLOR_DINO);
    const bool grounded = dino_y >= GROUND_Y - DINO_HEIGHT;
    const uint8_t leg_phase = running && grounded ? animation_frame & 1u : 0;
    if (leg_phase == 0) {
        ui_fill_rect(x + 8, y + 17, 4, 4, COLOR_DINO);
        ui_fill_rect(x + 8, y + 20, 4, 2, COLOR_DINO_DARK);
        ui_fill_rect(x + 14, y + 17, 4, 4, COLOR_DINO);
        ui_fill_rect(x + 14, y + 20, 4, 2, COLOR_DINO_DARK);
    } else {
        ui_fill_rect(x + 6, y + 17, 4, 3, COLOR_DINO);
        ui_fill_rect(x + 5, y + 19, 4, 3, COLOR_DINO_DARK);
        ui_fill_rect(x + 15, y + 17, 4, 4, COLOR_DINO);
        ui_fill_rect(x + 17, y + 20, 3, 2, COLOR_DINO_DARK);
    }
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
    const int base_y = GROUND_Y;
    for (int y = peak_y; y < base_y; y += 2) {
        const int width = (y - peak_y) * half_width / (base_y - peak_y);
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

    ui_fill_rect(0, GROUND_Y, SCREEN_WIDTH, SCREEN_HEIGHT - GROUND_Y, COLOR_GROUND_TOP);
    ui_fill_rect(0, GROUND_Y + 2, SCREEN_WIDTH, SCREEN_HEIGHT - GROUND_Y - 2,
                 COLOR_GROUND_SOIL);
    ui_fill_rect(0, GROUND_Y, SCREEN_WIDTH, 1, COLOR_GROUND);
    const int ground_offset = (int)scenery_scroll % 23;
    for (int x = 5 - ground_offset; x < SCREEN_WIDTH; x += 23) {
        ui_fill_rect(x, GROUND_Y + 6 + ((x + 23) % 3), 5, 1, COLOR_GROUND_TOP);
        ui_fill_rect(x + 11, GROUND_Y + 13, 3, 1, COLOR_MUTED);
    }
}

static void draw_cactus(const obstacle_t *obstacle) {
    const int x = (int)obstacle->x;
    const int y = GROUND_Y - obstacle->height;
    ui_fill_rect(x + obstacle->width / 3, y, obstacle->width / 3 + 1,
                 obstacle->height, COLOR_CACTUS_DARK);
    ui_fill_rect(x, y + obstacle->height / 3, obstacle->width / 2, 3,
                 COLOR_CACTUS_DARK);
    ui_fill_rect(x, y + obstacle->height / 3 - 3, 3, 6, COLOR_CACTUS_DARK);
    ui_fill_rect(x + obstacle->width / 2, y + obstacle->height / 2,
                 obstacle->width / 2, 3, COLOR_CACTUS_DARK);
    ui_fill_rect(x + obstacle->width - 3, y + obstacle->height / 2 - 3,
                 3, 6, COLOR_CACTUS_DARK);
    ui_fill_rect(x + obstacle->width / 2, y + 3, 1, obstacle->height - 4,
                 COLOR_CACTUS_SHADE);
    ui_fill_rect(x + 2, y + obstacle->height / 3, 1, 2, COLOR_CACTUS_SHADE);
    ui_fill_rect(x + obstacle->width - 2, y + obstacle->height / 2, 1, 2,
                 COLOR_CACTUS_SHADE);
}

static void draw(void) {
    draw_background();
    for (size_t i = 0; i < sizeof(obstacles) / sizeof(obstacles[0]); ++i) {
        if (obstacles[i].active) {
            draw_cactus(&obstacles[i]);
        }
    }
    draw_dino(DINO_X, (int)dino_y, true);
    ui_fill_rect(0, 0, SCREEN_WIDTH, 18, COLOR_BLACK);
    ui_draw_text(7, 5, "SCORE", COLOR_ACCENT, 1);
    ui_draw_number(43, 5, current_score, COLOR_TEXT);
    ui_draw_text(103, 5, "BEST", COLOR_ACCENT, 1);
    ui_draw_number(132, 5, best_score, COLOR_TEXT);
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

const game_t dino_game = {
    .name = "DINO RUN",
    .start = dino_start,
    .update = update,
    .draw = draw,
    .is_over = is_over,
    .score = score,
    .best_score = high_score
};
