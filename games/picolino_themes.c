#include "picolino_themes.h"
#include "game.h"

#include <stddef.h>

#define COLOR_CRAB 0xF800
#define COLOR_CRAB_DARK 0x9000
#define COLOR_CRAB_LIGHT 0xFD20
#define COLOR_ENEMY_BLUE 0x18C7
#define COLOR_ENEMY_WHITE 0xFFFF
#define COLOR_ENEMY_ORANGE 0xFD20
#define COLOR_ENEMY_BROWN 0x8A22
#define COLOR_ENEMY_GREY 0x8410
#define COLOR_ENEMY_RED 0xF800
#define COLOR_FISH 0xF800
#define COLOR_FISH_DARK 0x9000
#define COLOR_FISH_LIGHT 0xFD20
#define COLOR_GECKO 0x07E0
#define COLOR_GECKO_DARK 0x0320
#define COLOR_GECKO_LIGHT 0xAFE5
#define COLOR_GOAT_DARK 0x4100
#define COLOR_GOAT 0x79E0
#define COLOR_GOAT_LIGHT 0xD6BA
#define COLOR_SALAMANDER_DARK 0x7800
#define COLOR_SALAMANDER 0xF800
#define COLOR_SALAMANDER_LIGHT 0xFD20
#define COLOR_SALAMANDER_SPOT 0xFFE0
#define COLOR_THEME_WHITE 0xFFFF
#define COLOR_THEME_SCARF 0xFFE0
#define COLOR_OCEAN_BUBBLE 0xBFFF

/* Test offset: 0 GREEN, 1 DUSK, 2 NIGHT, 3 SNOW,
 * 4 OCEAN, 5 DESERT, 6 ROCKY, 7 LAVA. */
static const uint32_t picolino_test_theme_offset = 0u;

/* Theme of round 1; later rounds continue from it cyclically. */
static uint32_t picolino_start_theme = 0u;

void picolino_set_start_theme(uint32_t theme) {
    picolino_start_theme = theme % PICOLINO_THEME_COUNT;
}

