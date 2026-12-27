#include <stddef.h>
#include <string.h>

#include "game.h"

#define RUNNER_X 34
#define RUNNER_WIDTH 21
#define RUNNER_HEIGHT 27
#define GROUND_Y 101
#define OBJECT_CAPACITY 18
#define START_SPEED 50.0f
#define MAX_SPEED 70.0f
#define ANIMAL_SPEED_SCALE 0.72f
#define ANIMAL_WALK_PHASE_FRAMES 16u
#define ANIMAL_SPRITE_WIDTH 20
#define GRAVITY 610.0f
#define JUMP_SPEED -210.0f
#define JUMP_HOLD_SECONDS 0.22f

#define COLOR_SKY_TOP 0x2D7F
#define COLOR_SKY_DARK 0x1D5A
#define COLOR_MOUNTAIN 0x2678
#define COLOR_GROUND_TOP 0xD6BA
#define COLOR_GROUND_SOIL 0x9B74
#define COLOR_PIT 0x0000
#define COLOR_PIT_EDGE 0x4208
#define COLOR_PLATFORM 0x5AEB
#define COLOR_PLATFORM_TOP 0x07E0
#define COLOR_CRAB 0xF800
#define COLOR_CRAB_DARK 0x9000
#define COLOR_CRAB_LIGHT 0xFD20
#define COLOR_FOX 0xFD20
#define COLOR_FOX_DARK 0x7800
#define COLOR_FOX_LIGHT 0xFFDF
#define COLOR_TURTLE 0x07E0
#define COLOR_TURTLE_DARK 0x0320
#define COLOR_TURTLE_SHELL 0x7BE0
#define COLOR_TURTLE_LIGHT 0xAFE5
#define COLOR_TREE_DARK 0x0320
#define COLOR_TREE 0x04A0
#define COLOR_TREE_LIGHT 0x07E0
#define COLOR_TREE_TRUNK 0x79E0
#define COLOR_FLOWER_PINK 0xF81F
#define COLOR_FLOWER_YELLOW 0xFFE0
#define COLOR_FLOWER_WHITE 0xFFFF
#define COLOR_COIN 0xFFE0
#define COLOR_COIN_DARK 0xFD20
#define COLOR_PICO_BODY 0x2116
#define COLOR_PICO_BODY_DARK 0x1082
#define COLOR_PICO_BODY_LIGHT 0x5D9F
#define COLOR_PICO_CAP 0xF800
#define COLOR_PICO_CAP_LIGHT 0xF986
#define COLOR_PICO_FACE 0xFDB6
#define COLOR_PICO_SCARF 0xFFE0
#define COLOR_PICO_BOOTS 0x7800
#define COLOR_PICO_PACK 0xA145
#define COLOR_PICO_PACK_DARK 0x5184

typedef enum {
    OBJECT_CRAB,
    OBJECT_FOX,
    OBJECT_TURTLE,
    OBJECT_PIT,
    OBJECT_PLATFORM,
    OBJECT_RAMP,
    OBJECT_COIN
} object_type_t;

typedef struct {
    float x;
    int y;
    int width;
    int height;
    object_type_t type;
    float defeat_timer;
    bool active;
    bool defeated;
} object_t;

static object_t objects[OBJECT_CAPACITY];
static float pico_y;
static float pico_velocity;
static float jump_hold_elapsed;
static float game_speed;
static float spawn_distance;
static float scenery_scroll;
static uint32_t current_score;
static uint32_t best_score;
static uint32_t coin_count;
static uint32_t random_state = 0x91E10DA5u;
static uint8_t animation_frame;
static bool grounded;
static bool grounded_on_platform;
static bool jump_active;
static bool game_over;

static uint32_t next_random(void) {
    random_state = random_state * 1664525u + 1013904223u;
    return random_state;
}

static bool add_object(object_type_t type, float x, int y, int width, int height) {
    for (size_t i = 0; i < OBJECT_CAPACITY; ++i) {
        if (!objects[i].active) {
            objects[i].x = x;
            objects[i].y = y;
            objects[i].width = width;
            objects[i].height = height;
            objects[i].type = type;
            objects[i].defeat_timer = 0;
            objects[i].active = true;
            objects[i].defeated = false;
            return true;
        }
    }
    return false;
}

static bool add_platform_pattern(float x, int y, int width, int coin_y) {
    if (!add_object(OBJECT_PLATFORM, x, y, width, 7)) {
        return false;
    }
    (void)add_object(OBJECT_COIN, x + 7, coin_y, 7, 8);
    (void)add_object(OBJECT_COIN, x + width / 2.0f - 3, coin_y - 5, 7, 8);
    (void)add_object(OBJECT_COIN, x + width - 14, coin_y, 7, 8);
    return true;
}

