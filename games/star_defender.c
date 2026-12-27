#include <stddef.h>
#include <string.h>

#include "game.h"
#include "hardware/timer.h"

#define LANE_COUNT 3
#define PLAYER_WIDTH 18
#define PLAYER_HEIGHT 14
#define PLAYER_Y 105
#define ENEMY_WIDTH 18
#define ENEMY_HEIGHT 14
#define BULLET_WIDTH 3
#define BULLET_HEIGHT 7
#define ENEMY_COUNT 5
#define BULLET_COUNT 6
#define AMMO_CAPACITY 10
#define AMMO_BAR_WIDTH 28

#define COLOR_SPACE 0x0000
#define COLOR_STAR 0xBFFF
#define COLOR_STAR_DIM 0x7B9F
#define COLOR_SHIP 0x07FF
#define COLOR_SHIP_DARK 0x021F
#define COLOR_SHIP_LIGHT 0xDFFF
#define COLOR_ALIEN 0xF81F
#define COLOR_ALIEN_DARK 0x780F
#define COLOR_METEOR 0xFD20
#define COLOR_METEOR_DARK 0x8200
#define COLOR_SHIELD 0x07FF
#define COLOR_POWERUP 0xFFE0
#define COLOR_AMMO_FULL 0xF800
#define COLOR_AMMO_EMPTY 0x7800

typedef enum {
    ENEMY_FIGHTER,
    ENEMY_METEOR
} enemy_type_t;

typedef struct {
    float y;
    uint8_t lane;
    uint16_t color;
    enemy_type_t type;
    bool active;
} enemy_t;

typedef struct {
    float x;
    float y;
    bool active;
} bullet_t;

typedef struct {
    float y;
    uint8_t lane;
    bool active;
} powerup_t;

static const int lane_centers[LANE_COUNT] = {32, 80, 128};
static const uint16_t alien_colors[] = {COLOR_ALIEN, COLOR_GATE, COLOR_CAR_GLASS};
static const uint8_t star_positions[][2] = {
    {8, 24}, {27, 46}, {53, 31}, {74, 61}, {95, 25}, {116, 50},
    {143, 33}, {18, 83}, {43, 71}, {66, 96}, {102, 79}, {137, 92},
    {151, 66}, {84, 39}, {5, 107}, {123, 108}
};

static enemy_t enemies[ENEMY_COUNT];
static bullet_t bullets[BULLET_COUNT];
static powerup_t powerup;
static uint8_t player_lane;
static float player_x;
static float target_x;
static float enemy_spawn_timer;
static float bullet_timer;
static float powerup_spawn_timer;
static float star_scroll;
static float hit_flash_timer;
static uint32_t current_score;
static uint32_t best_score;
static uint32_t random_state = 0xD3F24A91u;
static uint8_t ammo_remaining;
static bool shield_active;
static bool game_over;

static uint32_t next_random(void) {
    random_state = random_state * 1664525u + 1013904223u;
    return random_state;
}

static bool fire_bullet(void) {
    for (size_t i = 0; i < BULLET_COUNT; ++i) {
        if (!bullets[i].active) {
            bullets[i].x = player_x - BULLET_WIDTH / 2.0f;
            bullets[i].y = PLAYER_Y - BULLET_HEIGHT;
            bullets[i].active = true;
            return true;
        }
    }
    return false;
}

static void spawn_enemy(void) {
    for (size_t i = 0; i < ENEMY_COUNT; ++i) {
        if (!enemies[i].active) {
            enemy_t *enemy = &enemies[i];
            enemy->y = -ENEMY_HEIGHT;
            enemy->lane = (uint8_t)((next_random() >> 16) % LANE_COUNT);
            enemy->type = next_random() % 5 == 0 ? ENEMY_METEOR : ENEMY_FIGHTER;
            enemy->color = alien_colors[next_random() %
                                        (sizeof(alien_colors) / sizeof(alien_colors[0]))];
            enemy->active = true;
            enemy_spawn_timer = 0.82f + (float)(next_random() % 55) / 100.0f;
            return;
        }
    }
    enemy_spawn_timer = 0.25f;
}

