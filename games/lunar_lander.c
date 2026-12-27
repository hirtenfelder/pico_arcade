#include <stddef.h>

#include "game.h"
#include "hardware/timer.h"

#define LANDER_WIDTH 16
#define LANDER_HEIGHT 16
#define LANDER_START_Y 31.0f
#define LANDING_SURFACE_Y 111
#define LANDING_PAD_WIDTH 44
#define FUEL_CAPACITY 12
#define MAX_SAFE_LANDING_SPEED 28.0f
#define MAX_FALL_SPEED 40.0f

#define COLOR_SPACE 0x0000
#define COLOR_STAR 0xBFFF
#define COLOR_STAR_DIM 0x7B9F
#define COLOR_LANDER 0x923C
#define COLOR_LANDER_DARK 0x38AB
#define COLOR_LANDER_LIGHT 0xFFFF
#define COLOR_LANDER_WINDOW 0x7DFF
#define COLOR_LANDER_FLAME 0xFD20
#define COLOR_LANDER_FLAME_CORE 0xFFE0
#define COLOR_LANDING_PAD 0x07E0
#define COLOR_LANDING_PAD_DARK 0x0320
#define COLOR_MOON 0x7BCF
#define COLOR_MOON_DARK 0x4A69
#define COLOR_FUEL 0x07E0
#define COLOR_FUEL_EMPTY 0x7800

typedef struct {
    uint8_t x;
    uint8_t y;
} star_t;

static const star_t stars[] = {
    {8, 4}, {25, 30}, {46, 10}, {68, 47}, {91, 20}, {112, 6},
    {139, 38}, {152, 15}, {18, 61}, {39, 78}, {61, 58}, {84, 87},
    {106, 68}, {130, 82}, {147, 56}, {12, 96}, {73, 24}, {123, 28}
};

static float lander_x;
static float lander_y;
static float vertical_velocity;
static float horizontal_velocity;
static float gravity;
static float engine_burn_timer;
static float landing_pause;
static float star_scroll;
static int landing_pad_x;
static uint8_t fuel;
static uint32_t current_score;
static uint32_t best_score;
static uint32_t random_state = 0x51A7D39Bu;
static bool game_over;

static uint32_t next_random(void) {
    random_state = random_state * 1664525u + 1013904223u;
    return random_state;
}

static void prepare_landing(void) {
    lander_x = 24.0f + (float)(next_random() % 113u);
    lander_y = LANDER_START_Y;
    vertical_velocity = 0;
    horizontal_velocity = (next_random() & 1u) != 0 ? 18.0f : -18.0f;
    gravity = 28.0f + (float)current_score;
    if (gravity > 40.0f) {
        gravity = 40.0f;
    }
    landing_pad_x = 14 + (int)(next_random() %
                               (SCREEN_WIDTH - LANDING_PAD_WIDTH - 28));
    fuel = FUEL_CAPACITY;
    engine_burn_timer = 0;
    landing_pause = 0;
}

static void start(void) {
    random_state ^= time_us_32();
    current_score = 0;
    game_over = false;
    star_scroll = 0;
    prepare_landing();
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
    if (landing_pause > 0) {
        landing_pause -= delta_seconds;
        if (landing_pause <= 0) {
            prepare_landing();
        }
        return;
    }

    if (input.pressed && fuel > 0) {
        vertical_velocity -= 30.0f;
        if (vertical_velocity < -32.0f) {
            vertical_velocity = -32.0f;
        }
        --fuel;
        engine_burn_timer = 0.16f;
    }

    if (engine_burn_timer > 0) {
        engine_burn_timer -= delta_seconds;
        if (engine_burn_timer < 0) {
            engine_burn_timer = 0;
        }
    }

    star_scroll += 5.0f * delta_seconds;
    vertical_velocity += gravity * delta_seconds;
    if (vertical_velocity > MAX_FALL_SPEED) {
        vertical_velocity = MAX_FALL_SPEED;
    }
    lander_y += vertical_velocity * delta_seconds;
    lander_x += horizontal_velocity * delta_seconds;

    if (lander_x < LANDER_WIDTH / 2.0f) {
        lander_x = LANDER_WIDTH / 2.0f;
        horizontal_velocity = -horizontal_velocity;
    } else if (lander_x > SCREEN_WIDTH - LANDER_WIDTH / 2.0f) {
        lander_x = SCREEN_WIDTH - LANDER_WIDTH / 2.0f;
        horizontal_velocity = -horizontal_velocity;
    }

    if (lander_y + LANDER_HEIGHT >= LANDING_SURFACE_Y) {
        lander_y = LANDING_SURFACE_Y - LANDER_HEIGHT;
        const bool over_pad =
            lander_x >= landing_pad_x - LANDER_WIDTH / 2.0f &&
            lander_x <= landing_pad_x + LANDING_PAD_WIDTH + LANDER_WIDTH / 2.0f;
        if (over_pad && vertical_velocity <= MAX_SAFE_LANDING_SPEED) {
            ++current_score;
            if (current_score > best_score) {
                best_score = current_score;
            }
            vertical_velocity = 0;
            horizontal_velocity = 0;
            engine_burn_timer = 0;
            landing_pause = 0.65f;
        } else {
            finish_game();
        }
    }
}