static const scenery_palette_t scenery_palettes[PICOLINO_THEME_COUNT] = {
    {
        .sky = 0x2D7F, .far_mountain = 0x1D5A, .near_mountain = 0x2678,
        .cloud = COLOR_TEXT, .sky_accent = COLOR_THEME_SCARF,
        .ground_surface = COLOR_GROUND, .ground_soil = 0x9B74,
        .ground_top = 0xD6BA, .ground_detail = COLOR_MUTED,
        .platform = 0x4A69, .platform_top = 0x07E0,
        .tree_dark = 0x0320, .tree = 0x04A0, .tree_light = 0x07E0,
        .tree_trunk = 0x79E0,
        .flowers = {0xF81F, 0xFFE0, COLOR_THEME_WHITE}, .lava_crack = 0,
        .crystal_edge = 0x0320, .crystal = 0x07E0,
        .crystal_highlight = 0xAFE5
    },
    {
        .sky = 0x9356, .far_mountain = 0x49AE, .near_mountain = 0x7211,
        .cloud = 0xF5FA, .sky_accent = 0xFFE0,
        .ground_surface = 0x69CC, .ground_soil = 0x416A,
        .ground_top = 0xBB32, .ground_detail = 0x822E,
        .platform = 0x7A0F, .platform_top = 0xFFE0,
        .tree_dark = 0x18C7, .tree = 0x323B, .tree_light = 0x6BB2,
        .tree_trunk = 0x69EA,
        .flowers = {0xF81F, 0xFEA0, 0xF5FA}, .lava_crack = 0,
        .crystal_edge = 0x416A, .crystal = 0xF81F,
        .crystal_highlight = 0xFFE0
    },
    {
        .sky = 0x0885, .far_mountain = 0x08E9, .near_mountain = 0x116C,
        .cloud = 0x8D18, .sky_accent = 0xFFFE,
        .ground_surface = 0x1988, .ground_soil = 0x08C5,
        .ground_top = 0x326C, .ground_detail = 0x5350,
        .platform = 0x19A6, .platform_top = 0x5DDF,
        .tree_dark = 0x08C4, .tree = 0x0A0A, .tree_light = 0x1BB0,
        .tree_trunk = 0x422B,
        .flowers = {0x6F5F, 0xFFE0, COLOR_THEME_WHITE}, .lava_crack = 0,
        .crystal_edge = 0x08C4, .crystal = 0x5DDF,
        .crystal_highlight = 0xFFFE
    },
    {
        .sky = 0x7DDF, .far_mountain = 0xD6FA, .near_mountain = 0xB5F5,
        .cloud = COLOR_THEME_WHITE, .sky_accent = 0xEFFF,
        .ground_surface = COLOR_THEME_WHITE, .ground_soil = 0x9DFF,
        .ground_top = COLOR_THEME_WHITE, .ground_detail = 0x7DDF,
        .platform = 0x5DDF, .platform_top = COLOR_THEME_WHITE,
        .tree_dark = 0x329F, .tree = 0x5DDF, .tree_light = COLOR_THEME_WHITE,
        .tree_trunk = 0x7DDF,
        .flowers = {COLOR_THEME_WHITE, 0xD7BF, 0x7DFF}, .lava_crack = 0,
        .crystal_edge = 0x03B5, .crystal = 0x2DFF,
        .crystal_highlight = COLOR_THEME_WHITE
    },
    {
        .sky = 0x125B, .far_mountain = 0x0A4F, .near_mountain = 0x03B5,
        .cloud = 0x7DFF, .sky_accent = 0x2DFF,
        .ground_surface = 0x07FF, .ground_soil = 0x024A,
        .ground_top = 0x5DFF, .ground_detail = 0x1D9F,
        .platform = 0x0352, .platform_top = 0x5DFF,
        .tree_dark = 0x014A, .tree = 0x02B5, .tree_light = 0x5DFF,
        .tree_trunk = 0x8A22,
        .flowers = {0xF81F, 0xFFE0, COLOR_THEME_WHITE}, .lava_crack = 0,
        .crystal_edge = 0x014A, .crystal = 0x2DFF,
        .crystal_highlight = COLOR_THEME_WHITE
    },
    {
        .sky = 0xF5F0, .far_mountain = 0xBB48, .near_mountain = 0x9267,
        .cloud = 0xFF37, .sky_accent = COLOR_THEME_SCARF,
        .ground_surface = 0xDCEA, .ground_soil = 0xABA8,
        .ground_top = 0xF66F, .ground_detail = 0xC449,
        .platform = 0xC4A7, .platform_top = 0xFFE0,
        .tree_dark = 0x4200, .tree = 0x73E5, .tree_light = 0xBFEA,
        .tree_trunk = 0x9A06,
        .flowers = {0xFFE0, 0xFD20, COLOR_THEME_WHITE}, .lava_crack = 0,
        .crystal_edge = 0x9000, .crystal = 0xFD20,
        .crystal_highlight = 0xFFE0
    },
    {
        .sky = 0x5BB0, .far_mountain = 0x3A6B, .near_mountain = 0x6B8F,
        .cloud = 0xBE19, .sky_accent = 0xD6BA,
        .ground_surface = 0x5ACB, .ground_soil = 0x31C7,
        .ground_top = 0x8C72, .ground_detail = 0x73D0,
        .platform = 0x528A, .platform_top = 0xBDF7,
        .tree_dark = 0x2104, .tree = 0x632C, .tree_light = 0x9CF3,
        .tree_trunk = 0x632C,
        .flowers = {0xCE79, 0xF6C5, COLOR_THEME_WHITE}, .lava_crack = 0,
        .crystal_edge = 0x4200, .crystal = 0xBDF7,
        .crystal_highlight = COLOR_THEME_WHITE
    },
    {
        .sky = 0x3082, .far_mountain = 0x1882, .near_mountain = 0x40A2,
        .cloud = 0x6228, .sky_accent = 0xFD20,
        .ground_surface = 0x58C1, .ground_soil = 0x1841,
        .ground_top = 0xF222, .ground_detail = 0xFC82,
        .platform = 0x9000, .platform_top = 0xF800,
        .tree_dark = 0x1800, .tree = 0x5000, .tree_light = 0xF800,
        .tree_trunk = 0x5800,
        .flowers = {0xFD20, 0xFFE0, 0xF800}, .lava_crack = 0xFD20,
        .crystal_edge = 0x7800, .crystal = 0xFD20,
        .crystal_highlight = 0xFFE0
    }
};