static void spawn_pattern(void) {
    const float x = SCREEN_WIDTH + 12.0f;
    const uint32_t pattern = (next_random() >> 24) % 8u;
    bool added = false;

    switch (pattern) {
    case 0:
        added = add_object(OBJECT_CRAB, x, GROUND_Y - 15, 22, 15);
        break;
    case 1:
        added = add_object(OBJECT_PIT, x, GROUND_Y,
                           18 + (int)(next_random() % 8u), 0);
        break;
    case 2:
        added = add_object(OBJECT_CRAB, x, GROUND_Y - 15, 22, 15);
        break;
    case 3:
        added = add_object((next_random() & 1u) != 0 ? OBJECT_FOX : OBJECT_TURTLE,
                           x, GROUND_Y - 15, 18, 15);
        break;
    case 4: {
        const int platform_y = 70 + (int)(next_random() % 13u);
        const int platform_width = 42 + (int)(next_random() % 20u);
        added = add_platform_pattern(x, platform_y, platform_width,
                                     platform_y - 15);
        break;
    }
    case 5: {
        const int platform_y = 57 + (int)(next_random() % 11u);
        const int platform_width = 34 + (int)(next_random() % 15u);
        added = add_platform_pattern(x, platform_y, platform_width,
                                     platform_y - 13);
        break;
    }
    case 6: {
        const int platform_y = 79 + (int)(next_random() % 9u);
        const int platform_width = 52 + (int)(next_random() % 20u);
        added = add_platform_pattern(x, platform_y, platform_width,
                                     platform_y - 16);
        break;
    }
    default:
        added = add_object(OBJECT_RAMP, x, GROUND_Y,
                           80 + (int)(next_random() % 25u),
                           16 + (int)(next_random() % 9u));
        break;
    }

    spawn_distance = added ? 112.0f + (float)(next_random() % 49u) : 32.0f;
}

static void picolino_start(void) {
    memset(objects, 0, sizeof(objects));
    pico_y = GROUND_Y - RUNNER_HEIGHT;
    pico_velocity = 0;
    jump_hold_elapsed = 0;
    game_speed = START_SPEED;
    spawn_distance = 152;
    scenery_scroll = 0;
    current_score = 0;
    coin_count = 0;
    animation_frame = 0;
    grounded = true;
    grounded_on_platform = false;
    jump_active = false;
    game_over = false;
}

static bool pit_overlaps(float left, float right) {
    for (size_t i = 0; i < OBJECT_CAPACITY; ++i) {
        const object_t *object = &objects[i];
        if (object->active && object->type == OBJECT_PIT &&
            right > object->x && left < object->x + object->width) {
            return true;
        }
    }
    return false;
}

static bool over_pit(void) {
    return pit_overlaps(RUNNER_X + 3.0f, RUNNER_X + RUNNER_WIDTH - 3.0f);
}

static const object_t *ramp_at_runner(void) {
    const float runner_center = RUNNER_X + RUNNER_WIDTH / 2.0f;
    for (size_t i = 0; i < OBJECT_CAPACITY; ++i) {
        const object_t *object = &objects[i];
        if (object->active && object->type == OBJECT_RAMP &&
            runner_center >= object->x &&
            runner_center <= object->x + object->width) {
            return object;
        }
    }
    return NULL;
}

static float ramp_surface_y(const object_t *ramp, float x) {
    const float progress = (x - ramp->x) / ramp->width;
    if (progress <= 0 || progress >= 1) {
        return (float)ramp->y;
    }
    const float rise = progress < 0.5f ? progress * 2.0f :
                       (1.0f - progress) * 2.0f;
    return (float)ramp->y - ramp->height * rise;
}

static float ground_level_at(float x) {
    const object_t *ramp = NULL;
    for (size_t i = 0; i < OBJECT_CAPACITY; ++i) {
        const object_t *object = &objects[i];
        if (object->active && object->type == OBJECT_RAMP &&
            x >= object->x && x <= object->x + object->width) {
            ramp = object;
            break;
        }
    }
    return ramp == NULL ? GROUND_Y : ramp_surface_y(ramp, x);
}

static float ground_level_at_runner(void) {
    const float runner_center = RUNNER_X + RUNNER_WIDTH / 2.0f;
    return ground_level_at(runner_center);
}

static float animal_top(const object_t *animal) {
    return animal->y + (animal->type == OBJECT_TURTLE ? 5.0f : 1.0f);
}