static void spawn_powerup(void) {
    if (!powerup.active) {
        powerup.y = -10;
        powerup.lane = (uint8_t)((next_random() >> 16) % LANE_COUNT);
        powerup.active = true;
    }
    powerup_spawn_timer = 9.0f + (float)(next_random() % 50) / 10.0f;
}

static void start(void) {
    memset(enemies, 0, sizeof(enemies));
    memset(bullets, 0, sizeof(bullets));
    memset(&powerup, 0, sizeof(powerup));
    random_state ^= time_us_32();
    player_lane = 1;
    player_x = (float)lane_centers[player_lane];
    target_x = player_x;
    enemy_spawn_timer = 0.65f;
    bullet_timer = 0;
    powerup_spawn_timer = 7.0f;
    star_scroll = 0;
    hit_flash_timer = 0;
    current_score = 0;
    ammo_remaining = AMMO_CAPACITY;
    shield_active = false;
    game_over = false;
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
    if (hit_flash_timer > 0) {
        hit_flash_timer -= delta_seconds;
        if (hit_flash_timer < 0) {
            hit_flash_timer = 0;
        }
    }
    if (input.pressed) {
        player_lane = (uint8_t)((player_lane + 1) % LANE_COUNT);
        target_x = (float)lane_centers[player_lane];
        ammo_remaining = AMMO_CAPACITY;
    }

    const float lane_change_step = 150.0f * delta_seconds;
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

    star_scroll += 24.0f * delta_seconds;
    if (star_scroll >= 86.0f) {
        star_scroll -= 86.0f;
    }

    enemy_spawn_timer -= delta_seconds;
    if (enemy_spawn_timer <= 0) {
        spawn_enemy();
    }
    powerup_spawn_timer -= delta_seconds;
    if (powerup_spawn_timer <= 0) {
        spawn_powerup();
    }

    bullet_timer -= delta_seconds;
    if (bullet_timer <= 0) {
        if (ammo_remaining > 0 && fire_bullet()) {
            --ammo_remaining;
        }
        bullet_timer += 0.28f;
    }

    float enemy_speed = 31.0f + (float)current_score * 0.65f;
    if (enemy_speed > 62.0f) {
        enemy_speed = 62.0f;
    }
    for (size_t i = 0; i < ENEMY_COUNT; ++i) {
        if (enemies[i].active) {
            enemies[i].y += enemy_speed * delta_seconds;
            if (enemies[i].y > SCREEN_HEIGHT) {
                enemies[i].active = false;
            }
        }
    }

    for (size_t i = 0; i < BULLET_COUNT; ++i) {
        bullet_t *bullet = &bullets[i];
        if (!bullet->active) {
            continue;
        }
        bullet->y -= 145.0f * delta_seconds;
        if (bullet->y + BULLET_HEIGHT < 18) {
            bullet->active = false;
            continue;
        }
        for (size_t j = 0; j < ENEMY_COUNT; ++j) {
            enemy_t *enemy = &enemies[j];
            if (!enemy->active) {
                continue;
            }
            const float enemy_center = (float)lane_centers[enemy->lane];
            const float enemy_half_width = enemy->type == ENEMY_METEOR ? 8.0f : 9.0f;
            if (bullet->x + BULLET_WIDTH > enemy_center - enemy_half_width &&
                bullet->x < enemy_center + enemy_half_width &&
                bullet->y < enemy->y + ENEMY_HEIGHT &&
                bullet->y + BULLET_HEIGHT > enemy->y) {
                bullet->active = false;
                enemy->active = false;
                ++current_score;
                if (current_score > best_score) {
                    best_score = current_score;
                }
                break;
            }
        }
    }

    if (powerup.active) {
        powerup.y += 25.0f * delta_seconds;
        const float pickup_x = (float)lane_centers[powerup.lane];
        const float player_left = player_x - PLAYER_WIDTH / 2.0f;
        const float player_right = player_x + PLAYER_WIDTH / 2.0f;
        if (player_right > pickup_x - 6 && player_left < pickup_x + 6 &&
            powerup.y + 10 > PLAYER_Y && powerup.y < PLAYER_Y + PLAYER_HEIGHT) {
            powerup.active = false;
            if (shield_active) {
                current_score += 5;
                if (current_score > best_score) {
                    best_score = current_score;
                }
            } else {
                shield_active = true;
            }
        } else if (powerup.y > SCREEN_HEIGHT) {
            powerup.active = false;
        }
    }

    const float player_left = player_x - PLAYER_WIDTH / 2.0f;
    const float player_right = player_x + PLAYER_WIDTH / 2.0f;
    for (size_t i = 0; i < ENEMY_COUNT; ++i) {
        enemy_t *enemy = &enemies[i];
        if (!enemy->active) {
            continue;
        }
        const float enemy_center = (float)lane_centers[enemy->lane];
        const float enemy_half_width = enemy->type == ENEMY_METEOR ? 8.0f : 9.0f;
        if (player_right > enemy_center - enemy_half_width &&
            player_left < enemy_center + enemy_half_width &&
            enemy->y + ENEMY_HEIGHT > PLAYER_Y &&
            enemy->y < PLAYER_Y + PLAYER_HEIGHT) {
            if (shield_active) {
                shield_active = false;
                hit_flash_timer = 0.8f;
                enemy->active = false;
            } else {
                finish_game();
                return;
            }
        }
    }
}

