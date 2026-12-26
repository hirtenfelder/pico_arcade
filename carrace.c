#include <stddef.h>
#include <string.h>

#include "game.h"

#define ROAD_LEFT 18
#define ROAD_WIDTH 124
#define ROAD_RIGHT (ROAD_LEFT + ROAD_WIDTH)
#define LANE_COUNT 2
#define CAR_WIDTH 18
#define CAR_HEIGHT 24
#define PLAYER_Y 94

enum vehicle_type {
    VEHICLE_CAR,
    VEHICLE_BUS,
    VEHICLE_TRUCK
};

typedef struct {
    float y;
    uint8_t lane;
    uint8_t height;
    enum vehicle_type type;
    uint16_t color;
    bool active;
    bool scored;
} traffic_vehicle_t;

static const int lane_centers[LANE_COUNT] = {49, 111};
static const uint16_t car_colors[] = {0xF800, 0x001F, 0x07E0, 0xF81F, 0xFD20};
static traffic_vehicle_t traffic[4];
static uint8_t player_lane;
static uint8_t previous_spawn_lane;
static float player_x;
static float target_x;
static float road_speed;
static float spawn_distance;
static float road_scroll;
static uint32_t current_score;
static uint32_t best_score;
static uint32_t random_state = 0xA53C9217u;
static bool game_over;

static uint32_t next_random(void) {
    random_state = random_state * 1664525u + 1013904223u;
    return random_state;
}

static void carrace_start(void) {
    memset(traffic, 0, sizeof(traffic));
    player_lane = 0;
    previous_spawn_lane = 1;
    player_x = (float)lane_centers[player_lane];
    target_x = player_x;
    road_speed = 1.7f;
    spawn_distance = 48;
    road_scroll = 0;
    current_score = 0;
    game_over = false;
}

static void spawn_traffic_vehicle(void) {
    for (size_t i = 0; i < sizeof(traffic) / sizeof(traffic[0]); ++i) {
        if (!traffic[i].active) {
            uint8_t lane = (uint8_t)(next_random() % LANE_COUNT);
            if (lane == previous_spawn_lane) {
                lane = (uint8_t)(1 - lane);
            }
            const uint32_t type_roll = next_random() % 10;
            if (type_roll < 6) {
                traffic[i].type = VEHICLE_CAR;
                traffic[i].height = CAR_HEIGHT;
                traffic[i].color = car_colors[next_random() %
                                               (sizeof(car_colors) / sizeof(car_colors[0]))];
            } else if (type_roll < 8) {
                traffic[i].type = VEHICLE_BUS;
                traffic[i].height = 34;
                traffic[i].color = 0x001F;
            } else {
                traffic[i].type = VEHICLE_TRUCK;
                traffic[i].height = 32;
                traffic[i].color = 0xFD20;
            }
            traffic[i].y = -(float)traffic[i].height;
            traffic[i].lane = lane;
            traffic[i].active = true;
            traffic[i].scored = false;
            previous_spawn_lane = lane;
            spawn_distance = (float)(92 + next_random() % 38);
            return;
        }
    }
    spawn_distance = 30;
}

static void update(float delta_seconds, game_input_t input) {
    if (game_over) {
        return;
    }
    if (input.pressed) {
        player_lane = (uint8_t)(1 - player_lane);
        target_x = (float)lane_centers[player_lane];
    }

    const float lane_change_step = 180.0f * delta_seconds;
    if (player_x < target_x) {
        player_x += lane_change_step;
        if (player_x > target_x) {
            player_x = target_x;
        }
    } else if (player_x > target_x) {
        player_x -= lane_change_step;
        if (player_x < target_x) {
            player_x = target_x;
        }
    }

    road_speed += 0.025f * delta_seconds;
    road_scroll += road_speed;
    spawn_distance -= road_speed;
    if (spawn_distance <= 0) {
        spawn_traffic_vehicle();
    }

    const int player_top = PLAYER_Y;
    const int player_bottom = PLAYER_Y + CAR_HEIGHT;
    const float player_left = player_x - CAR_WIDTH / 2.0f;
    const float player_right = player_x + CAR_WIDTH / 2.0f;
    for (size_t i = 0; i < sizeof(traffic) / sizeof(traffic[0]); ++i) {
        traffic_vehicle_t *car = &traffic[i];
        if (!car->active) {
            continue;
        }
        car->y += road_speed;
        const int car_top = (int)car->y;
        const int car_bottom = car_top + car->height;
        const float car_center_x = (float)lane_centers[car->lane];
        const float car_half_width = car->type == VEHICLE_CAR ? 10.0f : 13.0f;

        if (!car->scored && car_top > player_bottom) {
            car->scored = true;
            ++current_score;
        }
        if (car_top >= SCREEN_HEIGHT) {
            car->active = false;
        } else if (player_right > car_center_x - car_half_width &&
                   player_left < car_center_x + car_half_width &&
                   car_bottom > player_top && car_top < player_bottom) {
            if (current_score > best_score) {
                best_score = current_score;
            }
            game_over = true;
            return;
        }
    }
}