uint32_t picolino_current_theme_index(uint32_t round_number) {
    const uint32_t offset = picolino_start_theme + picolino_test_theme_offset;
    return round_number == 0 ? offset % PICOLINO_THEME_COUNT :
           (round_number - 1u + offset) % PICOLINO_THEME_COUNT;
}

const scenery_palette_t *picolino_theme_scenery(uint32_t theme) {
    return &scenery_palettes[theme % PICOLINO_THEME_COUNT];
}

const scenery_palette_t *picolino_current_scenery(uint32_t round_number) {
    return picolino_theme_scenery(picolino_current_theme_index(round_number));
}

const char *picolino_theme_name_at(uint32_t theme) {
    static const char *const names[PICOLINO_THEME_COUNT] = {
        "GREEN", "DUSK", "NIGHT", "SNOW", "OCEAN", "DESERT", "ROCKY", "LAVA"
    };
    return names[theme % PICOLINO_THEME_COUNT];
}

const char *picolino_theme_name(uint32_t round_number) {
    return picolino_theme_name_at(picolino_current_theme_index(round_number));
}

static void picolino_draw_snow(float scenery_scroll, float snow_fall, int ground_y) {
    static const uint8_t snowflakes[PICOLINO_SNOWFLAKE_COUNT][3] = {
        {7, 12, 7}, {19, 39, 11}, {31, 5, 9}, {44, 58, 13},
        {56, 25, 8}, {68, 72, 12}, {79, 15, 10}, {91, 48, 14},
        {103, 3, 9}, {115, 64, 11}, {128, 31, 13}, {141, 79, 8},
        {153, 21, 12}, {12, 87, 10}, {52, 44, 15}, {86, 91, 9},
        {122, 55, 14}, {148, 7, 11}
    };

    for (size_t i = 0; i < PICOLINO_SNOWFLAKE_COUNT; ++i) {
        const int drift = (int)(scenery_scroll * 0.06f) % SCREEN_WIDTH;
        const int x = ((int)snowflakes[i][0] - drift + SCREEN_WIDTH) % SCREEN_WIDTH;
        const int y = (snowflakes[i][1] +
                       (int)(snow_fall * snowflakes[i][2])) % (ground_y - 2);
        const int size = (i & 1u) == 0 ? 2 : 1;
        ui_fill_rect(x, y, size, size, COLOR_THEME_WHITE);
    }
}

static void picolino_draw_fire_rain(float scenery_scroll, float fire_fall, int ground_y) {
    static const uint8_t embers[PICOLINO_SNOWFLAKE_COUNT][3] = {
        {4, 18, 9}, {17, 3, 13}, {29, 52, 7}, {43, 27, 12},
        {55, 76, 10}, {67, 11, 14}, {80, 44, 8}, {94, 8, 12},
        {106, 63, 9}, {118, 22, 13}, {131, 5, 11}, {143, 69, 8},
        {156, 35, 14}, {10, 83, 10}, {50, 47, 13}, {87, 90, 9},
        {123, 58, 12}, {151, 14, 10}
    };

    for (size_t i = 0; i < PICOLINO_SNOWFLAKE_COUNT; ++i) {
        const int drift = (int)(scenery_scroll * 0.04f) % SCREEN_WIDTH;
        const int x = ((int)embers[i][0] - drift + SCREEN_WIDTH) % SCREEN_WIDTH;
        const int y = (embers[i][1] +
                       (int)(fire_fall * embers[i][2])) % (ground_y - 2);
        const int width = (i & 1u) == 0 ? 2 : 1;
        ui_fill_rect(x, y, width, 3, (i % 3u) == 0 ? COLOR_ENEMY_ORANGE :
                                                   COLOR_ENEMY_RED);
    }
}