static void draw_stars(void) {
    for (size_t i = 0; i < sizeof(stars) / sizeof(stars[0]); ++i) {
        const int y = 28 + (stars[i].y + (int)star_scroll) % 70;
        const uint16_t color = i % 3 == 0 ? COLOR_STAR : COLOR_STAR_DIM;
        ui_fill_rect(stars[i].x, y, i % 4 == 0 ? 2 : 1,
                     i % 4 == 0 ? 2 : 1, color);
    }
}

static void draw_surface(void) {
    ui_fill_rect(0, LANDING_SURFACE_Y, SCREEN_WIDTH,
                 SCREEN_HEIGHT - LANDING_SURFACE_Y, COLOR_MOON);
    ui_fill_rect(0, LANDING_SURFACE_Y, SCREEN_WIDTH, 2, COLOR_LANDER_LIGHT);
    ui_fill_rect(13, 118, 18, 2, COLOR_MOON_DARK);
    ui_fill_rect(54, 121, 24, 2, COLOR_MOON_DARK);
    ui_fill_rect(111, 117, 15, 2, COLOR_MOON_DARK);

    ui_fill_rect(landing_pad_x - 4, LANDING_SURFACE_Y - 4,
                 LANDING_PAD_WIDTH + 8, 4, COLOR_LANDING_PAD_DARK);
    ui_fill_rect(landing_pad_x, LANDING_SURFACE_Y - 5,
                 LANDING_PAD_WIDTH, 3, COLOR_LANDING_PAD);
    ui_fill_rect(landing_pad_x + 5, LANDING_SURFACE_Y - 7,
                 LANDING_PAD_WIDTH - 10, 2, COLOR_LANDING_PAD);
}

static void draw_lander(void) {
    const int x = (int)lander_x - LANDER_WIDTH / 2;
    const int y = (int)lander_y;

    if (engine_burn_timer > 0) {
        ui_fill_rect(x + 6, y + 13, 4, 4, COLOR_LANDER_FLAME);
        ui_fill_rect(x + 7, y + 14, 2, 3, COLOR_LANDER_FLAME_CORE);
    }

    ui_fill_rect(x + 2, y + 10, 2, 4, COLOR_LANDER_DARK);
    ui_fill_rect(x + 12, y + 10, 2, 4, COLOR_LANDER_DARK);
    ui_fill_rect(x, y + 13, 5, 1, COLOR_LANDER_LIGHT);
    ui_fill_rect(x + 11, y + 13, 5, 1, COLOR_LANDER_LIGHT);
    ui_fill_rect(x + 4, y + 5, 8, 7, COLOR_LANDER_DARK);
    ui_fill_rect(x + 5, y + 4, 6, 8, COLOR_LANDER);
    ui_fill_rect(x + 6, y + 1, 4, 4, COLOR_LANDER_DARK);
    ui_fill_rect(x + 7, y + 2, 2, 2, COLOR_LANDER_WINDOW);
    ui_fill_rect(x + 5, y + 7, 6, 2, COLOR_LANDER_LIGHT);
    ui_fill_rect(x + 7, y + 10, 2, 3, COLOR_LANDER_DARK);
}

static void draw(void) {
    ui_clear_screen(COLOR_SPACE);
    draw_stars();
    draw_surface();
    draw_lander();

    ui_fill_rect(0, 0, SCREEN_WIDTH, 27, COLOR_BLACK);
    ui_draw_text(6, 5, "SCORE", COLOR_ACCENT, 1);
    ui_draw_number(42, 5, current_score, COLOR_TEXT);
    ui_draw_text(93, 5, "BEST", COLOR_ACCENT, 1);
    ui_draw_number(122, 5, best_score, COLOR_TEXT);
    ui_draw_text(6, 19, "FUEL", COLOR_ACCENT, 1);
    ui_fill_rect(36, 20, 86, 5, COLOR_FUEL_EMPTY);
    const int fuel_width = 86 * fuel / FUEL_CAPACITY;
    if (fuel_width > 0) {
        ui_fill_rect(36, 20, fuel_width, 5, COLOR_FUEL);
    }
    if (lander_y > LANDING_SURFACE_Y - LANDER_HEIGHT - 44 &&
        vertical_velocity > 14.0f) {
        ui_draw_text(126, 19, "BRAKE", COLOR_CAR, 1);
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

const game_t lunarlander_game = {
    .name = "LUNAR LANDER",
    .start = start,
    .update = update,
    .draw = draw,
    .is_over = is_over,
    .score = score,
    .best_score = high_score
};