static bool overlaps_animal(const object_t *animal) {
    const float runner_left = RUNNER_X + 3.0f;
    const float runner_right = RUNNER_X + RUNNER_WIDTH - 2.0f;
    const float runner_top = pico_y + 2.0f;
    const float runner_bottom = pico_y + RUNNER_HEIGHT - 2.0f;
    return runner_right > animal->x &&
           runner_left < animal->x + animal->width &&
           runner_bottom > animal_top(animal) &&
           runner_top < animal->y + animal->height;
}

static float world_speed_at_runner(void) {
    const object_t *ramp = ramp_at_runner();
    if (ramp == NULL) {
        return game_speed;
    }
    const float runner_center = RUNNER_X + RUNNER_WIDTH / 2.0f;
    const float progress = (runner_center - ramp->x) / ramp->width;
    return game_speed * (progress < 0.5f ? 0.9f : 1.1f);
}

static bool overlaps_runner(const object_t *object) {
    const float runner_left = RUNNER_X + 3.0f;
    const float runner_right = RUNNER_X + RUNNER_WIDTH - 2.0f;
    const float runner_top = pico_y + 2.0f;
    const float runner_bottom = pico_y + RUNNER_HEIGHT - 2.0f;
    return runner_right > object->x &&
           runner_left < object->x + object->width &&
           runner_bottom > object->y &&
           runner_top < object->y + object->height;
}

static bool try_stomp_animal(float previous_bottom, float current_bottom) {
    const float runner_left = RUNNER_X + 3.0f;
    const float runner_right = RUNNER_X + RUNNER_WIDTH - 2.0f;
    for (size_t i = 0; i < OBJECT_CAPACITY; ++i) {
        object_t *animal = &objects[i];
        if (!animal->active || animal->defeated ||
            (animal->type != OBJECT_FOX && animal->type != OBJECT_TURTLE)) {
            continue;
        }
        const float top = animal_top(animal);
        if (runner_right > animal->x &&
            runner_left < animal->x + animal->width &&
            pico_velocity > 0 && previous_bottom <= top &&
            current_bottom >= top) {
            animal->defeated = true;
            animal->defeat_timer = 0.42f;
            pico_y = top - RUNNER_HEIGHT;
            pico_velocity = -175.0f;
            grounded = false;
            grounded_on_platform = false;
            jump_active = false;
            coin_count += 3;
            current_score = coin_count;
            return true;
        }
    }
    return false;
}