static void picolino_draw_ocean_bubbles(float scenery_scroll, float bubble_phase,
                                        int ground_y) {
    static const uint8_t bubbles[PICOLINO_SNOWFLAKE_COUNT][3] = {
        {8, 80, 7}, {22, 47, 9}, {37, 91, 6}, {51, 62, 8},
        {66, 36, 10}, {79, 75, 7}, {94, 52, 9}, {109, 88, 6},
        {123, 42, 8}, {138, 69, 10}, {153, 30, 7}, {15, 25, 9},
        {47, 18, 6}, {87, 15, 8}, {132, 10, 7}, {158, 58, 9},
        {4, 55, 8}, {72, 95, 6}
    };

    for (size_t i = 0; i < PICOLINO_SNOWFLAKE_COUNT; ++i) {
        const int drift = (int)(scenery_scroll * 0.03f) % SCREEN_WIDTH;
        const int x = ((int)bubbles[i][0] - drift + SCREEN_WIDTH) % SCREEN_WIDTH;
        /* Use a faster, clearly visible rise while keeping the game speed
         * completely independent from the scenery animation. */
        int y = bubbles[i][1] - (int)(bubble_phase * bubbles[i][2] * 1.8f);
        y %= ground_y - 2;
        if (y < 0) {
            y += ground_y - 2;
        }
        const int size = (i & 1u) == 0 ? 4 : 3;
        ui_fill_rect(x, y, size, size, COLOR_OCEAN_BUBBLE);
        if (size >= 4) {
            ui_fill_rect(x + 1, y + 1, 1, 1, 0x5DDF);
        }
    }
}

void picolino_draw_background_animation(float scenery_scroll,
                                        float animation_phase,
                                        int ground_y,
                                        uint32_t round_number) {
    switch (picolino_current_theme_index(round_number)) {
    case 3u: // SNOW
        picolino_draw_snow(scenery_scroll, animation_phase, ground_y);
        break;
    case 4u: // OCEAN
        picolino_draw_ocean_bubbles(scenery_scroll, animation_phase, ground_y);
        break;
    case 7u: // LAVA
        picolino_draw_fire_rain(scenery_scroll, animation_phase, ground_y);
        break;
    default:
        break;
    }

}

static uint16_t picolino_darken_color(uint16_t color) {
    const uint16_t red = (color >> 11) & 0x1Fu;
    const uint16_t green = (color >> 5) & 0x3Fu;
    const uint16_t blue = color & 0x1Fu;
    return (uint16_t)(((red >> 1) << 11) | ((green >> 1) << 5) | (blue >> 1));
}

static void picolino_draw_storm_cloud(int x, int y, uint16_t color) {
    ui_fill_rect(x + 5, y, 13, 4, color);
    ui_fill_rect(x + 2, y + 3, 21, 4, color);
    ui_fill_rect(x, y + 5, 26, 3, picolino_darken_color(color));
}