static void draw_stars(void) {
    for (size_t i = 0; i < sizeof(star_positions) / sizeof(star_positions[0]); ++i) {
        const int x = star_positions[i][0];
        const int y = 18 + (star_positions[i][1] + (int)star_scroll) % 86;
        const uint16_t color = i % 3 == 0 ? COLOR_STAR : COLOR_STAR_DIM;
        ui_fill_rect(x, y, i % 4 == 0 ? 2 : 1, i % 4 == 0 ? 2 : 1, color);
    }
}

static void draw_enemy(const enemy_t *enemy) {
    const int center_x = lane_centers[enemy->lane];
    const int y = (int)enemy->y;
    if (enemy->type == ENEMY_METEOR) {
        ui_fill_rect(center_x - 5, y, 10, 2, COLOR_METEOR_DARK);
        ui_fill_rect(center_x - 7, y + 2, 14, 8, COLOR_METEOR);
        ui_fill_rect(center_x - 5, y + 10, 10, 3, COLOR_METEOR_DARK);
        ui_fill_rect(center_x - 3, y + 3, 5, 3, COLOR_BIRD);
        ui_fill_rect(center_x + 3, y + 7, 3, 2, COLOR_METEOR_DARK);
        return;
    }

    ui_fill_rect(center_x - 5, y, 10, 2, COLOR_ALIEN_DARK);
    ui_fill_rect(center_x - 8, y + 2, 16, 8, COLOR_ALIEN_DARK);
    ui_fill_rect(center_x - 5, y + 10, 10, 3, COLOR_ALIEN_DARK);
    ui_fill_rect(center_x - 4, y + 2, 8, 7, enemy->color);
    ui_fill_rect(center_x - 11, y + 5, 4, 4, enemy->color);
    ui_fill_rect(center_x + 7, y + 5, 4, 4, enemy->color);
    ui_fill_rect(center_x - 2, y + 4, 2, 2, COLOR_BIRD);
    ui_fill_rect(center_x + 2, y + 4, 2, 2, COLOR_BIRD);
    ui_fill_rect(center_x - 1, y + 5, 1, 1, COLOR_BLACK);
    ui_fill_rect(center_x + 3, y + 5, 1, 1, COLOR_BLACK);
}

static void draw_bullet(const bullet_t *bullet) {
    const int x = (int)bullet->x;
    const int y = (int)bullet->y;
    ui_fill_rect(x, y, BULLET_WIDTH, BULLET_HEIGHT, COLOR_AMMO_FULL);
    ui_fill_rect(x + 1, y, 1, BULLET_HEIGHT, COLOR_AMMO_EMPTY);
}

static void draw_powerup(void) {
    const int center_x = lane_centers[powerup.lane];
    const int y = (int)powerup.y;
    ui_fill_rect(center_x - 2, y, 4, 2, COLOR_POWERUP);
    ui_fill_rect(center_x - 5, y + 2, 10, 5, COLOR_POWERUP);
    ui_fill_rect(center_x - 3, y + 7, 6, 2, COLOR_POWERUP);
    ui_fill_rect(center_x - 1, y + 2, 2, 5, COLOR_SHIELD);
    ui_fill_rect(center_x - 3, y + 4, 6, 2, COLOR_SHIELD);
}