static void update(float delta_seconds, game_input_t input) {
    if (game_over) {
        return;
    }

    const bool was_grounded = grounded;
    const bool jump_started = input.pressed && grounded;
    const float previous_bottom = pico_y + RUNNER_HEIGHT;
    if (jump_started) {
        pico_velocity = JUMP_SPEED;
        jump_hold_elapsed = 0;
        jump_active = true;
        grounded = false;
        grounded_on_platform = false;
    }

    const float world_speed = world_speed_at_runner();
    for (size_t i = 0; i < OBJECT_CAPACITY; ++i) {
        object_t *object = &objects[i];
        if (object->active) {
            const bool is_animal = object->type == OBJECT_FOX ||
                                   object->type == OBJECT_TURTLE;
            const float object_speed = is_animal ?
                                       world_speed * ANIMAL_SPEED_SCALE : world_speed;
            object->x -= object_speed * delta_seconds;
            if (object->defeated) {
                object->defeat_timer -= delta_seconds;
                if (object->defeat_timer <= 0) {
                    object->active = false;
                }
            } else if (object->x + object->width < -8.0f) {
                object->active = false;
            }
        }
    }

    bool stayed_grounded = false;
    if (was_grounded && !jump_started) {
        if (grounded_on_platform) {
            const float runner_left = RUNNER_X + 2.0f;
            const float runner_right = RUNNER_X + RUNNER_WIDTH - 2.0f;
            for (size_t i = 0; i < OBJECT_CAPACITY; ++i) {
                const object_t *object = &objects[i];
                const float feet_y = pico_y + RUNNER_HEIGHT;
                if (object->active && object->type == OBJECT_PLATFORM &&
                    feet_y >= object->y - 1.0f && feet_y <= object->y + 1.0f &&
                    runner_right > object->x &&
                    runner_left < object->x + object->width) {
                    pico_y = (float)object->y - RUNNER_HEIGHT;
                    pico_velocity = 0;
                    grounded = true;
                    stayed_grounded = true;
                    break;
                }
            }
            if (!stayed_grounded) {
                grounded_on_platform = false;
            }
        } else if (!over_pit()) {
            pico_y = ground_level_at_runner() - RUNNER_HEIGHT;
            pico_velocity = 0;
            grounded = true;
            stayed_grounded = true;
        }
    }

    if (!stayed_grounded) {
        float gravity = GRAVITY;
        if (jump_active && input.down && pico_velocity < 0 &&
            jump_hold_elapsed < JUMP_HOLD_SECONDS) {
            gravity = 300.0f;
            jump_hold_elapsed += delta_seconds;
            if (jump_hold_elapsed > JUMP_HOLD_SECONDS) {
                jump_hold_elapsed = JUMP_HOLD_SECONDS;
            }
        } else if (jump_active && !input.down) {
            if (jump_hold_elapsed < 0.08f && pico_velocity < -160.0f) {
                pico_velocity = -160.0f;
            }
            jump_active = false;
        }

        pico_velocity += gravity * delta_seconds;
        pico_y += pico_velocity * delta_seconds;
        if (pico_velocity >= 0) {
            jump_active = false;
        }
        grounded = false;
        grounded_on_platform = false;

        const float current_bottom = pico_y + RUNNER_HEIGHT;
        const bool stomped_animal =
            pico_velocity > 0 && try_stomp_animal(previous_bottom, current_bottom);
        if (!stomped_animal) {
            for (size_t i = 0; i < OBJECT_CAPACITY; ++i) {
                const object_t *object = &objects[i];
                const float runner_left = RUNNER_X + 2.0f;
                const float runner_right = RUNNER_X + RUNNER_WIDTH - 2.0f;
                if (object->active && object->type == OBJECT_PLATFORM &&
                    pico_velocity >= 0 && previous_bottom <= object->y &&
                    current_bottom >= object->y && runner_right > object->x &&
                    runner_left < object->x + object->width) {
                    pico_y = (float)object->y - RUNNER_HEIGHT;
                    pico_velocity = 0;
                    grounded = true;
                    grounded_on_platform = true;
                    jump_active = false;
                    break;
                }
            }

            if (!grounded && pico_velocity >= 0 && !over_pit() &&
                pico_y + RUNNER_HEIGHT >= ground_level_at_runner()) {
                pico_y = ground_level_at_runner() - RUNNER_HEIGHT;
                pico_velocity = 0;
                grounded = true;
                grounded_on_platform = false;
                jump_active = false;
            }
        }
    }

    for (size_t i = 0; i < OBJECT_CAPACITY; ++i) {
        object_t *object = &objects[i];
        if (!object->active) {
            continue;
        }
        if (object->type == OBJECT_COIN && overlaps_runner(object)) {
            object->active = false;
            ++coin_count;
            current_score = coin_count;
            continue;
        }
        if (object->defeated) {
            continue;
        }
        if (object->type == OBJECT_CRAB && overlaps_runner(object)) {
            game_over = true;
            break;
        }
        if ((object->type == OBJECT_FOX || object->type == OBJECT_TURTLE) &&
            overlaps_animal(object)) {
            game_over = true;
            break;
        }
    }

    current_score = coin_count;
    if (current_score > best_score) {
        best_score = current_score;
    }
    if (pico_y > SCREEN_HEIGHT || game_over) {
        game_over = true;
        return;
    }

    game_speed += 1.4f * delta_seconds;
    if (game_speed > MAX_SPEED) {
        game_speed = MAX_SPEED;
    }
    scenery_scroll += world_speed * delta_seconds;
    spawn_distance -= world_speed * delta_seconds;
    if (spawn_distance <= 0) {
        spawn_pattern();
    }
    ++animation_frame;
}

static void draw_cloud(int x, int y) {
    ui_fill_rect(x + 5, y, 13, 4, COLOR_TEXT);
    ui_fill_rect(x + 2, y + 3, 21, 4, COLOR_TEXT);
    ui_fill_rect(x, y + 5, 26, 3, COLOR_TEXT);
}

static void draw_mountain(int center_x, int peak_y, int half_width, uint16_t color) {
    for (int y = peak_y; y < GROUND_Y; y += 2) {
        const int width = (y - peak_y) * half_width / (GROUND_Y - peak_y);
        ui_fill_rect(center_x - width, y, width * 2 + 1, 2, color);
    }
}

static void draw_ramp(const object_t *ramp) {
    const int first_x = (int)ramp->x;
    const int last_x = (int)(ramp->x + ramp->width);
    for (int x = first_x; x <= last_x; ++x) {
        const int surface_y = (int)(ramp_surface_y(ramp, x + 0.5f) + 0.5f);
        ui_fill_rect(x, surface_y, 1, SCREEN_HEIGHT - surface_y,
                     COLOR_GROUND_SOIL);
        ui_fill_rect(x, surface_y, 1, 2, COLOR_GROUND);
        if ((x + (int)scenery_scroll) % 18 == 0) {
            ui_fill_rect(x, surface_y + 7, 2, 1, COLOR_GROUND_TOP);
        }
    }
}