void picolino_draw_special_event_overlay(float special_event_timer,
                                         uint32_t round_number) {
    if (special_event_timer <= 0.0f) {
        return;
    }

    const scenery_palette_t *palette = picolino_current_scenery(round_number);
    const uint32_t theme = picolino_current_theme_index(round_number);
    const float elapsed = PICOLINO_SPECIAL_EVENT_DURATION - special_event_timer;
    const float fade_time = 3.5f;
    float intensity = elapsed / fade_time;
    const float fade_out = special_event_timer / fade_time;
    if (fade_out < intensity) {
        intensity = fade_out;
    }
    if (intensity < 0.0f) {
        intensity = 0.0f;
    } else if (intensity > 1.0f) {
        intensity = 1.0f;
    }
    intensity = intensity * intensity * (3.0f - 2.0f * intensity);
    const int phase = (int)((PICOLINO_SPECIAL_EVENT_DURATION -
                             special_event_timer) * 18.0f);
    static const uint8_t particles[][2] = {
        {4, 9}, {13, 31}, {22, 57}, {31, 82}, {41, 18}, {50, 44},
        {61, 70}, {72, 24}, {84, 91}, {96, 50}, {108, 14}, {119, 75},
        {131, 38}, {143, 101}, {155, 63}, {28, 111}, {68, 8}, {136, 8}
    };

    if (theme == 0u || theme == 3u) {
        /* Rain and blizzard clouds along the top of the playfield. */
        for (size_t i = 0; i < 5u; ++i) {
            const int span = SCREEN_WIDTH + 30;
            const int x = ((int)i * 36 - 10 + phase / 2 + span) % span - 15;
            picolino_draw_storm_cloud(x, 15 + (int)(i % 2u) * 8, palette->cloud);
        }
    }

    const size_t max_particles = sizeof(particles) / sizeof(particles[0]);
    const size_t particle_count = 4u +
                                  (size_t)(intensity * (float)(max_particles - 4u));
    for (size_t i = 0; i < particle_count; ++i) {
        int x = particles[i][0];
        int y = particles[i][1];
        switch (theme) {
        case 0u: // GREEN: rainstorm over the whole playfield
            x = (x - phase / 3 + SCREEN_WIDTH) % SCREEN_WIDTH;
            y = (y + phase * 3) % SCREEN_HEIGHT;
            ui_fill_rect(x, y, 2, 12, 0x18C7);
            ui_fill_rect(x + 2, y + 8, 1, 5, 0x5DDF);
            break;
        case 1u: // DUSK: sandstorm over the whole playfield
        case 5u: // DESERT: sandstorm over the whole playfield
            x = (x - phase * 2 + SCREEN_WIDTH) % SCREEN_WIDTH;
            ui_fill_rect(x, y, 13, 3, palette->ground_detail);
            ui_fill_rect(x + 4, y + 4, 8, 2, palette->ground_top);
            break;
        case 2u: // NIGHT: dark fog patches
            x = (x + phase / 4) % SCREEN_WIDTH;
            ui_fill_rect(x, y, 18, 7, palette->far_mountain);
            ui_fill_rect(x + 4, y - 3, 12, 4, palette->near_mountain);
            break;
        case 3u: // SNOW: blizzard over the whole playfield
            x = (x - phase / 4 + SCREEN_WIDTH) % SCREEN_WIDTH;
            y = (y + phase * 2) % SCREEN_HEIGHT;
            ui_fill_rect(x, y, 2, 11, COLOR_THEME_WHITE);
            ui_fill_rect(x - 2, y + 4, 6, 2, palette->sky_accent);
            break;
        case 4u: // OCEAN: wave spray
            x = (x + phase) % SCREEN_WIDTH;
            y = 42 + (y + phase * 2) % 66;
            ui_fill_rect(x, y, 4, 4, palette->crystal_highlight);
            ui_fill_rect(x + 3, y + 3, 9, 3, palette->sky_accent);
            break;
        case 6u: // ROCKY: dust and falling stones
            y = (y + phase * 2) % SCREEN_HEIGHT;
            ui_fill_rect(x, y, 5, 5, palette->ground_detail);
            ui_fill_rect(x + 2, y - 3, 3, 3, palette->ground_top);
            break;
        default: // LAVA: ash and eruption sparks
            y = (y + phase * 2) % SCREEN_HEIGHT;
            ui_fill_rect(x, y, 3, 10, palette->lava_crack);
            ui_fill_rect(x + 3, y - 3, 3, 5, palette->crystal_highlight);
            break;
        }
    }
}

void picolino_draw_crystal_burst(float burst_timer, uint32_t round_number) {
    if (burst_timer <= 0.0f) {
        return;
    }

    const scenery_palette_t *palette = picolino_current_scenery(round_number);
    const float progress = 1.0f -
                           burst_timer / PICOLINO_CRYSTAL_BURST_DURATION;
    static const int dx[] = {0, 8, 12, 8, 0, -8, -12, -8};
    static const int dy[] = {-12, -8, 0, 8, 12, 8, 0, -8};
    const int radius = 3 + (int)(progress * 18.0f);
    for (size_t i = 0; i < sizeof(dx) / sizeof(dx[0]); ++i) {
        const int x = 80 + dx[i] * radius / 12;
        const int y = 54 + dy[i] * radius / 12;
        ui_fill_rect(x, y, 3, 2, palette->crystal_edge);
        ui_fill_rect(x + 1, y - 2, 1, 6, palette->crystal_highlight);
        ui_fill_rect(x - 1, y, 5, 1, palette->crystal);
    }
}

void picolino_draw_theme_collectible(int x, int y, uint32_t theme,
                                     uint8_t variant) {
    const scenery_palette_t *palette = &scenery_palettes[theme % PICOLINO_THEME_COUNT];
    const uint16_t edge = palette->crystal_edge;
    ui_fill_rect(x + 3, y, 4, 2, edge);
    ui_fill_rect(x + 1, y + 2, 8, 2, edge);
    ui_fill_rect(x, y + 4, 10, 2, palette->crystal);
    ui_fill_rect(x + 2, y + 6, 6, 2, edge);
    ui_fill_rect(x + 3, y + 8, 4, 2, edge);
    ui_fill_rect(x + 3, y + 2, 3, 5, palette->crystal_highlight);
    ui_fill_rect(x + 6, y + 4, 2, 3, palette->crystal);
    if ((variant & 1u) == 0) {
        ui_fill_rect(x + 1, y + 4, 2, 2, palette->crystal_highlight);
    }
}