static void draw_player(void) {
    if (hit_flash_timer > 0 &&
        (int)(hit_flash_timer * 10.0f) % 2 == 0) {
        return;
    }

    const int center_x = (int)player_x;
    const int x = center_x - PLAYER_WIDTH / 2;
    const int y = PLAYER_Y;

    if (shield_active) {
        ui_fill_rect(x - 2, y + 4, 1, 7, COLOR_SHIELD);
        ui_fill_rect(x + PLAYER_WIDTH + 1, y + 4, 1, 7, COLOR_SHIELD);
        ui_fill_rect(x + 3, y + 1, 3, 1, COLOR_SHIELD);
        ui_fill_rect(x + PLAYER_WIDTH - 6, y + 1, 3, 1, COLOR_SHIELD);
        ui_fill_rect(x + 3, y + PLAYER_HEIGHT, 3, 1, COLOR_SHIELD);
        ui_fill_rect(x + PLAYER_WIDTH - 6, y + PLAYER_HEIGHT, 3, 1, COLOR_SHIELD);
    }

    ui_fill_rect(x + 7, y, 4, 13, COLOR_SHIP_DARK);
    ui_fill_rect(x + 5, y + 4, 8, 8, COLOR_SHIP_DARK);
    ui_fill_rect(x + 1, y + 8, 16, 5, COLOR_SHIP_DARK);
    ui_fill_rect(x + 3, y + 7, 3, 5, COLOR_ACCENT);
    ui_fill_rect(x + 12, y + 7, 3, 5, COLOR_ACCENT);
    ui_fill_rect(x + 7, y + 1, 4, 10, COLOR_SHIP);
    ui_fill_rect(x + 5, y + 5, 8, 5, COLOR_SHIP);
    ui_fill_rect(x + 1, y + 9, 4, 3, COLOR_SHIP);
    ui_fill_rect(x + 13, y + 9, 4, 3, COLOR_SHIP);
    ui_fill_rect(x + 8, y + 3, 2, 4, COLOR_SHIP_LIGHT);
    ui_fill_rect(x + 6, y + 12, 2, 2, COLOR_METEOR);
    ui_fill_rect(x + 10, y + 12, 2, 2, COLOR_METEOR);
}

static void draw(void) {
    ui_clear_screen(COLOR_SPACE);
    draw_stars();

    if (powerup.active) {
        draw_powerup();
    }
    for (size_t i = 0; i < ENEMY_COUNT; ++i) {
        if (enemies[i].active) {
            draw_enemy(&enemies[i]);
        }
    }
    for (size_t i = 0; i < BULLET_COUNT; ++i) {
        if (bullets[i].active) {
            draw_bullet(&bullets[i]);
        }
    }
    draw_player();

    ui_fill_rect(0, 0, SCREEN_WIDTH, 18, COLOR_BLACK);
    ui_draw_text(2, 5, "SCORE", COLOR_ACCENT, 1);
    ui_draw_number(33, 5, current_score, COLOR_TEXT);
    ui_draw_text(66, 5, "BEST", COLOR_ACCENT, 1);
    ui_draw_number(91, 5, best_score, COLOR_TEXT);
    ui_fill_rect(122, 6, AMMO_BAR_WIDTH, 6, COLOR_AMMO_EMPTY);
    const int ammo_width =
        AMMO_BAR_WIDTH * ammo_remaining / AMMO_CAPACITY;
    if (ammo_width > 0) {
        ui_fill_rect(122, 6, ammo_width, 6, COLOR_AMMO_FULL);
    }
    if (shield_active) {
        ui_fill_rect(153, 5, 7, 8, COLOR_SHIELD);
        ui_fill_rect(155, 7, 3, 4, COLOR_BLACK);
    }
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

const game_t stardefender_game = {
    .name = "STAR DEFENDER",
    .start = start,
    .update = update,
    .draw = draw,
    .is_over = is_over,
    .score = score,
    .best_score = high_score
};