static void draw_car(int center_x, int y, uint16_t body_color) {
    const int x = center_x - CAR_WIDTH / 2;
    ui_fill_rect(x + 4, y, 10, 4, body_color);
    ui_fill_rect(x + 1, y + 4, 16, 15, body_color);
    ui_fill_rect(x + 4, y + 19, 10, 5, body_color);
    ui_fill_rect(x + 4, y + 6, 10, 6, COLOR_CAR_GLASS);
    ui_fill_rect(x - 1, y + 5, 3, 6, COLOR_BG);
    ui_fill_rect(x + 16, y + 5, 3, 6, COLOR_BG);
    ui_fill_rect(x - 1, y + 16, 3, 6, COLOR_BG);
    ui_fill_rect(x + 16, y + 16, 3, 6, COLOR_BG);
}

static void draw_bus(int center_x, int y, uint16_t body_color) {
    const int x = center_x - 13;
    ui_fill_rect(x + 2, y, 22, 34, body_color);
    ui_fill_rect(x + 4, y + 5, 5, 9, COLOR_CAR_GLASS);
    ui_fill_rect(x + 11, y + 5, 5, 9, COLOR_CAR_GLASS);
    ui_fill_rect(x + 18, y + 5, 4, 9, COLOR_CAR_GLASS);
    ui_fill_rect(x + 4, y + 17, 18, 2, COLOR_ACCENT);
    ui_fill_rect(x + 1, y + 8, 3, 7, COLOR_BG);
    ui_fill_rect(x + 22, y + 8, 3, 7, COLOR_BG);
    ui_fill_rect(x + 1, y + 24, 3, 7, COLOR_BG);
    ui_fill_rect(x + 22, y + 24, 3, 7, COLOR_BG);
    ui_fill_rect(x + 5, y + 29, 4, 2, COLOR_BIRD);
    ui_fill_rect(x + 17, y + 29, 4, 2, COLOR_BIRD);
}

static void draw_truck(int center_x, int y, uint16_t cab_color) {
    const int x = center_x - 13;
    ui_fill_rect(x + 2, y, 22, 17, 0xAD55);
    ui_fill_rect(x + 4, y + 4, 18, 2, COLOR_MUTED);
    ui_fill_rect(x + 4, y + 10, 18, 2, COLOR_MUTED);
    ui_fill_rect(x + 3, y + 17, 20, 15, cab_color);
    ui_fill_rect(x + 6, y + 20, 14, 6, COLOR_CAR_GLASS);
    ui_fill_rect(x + 1, y + 20, 3, 7, COLOR_BG);
    ui_fill_rect(x + 22, y + 20, 3, 7, COLOR_BG);
    ui_fill_rect(x + 5, y + 28, 4, 2, COLOR_BIRD);
    ui_fill_rect(x + 17, y + 28, 4, 2, COLOR_BIRD);
}

static void draw_traffic_vehicle(const traffic_vehicle_t *vehicle) {
    const int center_x = lane_centers[vehicle->lane];
    const int y = (int)vehicle->y;
    if (vehicle->type == VEHICLE_BUS) {
        draw_bus(center_x, y, vehicle->color);
    } else if (vehicle->type == VEHICLE_TRUCK) {
        draw_truck(center_x, y, vehicle->color);
    } else {
        draw_car(center_x, y, vehicle->color);
    }
}

static void draw(void) {
    ui_clear_screen(COLOR_CACTUS);
    ui_fill_rect(ROAD_LEFT, 0, ROAD_WIDTH, SCREEN_HEIGHT, COLOR_ROAD);
    ui_fill_rect(ROAD_LEFT - 3, 0, 3, SCREEN_HEIGHT, COLOR_TEXT);
    ui_fill_rect(ROAD_RIGHT, 0, 3, SCREEN_HEIGHT, COLOR_TEXT);

    const int dash_offset = (int)road_scroll % 28;
    for (int y = 20 - dash_offset; y < SCREEN_HEIGHT; y += 28) {
        ui_fill_rect(79, y, 2, 14, COLOR_ACCENT);
    }

    for (size_t i = 0; i < sizeof(traffic) / sizeof(traffic[0]); ++i) {
        if (traffic[i].active) {
            draw_traffic_vehicle(&traffic[i]);
        }
    }
    draw_car((int)player_x, PLAYER_Y, COLOR_BIRD);

    ui_fill_rect(0, 0, SCREEN_WIDTH, 16, COLOR_BLACK);
    ui_draw_text(7, 5, "SCORE", COLOR_MUTED, 1);
    ui_draw_number(43, 5, current_score, COLOR_TEXT);
    ui_draw_text(103, 5, "BEST", COLOR_MUTED, 1);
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

const game_t carrace_game = {
    .name = "CAR RACE",
    .start = carrace_start,
    .update = update,
    .draw = draw,
    .is_over = is_over,
    .score = score,
    .best_score = high_score
};