bool picolino_draw_theme_animal(int x, int y, uint32_t theme,
                                uint32_t animation_frame) {
    if (theme != 4u) { // OCEAN keeps the regular fox in other themes.
        return false;
    }

    const int gait = (animation_frame / 16u) & 1u;
    ui_fill_rect(x + 3, y + 7, 12, 7, COLOR_FISH_DARK);
    ui_fill_rect(x + 5, y + 5, 7, 3, COLOR_FISH);
    ui_fill_rect(x + 4, y + 8, 11, 5, COLOR_FISH);
    ui_fill_rect(x + 14 + gait, y + 6, 5, 8, COLOR_FISH_DARK);
    ui_fill_rect(x + 15 + gait, y + 8, 3, 4, COLOR_FISH_LIGHT);
    ui_fill_rect(x + 3, y + 8, 2, 2, COLOR_ENEMY_WHITE);
    ui_fill_rect(x + 4, y + 8, 1, 1, COLOR_BLACK);
    ui_fill_rect(x + 8, y + 5, 3, 2, COLOR_FISH_LIGHT);
    ui_fill_rect(x + 8, y + 4, 2, 2, COLOR_FISH_DARK);
    ui_fill_rect(x + 9, y + 13 - gait, 4, 3, COLOR_FISH_DARK);
    ui_fill_rect(x + 4, y + 13 - (1 - gait), 3, 3, COLOR_FISH_DARK);
    return true;
}

