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
#define BOSS_SCORE_INTERVAL 100u
#define BOSS_BASE_HEALTH 8u
#define BOSS_HEALTH_STEP 2u
#define BOSS_MAX_HEALTH 12u
#define BOSS_Y 29
#define BOSS_WIDTH 34
#define BOSS_HEIGHT 22
#define BOSS_PROJECTILE_WIDTH 8
#define BOSS_PROJECTILE_HEIGHT 10
#define BOSS_WARNING_SECONDS 0.75f
#define BOSS_VULNERABLE_SECONDS 1.6f
#define BOSS_MOVE_SECONDS 0.55f
#define BOSS_EXPLOSION_SECONDS 0.65f
#define BOSS_PROJECTILE_SPEED 115.0f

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

typedef enum {
    BOSS_WARNING,
    BOSS_ATTACK,
    BOSS_VULNERABLE,
    BOSS_MOVING,
    BOSS_EXPLODING
} boss_phase_t;

typedef struct {
    uint16_t body;
    uint16_t dark;
    uint16_t accent;
} boss_palette_t;

typedef struct {
    float phase_timer;
    float projectile_y;
    float x;
    float move_start_x;
    float move_elapsed;
    uint8_t lane;
    uint8_t target_lane;
    uint8_t health;
    uint8_t max_health;
    boss_palette_t palette;
    boss_phase_t phase;
    bool active;
} boss_t;

static const int lane_centers[LANE_COUNT] = {32, 80, 128};
static const uint16_t alien_colors[] = {COLOR_ALIEN, COLOR_GATE, COLOR_CAR_GLASS};
static const boss_palette_t boss_palettes[] = {
    {COLOR_ALIEN, COLOR_ALIEN_DARK, COLOR_METEOR},
    {0x07E0, 0x03E0, COLOR_POWERUP},
    {0x001F, 0x0010, COLOR_SHIP_LIGHT},
    {0xF800, 0x7800, COLOR_POWERUP},
    {COLOR_METEOR, COLOR_METEOR_DARK, COLOR_SHIP_LIGHT}
};
static const uint8_t star_positions[][2] = {
    {8, 24}, {27, 46}, {53, 31}, {74, 61}, {95, 25}, {116, 50},
    {143, 33}, {18, 83}, {43, 71}, {66, 96}, {102, 79}, {137, 92},
    {151, 66}, {84, 39}, {5, 107}, {123, 108}
};

static enemy_t enemies[ENEMY_COUNT];
static bullet_t bullets[BULLET_COUNT];
static powerup_t powerup;
static boss_t boss;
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
static uint32_t next_boss_score;
static uint32_t bosses_defeated;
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

static bool has_active_enemies(void) {
    for (size_t i = 0; i < ENEMY_COUNT; ++i) {
        if (enemies[i].active) {
            return true;
        }
    }
    return false;
}

static void start_boss(void) {
    memset(&boss, 0, sizeof(boss));
    const uint32_t bonus_health = bosses_defeated < 2 ?
                                  bosses_defeated * BOSS_HEALTH_STEP :
                                  BOSS_MAX_HEALTH - BOSS_BASE_HEALTH;
    boss.max_health = (uint8_t)(BOSS_BASE_HEALTH + bonus_health);
    boss.health = boss.max_health;
    boss.lane = (uint8_t)((next_random() >> 16) % LANE_COUNT);
    boss.target_lane = boss.lane;
    boss.x = (float)lane_centers[boss.lane];
    boss.palette =
        boss_palettes[next_random() % (sizeof(boss_palettes) / sizeof(boss_palettes[0]))];
    boss.phase = BOSS_WARNING;
    boss.phase_timer = BOSS_WARNING_SECONDS;
    boss.active = true;
    next_boss_score += BOSS_SCORE_INTERVAL;
}