static uint32_t scenery_hash(uint32_t value) {
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    value *= 0x846ca68bu;
    return value ^ (value >> 16);
}

static void draw_tree(int x, int height) {
    const int base_y = GROUND_Y;
    const int top_y = base_y - height;
    ui_fill_rect(x + 6, base_y - 10, 4, 10, COLOR_TREE_TRUNK);
    ui_fill_rect(x + 3, top_y + 8, 10, height - 8, COLOR_TREE_DARK);
    ui_fill_rect(x + 1, top_y + 12, 14, 7, COLOR_TREE);
    ui_fill_rect(x + 4, top_y, 8, 11, COLOR_TREE);
    ui_fill_rect(x + 6, top_y + 3, 3, 5, COLOR_TREE_LIGHT);
}

static void draw_flower(int x, int ground_y, unsigned int variant) {
    const uint16_t petals = variant % 3u == 0 ? COLOR_FLOWER_PINK :
                            variant % 3u == 1 ? COLOR_FLOWER_YELLOW :
                            COLOR_FLOWER_WHITE;
    ui_fill_rect(x + 3, ground_y - 5, 1, 5, COLOR_TREE);
    ui_fill_rect(x + 1, ground_y - 3, 2, 1, COLOR_TREE_LIGHT);
    ui_fill_rect(x + 2, ground_y - 8, 3, 3, petals);
    ui_fill_rect(x, ground_y - 6, 3, 3, petals);
    ui_fill_rect(x + 4, ground_y - 6, 3, 3, petals);
    ui_fill_rect(x + 3, ground_y - 5, 1, 1, COLOR_COIN_DARK);
}

static void draw_background(void) {
    ui_clear_screen(COLOR_SKY_TOP);
    ui_fill_rect(121, 31, 12, 12, COLOR_PICO_SCARF);
    ui_fill_rect(124, 26, 6, 3, COLOR_PICO_SCARF);
    ui_fill_rect(124, 45, 6, 3, COLOR_PICO_SCARF);
    ui_fill_rect(115, 34, 4, 5, COLOR_PICO_SCARF);
    ui_fill_rect(135, 34, 4, 5, COLOR_PICO_SCARF);

    const int far_shift = (int)(scenery_scroll * 0.11f) % 80;
    for (int center = 28 - far_shift; center < SCREEN_WIDTH + 40; center += 80) {
        draw_mountain(center, 53, 34, COLOR_SKY_DARK);
    }
    const int near_shift = (int)(scenery_scroll * 0.21f) % 103;
    for (int center = 48 - near_shift; center < SCREEN_WIDTH + 50; center += 103) {
        draw_mountain(center, 72, 47, COLOR_MOUNTAIN);
    }
    draw_cloud(126 - (int)(scenery_scroll * 0.09f) % 175, 27);
    draw_cloud(49 - (int)(scenery_scroll * 0.05f) % 175, 51);

    const float tree_scroll = scenery_scroll * 0.27f;
    const int first_tree_cell = (int)(tree_scroll / 112.0f) - 1;
    const int tree_cell_count = (SCREEN_WIDTH + 112) / 112 + 3;
    for (int cell = first_tree_cell; cell < first_tree_cell + tree_cell_count; ++cell) {
        const uint32_t seed = scenery_hash((uint32_t)cell ^ 0x51ed270bu);
        if ((seed & 0xffu) >= 150u) {
            continue;
        }
        const int offset = (int)((seed >> 8) % 45u) - 22;
        const int x = (int)((float)(cell * 112 + 56 + offset) - tree_scroll);
        if (x >= SCREEN_WIDTH || x + 16 < 0) {
            continue;
        }
        draw_tree(x, (seed & 0x10000u) != 0 ? 21 : 26);
    }

    ui_fill_rect(0, GROUND_Y, SCREEN_WIDTH, SCREEN_HEIGHT - GROUND_Y,
                 COLOR_GROUND_SOIL);
    ui_fill_rect(0, GROUND_Y, SCREEN_WIDTH, 3, COLOR_GROUND);
    const int ground_offset = (int)scenery_scroll % 24;
    for (int x = 4 - ground_offset; x < SCREEN_WIDTH; x += 24) {
        ui_fill_rect(x, GROUND_Y + 7, 5, 1, COLOR_GROUND_TOP);
        ui_fill_rect(x + 11, GROUND_Y + 14, 3, 1, COLOR_MUTED);
    }

    for (size_t i = 0; i < OBJECT_CAPACITY; ++i) {
        const object_t *object = &objects[i];
        if (object->active && object->type == OBJECT_RAMP) {
            draw_ramp(object);
        }
        if (object->active && object->type == OBJECT_PIT) {
            const int x = (int)object->x;
            ui_fill_rect(x, GROUND_Y, object->width, SCREEN_HEIGHT - GROUND_Y,
                         COLOR_PIT);
            ui_fill_rect(x, GROUND_Y, 2, 4, COLOR_PIT_EDGE);
            ui_fill_rect(x + object->width - 2, GROUND_Y, 2, 4, COLOR_PIT_EDGE);
        }
    }

    const int first_flower_cell = (int)(scenery_scroll / 54.0f) - 1;
    const int flower_cell_count = (SCREEN_WIDTH + 54) / 54 + 3;
    for (int cell = first_flower_cell; cell < first_flower_cell + flower_cell_count; ++cell) {
        const uint32_t seed = scenery_hash((uint32_t)cell ^ 0xa2c79b3du);
        if ((seed & 0xffu) >= 153u) {
            continue;
        }
        const int offset = (int)((seed >> 8) % 35u) - 17;
        const int x = (int)((float)(cell * 54 + 27 + offset) - scenery_scroll);
        if (x >= SCREEN_WIDTH || x + 7 < 0) {
            continue;
        }
        const float flower_center = x + 3.0f;
        if (!pit_overlaps(flower_center, flower_center + 1.0f)) {
            draw_flower(x, (int)ground_level_at(flower_center), seed >> 16);
        }
    }
}