void picolino_draw_theme_enemy(int x, int y, uint32_t theme) {
    switch (theme) {
    case 0: // GREEN: crab
        ui_fill_rect(x + 4, y + 6, 14, 8, COLOR_CRAB_DARK);
        ui_fill_rect(x + 5, y + 5, 12, 7, COLOR_CRAB);
        ui_fill_rect(x + 7, y + 5, 8, 2, COLOR_CRAB_LIGHT);
        ui_fill_rect(x + 1, y + 6, 4, 4, COLOR_CRAB_DARK);
        ui_fill_rect(x, y + 4, 3, 3, COLOR_CRAB_LIGHT);
        ui_fill_rect(x + 17, y + 6, 4, 4, COLOR_CRAB_DARK);
        ui_fill_rect(x + 19, y + 4, 3, 3, COLOR_CRAB_LIGHT);
        ui_fill_rect(x + 8, y + 2, 2, 4, COLOR_CRAB_DARK);
        ui_fill_rect(x + 13, y + 2, 2, 4, COLOR_CRAB_DARK);
        ui_fill_rect(x + 8, y + 1, 2, 2, COLOR_TEXT);
        ui_fill_rect(x + 13, y + 1, 2, 2, COLOR_TEXT);
        ui_fill_rect(x + 9, y + 2, 1, 1, COLOR_BLACK);
        ui_fill_rect(x + 14, y + 2, 1, 1, COLOR_BLACK);
        ui_fill_rect(x + 5, y + 12, 3, 3, COLOR_CRAB_DARK);
        ui_fill_rect(x + 9, y + 12, 3, 3, COLOR_CRAB_DARK);
        ui_fill_rect(x + 14, y + 12, 3, 3, COLOR_CRAB_DARK);
        break;
    case 1: // DUSK: raccoon
        ui_fill_rect(x + 4, y + 7, 13, 8, COLOR_ENEMY_BROWN);
        ui_fill_rect(x + 7, y + 9, 7, 5, COLOR_ENEMY_GREY);
        ui_fill_rect(x + 5, y + 2, 12, 8, COLOR_ENEMY_GREY);
        ui_fill_rect(x + 6, y + 1, 4, 4, COLOR_ENEMY_GREY);
        ui_fill_rect(x + 13, y + 1, 4, 4, COLOR_ENEMY_GREY);
        ui_fill_rect(x + 7, y + 5, 9, 3, COLOR_ENEMY_BROWN);
        ui_fill_rect(x + 8, y + 5, 2, 2, COLOR_ENEMY_WHITE);
        ui_fill_rect(x + 13, y + 5, 2, 2, COLOR_ENEMY_WHITE);
        ui_fill_rect(x + 9, y + 5, 1, 1, COLOR_BLACK);
        ui_fill_rect(x + 13, y + 5, 1, 1, COLOR_BLACK);
        ui_fill_rect(x + 10, y + 8, 3, 2, COLOR_BLACK);
        ui_fill_rect(x + 16, y + 9, 5, 3, COLOR_ENEMY_BROWN);
        ui_fill_rect(x + 19, y + 7, 3, 3, COLOR_ENEMY_GREY);
        ui_fill_rect(x + 5, y + 14, 3, 2, COLOR_BLACK);
        ui_fill_rect(x + 14, y + 14, 3, 2, COLOR_BLACK);
        break;
    case 2: // NIGHT: owl
        ui_fill_rect(x + 4, y + 4, 14, 11, COLOR_ENEMY_BLUE);
        ui_fill_rect(x + 5, y + 2, 4, 4, COLOR_ENEMY_BLUE);
        ui_fill_rect(x + 13, y + 2, 4, 4, COLOR_ENEMY_BLUE);
        ui_fill_rect(x + 6, y + 6, 5, 5, COLOR_ENEMY_WHITE);
        ui_fill_rect(x + 12, y + 6, 5, 5, COLOR_ENEMY_WHITE);
        ui_fill_rect(x + 8, y + 8, 2, 2, COLOR_BLACK);
        ui_fill_rect(x + 13, y + 8, 2, 2, COLOR_BLACK);
        ui_fill_rect(x + 10, y + 10, 4, 2, COLOR_ENEMY_ORANGE);
        ui_fill_rect(x + 6, y + 14, 3, 2, COLOR_ENEMY_ORANGE);
        ui_fill_rect(x + 14, y + 14, 3, 2, COLOR_ENEMY_ORANGE);
        break;
    case 3: // SNOW: penguin
        ui_fill_rect(x + 5, y + 3, 12, 12, COLOR_ENEMY_BLUE);
        ui_fill_rect(x + 8, y + 6, 7, 8, COLOR_ENEMY_WHITE);
        ui_fill_rect(x + 7, y + 2, 8, 5, COLOR_ENEMY_BLUE);
        ui_fill_rect(x + 9, y + 4, 2, 2, COLOR_ENEMY_WHITE);
        ui_fill_rect(x + 13, y + 4, 2, 2, COLOR_ENEMY_WHITE);
        ui_fill_rect(x + 10, y + 6, 2, 2, COLOR_BLACK);
        ui_fill_rect(x + 13, y + 6, 2, 2, COLOR_BLACK);
        ui_fill_rect(x + 11, y + 8, 3, 2, COLOR_ENEMY_ORANGE);
        ui_fill_rect(x + 5, y + 14, 5, 2, COLOR_ENEMY_ORANGE);
        ui_fill_rect(x + 13, y + 14, 5, 2, COLOR_ENEMY_ORANGE);
        break;
    case 4: // OCEAN: octopus
        ui_fill_rect(x + 5, y + 4, 12, 9, COLOR_ENEMY_BLUE);
        ui_fill_rect(x + 7, y + 2, 8, 5, COLOR_ENEMY_BLUE);
        ui_fill_rect(x + 8, y + 5, 2, 2, COLOR_ENEMY_WHITE);
        ui_fill_rect(x + 13, y + 5, 2, 2, COLOR_ENEMY_WHITE);
        ui_fill_rect(x + 9, y + 5, 1, 1, COLOR_BLACK);
        ui_fill_rect(x + 13, y + 5, 1, 1, COLOR_BLACK);
        ui_fill_rect(x + 3, y + 11, 4, 3, COLOR_ENEMY_BLUE);
        ui_fill_rect(x + 7, y + 12, 3, 4, COLOR_ENEMY_BLUE);
        ui_fill_rect(x + 11, y + 12, 3, 4, COLOR_ENEMY_BLUE);
        ui_fill_rect(x + 15, y + 11, 4, 3, COLOR_ENEMY_BLUE);
        break;
    case 5: { // DESERT: gecko, mirrored around the 22-pixel enemy width
              // so its head faces left toward Picolino
        ui_fill_rect(x + 5, y + 8, 12, 6, COLOR_GECKO_DARK);
        ui_fill_rect(x + 5, y + 7, 10, 5, COLOR_GECKO);
        ui_fill_rect(x + 6, y + 6, 7, 3, COLOR_GECKO_LIGHT);
        ui_fill_rect(x + 1, y + 4, 6, 7, COLOR_GECKO_DARK);
        ui_fill_rect(x + 1, y + 5, 5, 5, COLOR_GECKO);
        ui_fill_rect(x + 1, y + 7, 2, 2, COLOR_GECKO_LIGHT);
        ui_fill_rect(x + 2, y + 5, 2, 2, COLOR_ENEMY_WHITE);
        ui_fill_rect(x + 2, y + 5, 1, 1, COLOR_BLACK);
        ui_fill_rect(x + 15, y + 9, 6, 3, COLOR_GECKO_DARK);
        ui_fill_rect(x + 15, y + 10, 5, 1, COLOR_GECKO_LIGHT);
        ui_fill_rect(x + 13, y + 12, 3, 4, COLOR_GECKO_DARK);
        ui_fill_rect(x + 14, y + 15, 5, 2, COLOR_GECKO_DARK);
        ui_fill_rect(x + 5, y + 12, 3, 4, COLOR_GECKO_DARK);
        ui_fill_rect(x + 2, y + 15, 5, 2, COLOR_GECKO_DARK);
        break;
    }
    case 6: // ROCKY: mountain goat
        ui_fill_rect(x + 4, y + 7, 14, 7, COLOR_GOAT_DARK);
        ui_fill_rect(x + 5, y + 5, 11, 7, COLOR_GOAT);
        ui_fill_rect(x + 6, y + 5, 7, 3, COLOR_GOAT_LIGHT);
        ui_fill_rect(x + 1, y + 4, 6, 8, COLOR_GOAT_DARK);
        ui_fill_rect(x + 1, y + 5, 5, 6, COLOR_GOAT_LIGHT);
        ui_fill_rect(x, y + 8, 3, 3, COLOR_GOAT_LIGHT);
        ui_fill_rect(x + 2, y + 6, 2, 2, COLOR_ENEMY_WHITE);
        ui_fill_rect(x + 2, y + 6, 1, 1, COLOR_BLACK);
        ui_fill_rect(x + 4, y + 2, 3, 4, COLOR_GOAT_DARK);
        ui_fill_rect(x + 4, y, 2, 3, COLOR_GOAT_LIGHT);
        ui_fill_rect(x, y + 1, 3, 4, COLOR_GOAT_DARK);
        ui_fill_rect(x, y, 2, 3, COLOR_GOAT_LIGHT);
        ui_fill_rect(x + 16, y + 6, 5, 3, COLOR_GOAT_DARK);
        ui_fill_rect(x + 19, y + 5, 3, 2, COLOR_GOAT);
        ui_fill_rect(x + 13, y + 13, 3, 4, COLOR_GOAT_DARK);
        ui_fill_rect(x + 5, y + 13, 3, 4, COLOR_GOAT_DARK);
        ui_fill_rect(x + 1, y + 10, 2, 4, COLOR_GOAT_DARK);
        break;
    default: // LAVA: salamander
        ui_fill_rect(x + 4, y + 7, 13, 7, COLOR_SALAMANDER_DARK);
        ui_fill_rect(x + 5, y + 6, 10, 6, COLOR_SALAMANDER);
        ui_fill_rect(x + 6, y + 6, 7, 2, COLOR_SALAMANDER_LIGHT);
        ui_fill_rect(x, y + 4, 7, 9, COLOR_SALAMANDER_DARK);
        ui_fill_rect(x, y + 5, 5, 7, COLOR_SALAMANDER);
        ui_fill_rect(x, y + 8, 3, 3, COLOR_SALAMANDER_LIGHT);
        ui_fill_rect(x + 2, y + 5, 2, 2, COLOR_SALAMANDER_SPOT);
        ui_fill_rect(x + 2, y + 5, 1, 1, COLOR_BLACK);
        ui_fill_rect(x + 15, y + 8, 6, 4, COLOR_SALAMANDER_DARK);
        ui_fill_rect(x + 18, y + 9, 4, 2, COLOR_SALAMANDER);
        ui_fill_rect(x + 13, y + 13, 3, 4, COLOR_SALAMANDER_DARK);
        ui_fill_rect(x + 5, y + 13, 3, 4, COLOR_SALAMANDER_DARK);
        ui_fill_rect(x + 12, y + 8, 2, 2, COLOR_SALAMANDER_SPOT);
        ui_fill_rect(x + 8, y + 10, 2, 2, COLOR_SALAMANDER_LIGHT);
        ui_fill_rect(x + 2, y + 13, 3, 2, COLOR_SALAMANDER_DARK);
        break;
    }
}