static void start(void) {
    memset(enemies, 0, sizeof(enemies));
    memset(bullets, 0, sizeof(bullets));
    memset(&powerup, 0, sizeof(powerup));
    memset(&boss, 0, sizeof(boss));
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
    next_boss_score = BOSS_SCORE_INTERVAL;
    bosses_defeated = 0;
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

static void finish_boss(void) {
    boss.phase = BOSS_EXPLODING;
    boss.phase_timer = BOSS_EXPLOSION_SECONDS;
    ++bosses_defeated;
    enemy_spawn_timer = 1.8f;
    current_score += 10;
    if (current_score > best_score) {
        best_score = current_score;
    }
}

static void make_boss_vulnerable(void) {
    boss.phase = BOSS_VULNERABLE;
    boss.phase_timer = BOSS_VULNERABLE_SECONDS;
}

static bool bullet_hits_boss(bullet_t *bullet) {
    if (!boss.active || boss.phase != BOSS_VULNERABLE) {
        return false;
    }

    const float boss_center = boss.x;
    const float boss_left = boss_center - BOSS_WIDTH / 2.0f;
    const float boss_right = boss_center + BOSS_WIDTH / 2.0f;
    if (bullet->x + BULLET_WIDTH <= boss_left || bullet->x >= boss_right ||
        bullet->y >= BOSS_Y + BOSS_HEIGHT ||
        bullet->y + BULLET_HEIGHT <= BOSS_Y) {
        return false;
    }

    bullet->active = false;
    if (boss.health > 0) {
        --boss.health;
    }
    if (boss.health == 0) {
        finish_boss();
    }
    return true;
}

static void update_boss(float delta_seconds) {
    if (!boss.active) {
        return;
    }

    if (boss.phase == BOSS_EXPLODING) {
        boss.phase_timer -= delta_seconds;
        if (boss.phase_timer <= 0) {
            boss.active = false;
        }
    } else if (boss.phase == BOSS_WARNING) {
        boss.phase_timer -= delta_seconds;
        if (boss.phase_timer <= 0) {
            boss.phase = BOSS_ATTACK;
            boss.projectile_y = BOSS_Y + BOSS_HEIGHT;
        }
    } else if (boss.phase == BOSS_ATTACK) {
        boss.projectile_y += BOSS_PROJECTILE_SPEED * delta_seconds;
        const float center_x = (float)lane_centers[boss.lane];
        const float player_left = player_x - PLAYER_WIDTH / 2.0f;
        const float player_right = player_x + PLAYER_WIDTH / 2.0f;
        const bool horizontal_overlap =
            player_right > center_x - BOSS_PROJECTILE_WIDTH / 2.0f &&
            player_left < center_x + BOSS_PROJECTILE_WIDTH / 2.0f;
        const bool vertical_overlap =
            boss.projectile_y + BOSS_PROJECTILE_HEIGHT > PLAYER_Y &&
            boss.projectile_y < PLAYER_Y + PLAYER_HEIGHT;

        if (horizontal_overlap && vertical_overlap) {
            if (shield_active) {
                shield_active = false;
                hit_flash_timer = 0.8f;
                make_boss_vulnerable();
            } else {
                finish_game();
            }
        } else if (boss.projectile_y > SCREEN_HEIGHT) {
            make_boss_vulnerable();
        }
    } else if (boss.phase == BOSS_MOVING) {
        boss.move_elapsed += delta_seconds;
        float progress = boss.move_elapsed / BOSS_MOVE_SECONDS;
        if (progress >= 1.0f) {
            progress = 1.0f;
        }
        const float eased_progress = progress * progress * (3.0f - 2.0f * progress);
        const float target_x = (float)lane_centers[boss.target_lane];
        boss.x = boss.move_start_x + (target_x - boss.move_start_x) * eased_progress;

        if (progress >= 1.0f) {
            boss.lane = boss.target_lane;
            boss.phase = BOSS_WARNING;
            boss.phase_timer = BOSS_WARNING_SECONDS;
        }
    } else {
        boss.phase_timer -= delta_seconds;
        if (boss.phase_timer <= 0) {
            uint8_t next_lane =
                (uint8_t)((next_random() >> 16) % LANE_COUNT);
            if (next_lane == boss.lane) {
                next_lane = (uint8_t)((next_lane + 1u) % LANE_COUNT);
            }
            boss.target_lane = next_lane;
            boss.move_start_x = boss.x;
            boss.move_elapsed = 0;
            boss.phase = BOSS_MOVING;
        }
    }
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

    if (!boss.active) {
        if (current_score >= next_boss_score) {
            if (!has_active_enemies()) {
                start_boss();
            }
        } else {
            enemy_spawn_timer -= delta_seconds;
            if (enemy_spawn_timer <= 0) {
                spawn_enemy();
            }
        }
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
        if (bullet_hits_boss(bullet)) {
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
    update_boss(delta_seconds);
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

static void draw_boss(void) {
    if (!boss.active) {
        return;
    }

    const int center_x = (int)(boss.x + 0.5f);
    const int y = BOSS_Y;
    if (boss.phase == BOSS_EXPLODING) {
        float progress = 1.0f - boss.phase_timer / BOSS_EXPLOSION_SECONDS;
        if (progress < 0) {
            progress = 0;
        } else if (progress > 1) {
            progress = 1;
        }
        const int center_y = y + BOSS_HEIGHT / 2;
        const int radius = 3 + (int)(progress * 12.0f);
        const int shard_offset = 4 + (int)(progress * 12.0f);
        ui_fill_rect(center_x - radius, center_y - 2, radius * 2, 4,
                     boss.palette.dark);
        ui_fill_rect(center_x - 2, center_y - radius, 4, radius * 2,
                     boss.palette.dark);
        ui_fill_rect(center_x - radius / 2, center_y - radius / 2,
                     radius, radius, COLOR_METEOR);
        ui_fill_rect(center_x - radius / 3, center_y - radius / 3,
                     radius * 2 / 3, radius * 2 / 3, COLOR_POWERUP);
        ui_fill_rect(center_x - shard_offset, center_y - shard_offset,
                     3, 3, boss.palette.accent);
        ui_fill_rect(center_x + shard_offset, center_y - shard_offset,
                     3, 3, boss.palette.accent);
        ui_fill_rect(center_x - shard_offset, center_y + shard_offset,
                     3, 3, boss.palette.accent);
        ui_fill_rect(center_x + shard_offset, center_y + shard_offset,
                     3, 3, boss.palette.accent);
        return;
    }

    const uint16_t core_color = boss.phase == BOSS_VULNERABLE ?
                                COLOR_POWERUP :
                                boss.phase == BOSS_ATTACK ?
                                boss.palette.accent : COLOR_SHIP;

    ui_fill_rect(center_x - 7, y + 2, 14, 5, boss.palette.dark);
    ui_fill_rect(center_x - 13, y + 5, 26, 11, boss.palette.dark);
    ui_fill_rect(center_x - 17, y + 8, 34, 7, boss.palette.dark);
    ui_fill_rect(center_x - 10, y + 14, 20, 7, boss.palette.dark);

    ui_fill_rect(center_x - 5, y, 10, 5, boss.palette.body);
    ui_fill_rect(center_x - 10, y + 3, 20, 5, boss.palette.body);
    ui_fill_rect(center_x - 13, y + 6, 26, 8, boss.palette.body);
    ui_fill_rect(center_x - 15, y + 9, 30, 3, boss.palette.body);
    ui_fill_rect(center_x - 8, y + 14, 16, 4, boss.palette.body);

    ui_fill_rect(center_x - 14, y + 1, 3, 5, boss.palette.dark);
    ui_fill_rect(center_x + 11, y + 1, 3, 5, boss.palette.dark);
    ui_fill_rect(center_x - 13, y + 2, 1, 2, boss.palette.accent);
    ui_fill_rect(center_x + 12, y + 2, 1, 2, boss.palette.accent);

    ui_fill_rect(center_x - 10, y + 6, 7, 6, boss.palette.dark);
    ui_fill_rect(center_x + 3, y + 6, 7, 6, boss.palette.dark);
    ui_fill_rect(center_x - 8, y + 7, 4, 4, COLOR_SHIP_LIGHT);
    ui_fill_rect(center_x + 4, y + 7, 4, 4, COLOR_SHIP_LIGHT);
    ui_fill_rect(center_x - 6, y + 8, 2, 3, COLOR_BLACK);
    ui_fill_rect(center_x + 4, y + 8, 2, 3, COLOR_BLACK);

    ui_fill_rect(center_x - 4, y + 12, 8, 6, boss.palette.dark);
    ui_fill_rect(center_x - 2, y + 13, 4, 4, core_color);
    ui_fill_rect(center_x - 8, y + 18, 4, 2, boss.palette.accent);
    ui_fill_rect(center_x + 4, y + 18, 4, 2, boss.palette.accent);

    if (boss.phase == BOSS_MOVING) {
        const int trail_direction = boss.target_lane > boss.lane ? -1 : 1;
        ui_fill_rect(center_x + trail_direction * 18, y + 9, 4, 2,
                     boss.palette.accent);
        ui_fill_rect(center_x + trail_direction * 23, y + 10, 3, 1,
                     boss.palette.dark);
    }

    if (boss.phase == BOSS_WARNING) {
        for (int marker_y = BOSS_Y + BOSS_HEIGHT + 5;
             marker_y < PLAYER_Y - 4; marker_y += 12) {
            ui_fill_rect(center_x - 2, marker_y, 4, 5, COLOR_AMMO_FULL);
        }
        ui_fill_rect(center_x - 12, PLAYER_Y - 3, 24, 2, COLOR_AMMO_FULL);
    } else if (boss.phase == BOSS_ATTACK) {
        const int projectile_y = (int)boss.projectile_y;
        ui_fill_rect(center_x - 5, projectile_y, 10, 8, COLOR_METEOR_DARK);
        ui_fill_rect(center_x - 3, projectile_y + 1, 6, 6, COLOR_METEOR);
        ui_fill_rect(center_x - 1, projectile_y + 2, 2, 4, COLOR_POWERUP);
    }

    ui_draw_text(2, 21, "BOSS", COLOR_ACCENT, 1);
    ui_fill_rect(31, 22, 80, 5, COLOR_ALIEN_DARK);
    const int health_width = 80 * boss.health / boss.max_health;
    if (health_width > 0) {
        ui_fill_rect(31, 22, health_width, 5, COLOR_AMMO_FULL);
    }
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
    draw_boss();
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