static void draw_defeated_animal(const object_t *animal) {
    const int x = (int)animal->x;
    const float elapsed = 0.42f - animal->defeat_timer;
    if (elapsed < 0.17f) {
        const int squash_y = animal->y + animal->height - 4;
        const uint16_t dark = animal->type == OBJECT_FOX ?
                              COLOR_FOX_DARK : COLOR_TURTLE_DARK;
        const uint16_t body = animal->type == OBJECT_FOX ?
                              COLOR_FOX : COLOR_TURTLE_SHELL;
        ui_fill_rect(x + 2, squash_y, animal->width - 4, 4, dark);
        ui_fill_rect(x + 4, squash_y + 1, animal->width - 8, 2, body);
        ui_fill_rect(x + 5, squash_y - 2, 2, 2, COLOR_COIN);
        ui_fill_rect(x + animal->width - 7, squash_y - 2, 2, 2, COLOR_COIN);
    } else {
        const int rise = (int)((elapsed - 0.17f) * 24.0f);
        ui_fill_rect(x + 3, animal->y + 6 - rise, 2, 2, COLOR_COIN);
        ui_fill_rect(x + animal->width / 2, animal->y + 2 - rise,
                     2, 2, COLOR_FLOWER_WHITE);
        ui_fill_rect(x + animal->width - 5, animal->y + 7 - rise,
                     2, 2, COLOR_COIN);
    }
}

static void draw_animal_rect(int x, int y, int offset_x, int width, int height,
                             uint16_t color) {
    ui_fill_rect(x + ANIMAL_SPRITE_WIDTH - offset_x - width, y, width, height,
                 color);
}

