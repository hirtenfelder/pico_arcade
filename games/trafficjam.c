#include <stddef.h>
#include <string.h>

#include "game.h"
#include "hardware/timer.h"

#define ROAD_LEFT 18
#define ROAD_WIDTH 124
#define ROAD_RIGHT (ROAD_LEFT + ROAD_WIDTH)
#define LANE_COUNT 2
#define CAR_WIDTH 18
#define CAR_HEIGHT 24
#define START_SPEED 50.0f
#define SPEED_ACCELERATION 0.75f
#define PLAYER_Y 94

enum vehicle_type {
    VEHICLE_CAR,
    VEHICLE_BUS,
    VEHICLE_TRUCK,
    VEHICLE_POTHOLE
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

static void trafficjam_start(void) {
    memset(traffic, 0, sizeof(traffic));
    random_state ^= time_us_32();
    player_lane = 0;
    player_x = (float)lane_centers[player_lane];
    target_x = player_x;
    road_speed = START_SPEED;
    spawn_distance = 48;
    road_scroll = 0;
    current_score = 0;
    game_over = false;
}

static void spawn_traffic_vehicle(void) {
    for (size_t i = 0; i < sizeof(traffic) / sizeof(traffic[0]); ++i) {
        if (!traffic[i].active) {
            const uint8_t lane = (uint8_t)((next_random() >> 16) % LANE_COUNT);
            const uint32_t type_roll = next_random() % 20;
            if (type_roll < 10) {
                traffic[i].type = VEHICLE_CAR;
                traffic[i].height = CAR_HEIGHT;
                traffic[i].color = car_colors[next_random() %
                                               (sizeof(car_colors) / sizeof(car_colors[0]))];
            } else if (type_roll < 13) {
                traffic[i].type = VEHICLE_BUS;
                traffic[i].height = 34;
                traffic[i].color = 0x001F;
            } else if (type_roll < 16) {
                traffic[i].type = VEHICLE_TRUCK;
                traffic[i].height = 32;
                traffic[i].color = 0xFD20;
            } else {
                traffic[i].type = VEHICLE_POTHOLE;
                traffic[i].height = 12;
                traffic[i].color = COLOR_BLACK;
            }
            traffic[i].y = -(float)traffic[i].height;
            traffic[i].lane = lane;
            traffic[i].active = true;
            traffic[i].scored = false;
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

    road_speed += SPEED_ACCELERATION * delta_seconds;
    const float distance = road_speed * delta_seconds;
    road_scroll += distance;
    spawn_distance -= distance;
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
        car->y += distance;
        const int car_top = (int)car->y;
        const int car_bottom = car_top + car->height;
        const float car_center_x = (float)lane_centers[car->lane];
        const float car_half_width = car->type == VEHICLE_CAR ? 10.0f :
                                     car->type == VEHICLE_POTHOLE ? 12.0f : 13.0f;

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

static uint16_t shade_color(uint16_t color) {
    const uint16_t red = ((color >> 11) & 0x1Fu) * 3 / 4;
    const uint16_t green = ((color >> 5) & 0x3Fu) * 3 / 4;
    const uint16_t blue = (color & 0x1Fu) * 3 / 4;
    return (uint16_t)((red << 11) | (green << 5) | blue);
}

static void draw_car(int center_x, int y, uint16_t body_color) {
    const int x = center_x - CAR_WIDTH / 2;
    const uint16_t body_shade = shade_color(body_color);
    ui_fill_rect(x + 3, y, 12, 24, body_shade);
    ui_fill_rect(x + 4, y + 1, 10, 22, body_color);
    ui_fill_rect(x + 2, y + 6, 14, 12, body_color);

    ui_fill_rect(x + 1, y + 5, 3, 6, COLOR_BLACK);
    ui_fill_rect(x + 15, y + 5, 3, 6, COLOR_BLACK);
    ui_fill_rect(x + 1, y + 16, 3, 6, COLOR_BLACK);
    ui_fill_rect(x + 15, y + 16, 3, 6, COLOR_BLACK);
    ui_fill_rect(x + 2, y + 6, 1, 3, COLOR_MUTED);
    ui_fill_rect(x + 16, y + 6, 1, 3, COLOR_MUTED);
    ui_fill_rect(x + 2, y + 17, 1, 3, COLOR_MUTED);
    ui_fill_rect(x + 16, y + 17, 1, 3, COLOR_MUTED);

    ui_fill_rect(x + 5, y + 4, 8, 7, body_shade);
    ui_fill_rect(x + 6, y + 5, 6, 5, COLOR_CAR_GLASS);
    ui_fill_rect(x + 5, y + 12, 8, 4, body_shade);
    ui_fill_rect(x + 6, y + 13, 6, 2, COLOR_CAR_GLASS);
    ui_fill_rect(x + 4, y + 17, 1, 4, body_shade);
    ui_fill_rect(x + 13, y + 17, 1, 4, body_shade);
    ui_fill_rect(x + 5, y + 1, 2, 1, COLOR_BIRD);
    ui_fill_rect(x + 11, y + 1, 2, 1, COLOR_BIRD);
    ui_fill_rect(x + 5, y + 22, 2, 1, COLOR_CAR);
    ui_fill_rect(x + 11, y + 22, 2, 1, COLOR_CAR);
}

static void draw_bus(int center_x, int y, uint16_t body_color) {
    const int x = center_x - 13;
    const uint16_t body_shade = shade_color(body_color);
    ui_fill_rect(x + 1, y, 24, 34, body_shade);
    ui_fill_rect(x + 2, y + 1, 22, 31, body_color);
    ui_fill_rect(x + 4, y + 2, 18, 2, COLOR_BIRD);
    ui_fill_rect(x + 4, y + 5, 18, 11, body_shade);
    ui_fill_rect(x + 5, y + 6, 4, 8, COLOR_CAR_GLASS);
    ui_fill_rect(x + 11, y + 6, 4, 8, COLOR_CAR_GLASS);
    ui_fill_rect(x + 17, y + 6, 4, 8, COLOR_CAR_GLASS);
    ui_fill_rect(x + 4, y + 17, 18, 7, body_shade);
    ui_fill_rect(x + 5, y + 18, 16, 5, COLOR_CAR_GLASS);
    ui_fill_rect(x + 4, y + 25, 18, 2, body_shade);
    ui_fill_rect(x + 2, y + 29, 22, 3, body_shade);

    ui_fill_rect(x + 1, y + 8, 3, 7, COLOR_BLACK);
    ui_fill_rect(x + 22, y + 8, 3, 7, COLOR_BLACK);
    ui_fill_rect(x + 1, y + 24, 3, 7, COLOR_BLACK);
    ui_fill_rect(x + 22, y + 24, 3, 7, COLOR_BLACK);
    ui_fill_rect(x + 2, y + 9, 1, 4, COLOR_MUTED);
    ui_fill_rect(x + 23, y + 9, 1, 4, COLOR_MUTED);
    ui_fill_rect(x + 5, y + 30, 4, 1, COLOR_BIRD);
    ui_fill_rect(x + 17, y + 30, 4, 1, COLOR_BIRD);
    ui_fill_rect(x + 5, y + 27, 3, 1, COLOR_CAR);
    ui_fill_rect(x + 18, y + 27, 3, 1, COLOR_CAR);
}

static void draw_truck(int center_x, int y, uint16_t cab_color) {
    const int x = center_x - 13;
    const uint16_t container_color = 0xAD55;
    const uint16_t cab_shade = shade_color(cab_color);
    ui_fill_rect(x + 1, y, 24, 17, shade_color(container_color));
    ui_fill_rect(x + 2, y + 1, 22, 15, container_color);
    ui_fill_rect(x + 4, y + 3, 18, 1, COLOR_MUTED);
    ui_fill_rect(x + 4, y + 7, 18, 1, COLOR_MUTED);
    ui_fill_rect(x + 4, y + 11, 18, 1, COLOR_MUTED);
    ui_fill_rect(x + 4, y + 15, 18, 1, COLOR_MUTED);
    ui_fill_rect(x + 3, y + 17, 20, 15, cab_shade);
    ui_fill_rect(x + 4, y + 18, 18, 12, cab_color);
    ui_fill_rect(x + 6, y + 19, 14, 8, cab_shade);
    ui_fill_rect(x + 7, y + 20, 12, 6, COLOR_CAR_GLASS);
    ui_fill_rect(x + 4, y + 28, 18, 2, cab_shade);

    ui_fill_rect(x + 1, y + 20, 3, 7, COLOR_BLACK);
    ui_fill_rect(x + 22, y + 20, 3, 7, COLOR_BLACK);
    ui_fill_rect(x + 2, y + 21, 1, 4, COLOR_MUTED);
    ui_fill_rect(x + 23, y + 21, 1, 4, COLOR_MUTED);
    ui_fill_rect(x + 5, y + 30, 4, 1, COLOR_BIRD);
    ui_fill_rect(x + 17, y + 30, 4, 1, COLOR_BIRD);
    ui_fill_rect(x + 5, y + 28, 3, 1, COLOR_CAR);
    ui_fill_rect(x + 18, y + 28, 3, 1, COLOR_CAR);
}

static void draw_pothole(int center_x, int y) {
    const int x = center_x - 12;
    ui_fill_rect(x + 3, y + 2, 18, 8, 0x0000);
    ui_fill_rect(x + 5, y + 1, 14, 10, 0x18E3);
    ui_fill_rect(x + 7, y + 3, 10, 6, 0x0000);
    ui_fill_rect(x + 9, y + 4, 6, 4, 0x0841);
    ui_fill_rect(x + 6, y + 1, 4, 1, COLOR_MUTED);
    ui_fill_rect(x + 15, y + 9, 4, 1, COLOR_MUTED);
    ui_fill_rect(x + 3, y + 4, 2, 3, COLOR_MUTED);
    ui_fill_rect(x + 19, y + 6, 2, 3, COLOR_MUTED);
}

static void draw_traffic_vehicle(const traffic_vehicle_t *vehicle) {
    const int center_x = lane_centers[vehicle->lane];
    const int y = (int)vehicle->y;
    if (vehicle->type == VEHICLE_BUS) {
        draw_bus(center_x, y, vehicle->color);
    } else if (vehicle->type == VEHICLE_TRUCK) {
        draw_truck(center_x, y, vehicle->color);
    } else if (vehicle->type == VEHICLE_POTHOLE) {
        draw_pothole(center_x, y);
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
    for (int y = 20 + dash_offset - 28; y < SCREEN_HEIGHT; y += 28) {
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

const game_t trafficjam_game = {
    .name = "TRAFFIC JAM",
    .start = trafficjam_start,
    .update = update,
    .draw = draw,
    .is_over = is_over,
    .score = score,
    .best_score = high_score
};