static void draw_object(const object_t *object) {
    const int x = (int)object->x;
    switch (object->type) {
    case OBJECT_CRAB:
        ui_fill_rect(x + 4, object->y + 6, 14, 8, COLOR_CRAB_DARK);
        ui_fill_rect(x + 5, object->y + 5, 12, 7, COLOR_CRAB);
        ui_fill_rect(x + 7, object->y + 5, 8, 2, COLOR_CRAB_LIGHT);
        ui_fill_rect(x + 1, object->y + 6, 4, 4, COLOR_CRAB_DARK);
        ui_fill_rect(x, object->y + 4, 3, 3, COLOR_CRAB_LIGHT);
        ui_fill_rect(x + 17, object->y + 6, 4, 4, COLOR_CRAB_DARK);
        ui_fill_rect(x + 19, object->y + 4, 3, 3, COLOR_CRAB_LIGHT);
        ui_fill_rect(x + 8, object->y + 2, 2, 4, COLOR_CRAB_DARK);
        ui_fill_rect(x + 13, object->y + 2, 2, 4, COLOR_CRAB_DARK);
        ui_fill_rect(x + 8, object->y + 1, 2, 2, COLOR_TEXT);
        ui_fill_rect(x + 13, object->y + 1, 2, 2, COLOR_TEXT);
        ui_fill_rect(x + 9, object->y + 2, 1, 1, COLOR_BLACK);
        ui_fill_rect(x + 14, object->y + 2, 1, 1, COLOR_BLACK);
        ui_fill_rect(x + 5, object->y + 12, 3, 3, COLOR_CRAB_DARK);
        ui_fill_rect(x + 9, object->y + 12, 3, 3, COLOR_CRAB_DARK);
        ui_fill_rect(x + 14, object->y + 12, 3, 3, COLOR_CRAB_DARK);
        break;
    case OBJECT_FOX:
        if (object->defeated) {
            draw_defeated_animal(object);
            break;
        }
        {
            const int gait = (animation_frame / ANIMAL_WALK_PHASE_FRAMES) & 1u;
            draw_animal_rect(x, object->y + 7, 3, 12, 6, COLOR_FOX_DARK);
            draw_animal_rect(x, object->y + 7, 4, 10, 5, COLOR_FOX);
            draw_animal_rect(x, object->y + 7 - gait, 1, 5, 5, COLOR_FOX_DARK);
            draw_animal_rect(x, object->y + 6 - gait, 1, 3, 3, COLOR_FOX_LIGHT);
            draw_animal_rect(x, object->y + 3, 11, 7, 7, COLOR_FOX_DARK);
            draw_animal_rect(x, object->y + 4, 12, 5, 5, COLOR_FOX);
            draw_animal_rect(x, object->y + 1, 12, 3, 4, COLOR_FOX_DARK);
            draw_animal_rect(x, object->y + 2, 16, 3, 4, COLOR_FOX_DARK);
            draw_animal_rect(x, object->y + 7, 17, 2, 2, COLOR_FOX_LIGHT);
            draw_animal_rect(x, object->y + 5, 14, 1, 1, COLOR_BLACK);
            draw_animal_rect(x, object->y + 12, gait ? 3 : 5, 4, 3,
                             COLOR_FOX_DARK);
            draw_animal_rect(x, object->y + 12, gait ? 13 : 11, 4, 3,
                             COLOR_FOX_DARK);
        }
        break;
    case OBJECT_TURTLE:
        if (object->defeated) {
            draw_defeated_animal(object);
            break;
        }
        {
            const int gait = (animation_frame / ANIMAL_WALK_PHASE_FRAMES) & 1u;
            draw_animal_rect(x, object->y + 10, gait ? 1 : 3, 3, 3,
                             COLOR_TURTLE_DARK);
            draw_animal_rect(x, object->y + 5, 5, 10, 9, COLOR_TURTLE_DARK);
            draw_animal_rect(x, object->y + 5, 6, 8, 7, COLOR_TURTLE_SHELL);
            draw_animal_rect(x, object->y + 6, 8, 4, 5, COLOR_TURTLE_DARK);
            draw_animal_rect(x, object->y + 7, 9, 2, 3, COLOR_TURTLE_LIGHT);
            draw_animal_rect(x, object->y + 8, 13, 5, 5, COLOR_TURTLE_DARK);
            draw_animal_rect(x, object->y + 9, 14, 4, 3, COLOR_TURTLE);
            draw_animal_rect(x, object->y + 9, 16, 1, 1, COLOR_BLACK);
            draw_animal_rect(x, object->y + 12, gait ? 6 : 4, 4, 3,
                             COLOR_TURTLE_DARK);
            draw_animal_rect(x, object->y + 12, gait ? 11 : 13, 4, 3,
                             COLOR_TURTLE_DARK);
        }
        break;
    case OBJECT_PLATFORM:
        ui_fill_rect(x, object->y, object->width, object->height, COLOR_PLATFORM);
        ui_fill_rect(x, object->y, object->width, 3, COLOR_PLATFORM_TOP);
        for (int tile = x + 5; tile < x + object->width; tile += 12) {
            ui_fill_rect(tile, object->y + 4, 1, object->height - 4,
                         COLOR_PLATFORM_TOP);
        }
        break;
    case OBJECT_COIN:
        ui_fill_rect(x + 1, object->y, object->width - 2, object->height,
                     COLOR_COIN_DARK);
        ui_fill_rect(x, object->y + 2, object->width, object->height - 4,
                     COLOR_COIN);
        ui_fill_rect(x + 2, object->y + 2, 2, object->height - 4,
                     COLOR_PICO_SCARF);
        break;
    case OBJECT_PIT:
    case OBJECT_RAMP:
        break;
    }
}

static void draw_picolino(void) {
    const int x = RUNNER_X;
    const int y = (int)pico_y;

    if (!grounded) {
        const int shadow_width = pico_y < GROUND_Y - RUNNER_HEIGHT - 30 ? 9 : 18;
        ui_fill_rect(x + 10 - shadow_width / 2, GROUND_Y + 3,
                     shadow_width, 2, COLOR_GROUND_SOIL);
    }

    ui_fill_rect(x + 1, y + 11, 7, 10, COLOR_PICO_PACK_DARK);
    ui_fill_rect(x + 2, y + 12, 5, 7, COLOR_PICO_PACK);
    ui_fill_rect(x + 3, y + 14, 3, 1, COLOR_PICO_BODY_LIGHT);

    ui_fill_rect(x + 6, y + 10, 13, 13, COLOR_PICO_BODY_DARK);
    ui_fill_rect(x + 7, y + 11, 11, 11, COLOR_PICO_BODY);
    ui_fill_rect(x + 8, y + 13, 2, 5, COLOR_PICO_BODY_LIGHT);
    ui_fill_rect(x + 12, y + 19, 6, 2, COLOR_PICO_SCARF);
    ui_fill_rect(x + 4, y + 12, 5, 8, COLOR_PICO_BODY_DARK);
    ui_fill_rect(x + 5, y + 13, 3, 5, COLOR_PICO_BODY_LIGHT);
    ui_fill_rect(x + 18, y + 12, 3, 8, COLOR_PICO_BODY_DARK);
    ui_fill_rect(x + 18, y + 14, 2, 4, COLOR_PICO_BODY_LIGHT);

    ui_fill_rect(x + 6, y + 2, 13, 10, COLOR_PICO_BODY_DARK);
    ui_fill_rect(x + 8, y + 4, 10, 7, COLOR_PICO_FACE);
    ui_fill_rect(x + 4, y + 1, 16, 5, COLOR_PICO_BODY_DARK);
    ui_fill_rect(x + 7, y + 1, 11, 3, COLOR_PICO_CAP);
    ui_fill_rect(x + 5, y + 5, 16, 2, COLOR_PICO_CAP_LIGHT);
    ui_fill_rect(x + 13, y + 7, 2, 2, COLOR_TEXT);
    ui_fill_rect(x + 14, y + 7, 1, 2, COLOR_BLACK);
    ui_fill_rect(x + 17, y + 9, 2, 2, COLOR_PICO_FACE);

    ui_fill_rect(x + 7, y + 10, 12, 3, COLOR_PICO_SCARF);
    ui_fill_rect(x + 2, y + 11, 7, 3, COLOR_PICO_SCARF);
    ui_fill_rect(x + 3, y + 13, 4, 2, COLOR_PICO_FACE);

    if (grounded && (animation_frame & 1u) != 0) {
        ui_fill_rect(x + 7, y + 21, 5, 4, COLOR_PICO_BODY_DARK);
        ui_fill_rect(x + 5, y + 24, 7, 3, COLOR_PICO_BOOTS);
        ui_fill_rect(x + 14, y + 21, 5, 3, COLOR_PICO_BODY_DARK);
        ui_fill_rect(x + 15, y + 23, 6, 3, COLOR_PICO_BOOTS);
    } else {
        ui_fill_rect(x + 7, y + 21, 5, 4, COLOR_PICO_BODY_DARK);
        ui_fill_rect(x + 6, y + 24, 6, 3, COLOR_PICO_BOOTS);
        ui_fill_rect(x + 14, y + 21, 5, 4, COLOR_PICO_BODY_DARK);
        ui_fill_rect(x + 14, y + 24, 6, 3, COLOR_PICO_BOOTS);
    }
}

static void draw(void) {
    draw_background();
    for (size_t i = 0; i < OBJECT_CAPACITY; ++i) {
        if (objects[i].active && objects[i].type != OBJECT_PIT &&
            objects[i].type != OBJECT_RAMP) {
            draw_object(&objects[i]);
        }
    }
    draw_picolino();

    ui_fill_rect(0, 0, SCREEN_WIDTH, 18, COLOR_BLACK);
    ui_draw_text(6, 5, "SCORE", COLOR_ACCENT, 1);
    ui_draw_number(42, 5, current_score, COLOR_TEXT);
    ui_fill_rect(76, 6, 6, 6, COLOR_COIN);
    ui_draw_text(91, 5, "BEST", COLOR_ACCENT, 1);
    ui_draw_number(121, 5, best_score, COLOR_TEXT);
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

const game_t picolino_game = {
    .name = "PICOLINO",
    .start = picolino_start,
    .update = update,
    .draw = draw,
    .is_over = is_over,
    .score = score,
    .best_score = high_score
};
