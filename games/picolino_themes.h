#ifndef PICO_GAMES_PICOLINO_THEMES_H
#define PICO_GAMES_PICOLINO_THEMES_H

#include <stdint.h>
#include <stdbool.h>

#define PICOLINO_THEME_COUNT 8u
#define PICOLINO_SNOWFLAKE_COUNT 18u
#define PICOLINO_SPECIAL_EVENT_DURATION 14.0f
#define PICOLINO_CRYSTAL_BURST_DURATION 0.9f

typedef struct {
    uint16_t sky;
    uint16_t far_mountain;
    uint16_t near_mountain;
    uint16_t cloud;
    uint16_t sky_accent;
    uint16_t ground_surface;
    uint16_t ground_soil;
    uint16_t ground_top;
    uint16_t ground_detail;
    uint16_t platform;
    uint16_t platform_top;
    uint16_t tree_dark;
    uint16_t tree;
    uint16_t tree_light;
    uint16_t tree_trunk;
    uint16_t flowers[3];
    uint16_t lava_crack;
    uint16_t crystal_edge;
    uint16_t crystal;
    uint16_t crystal_highlight;
} scenery_palette_t;

const scenery_palette_t *picolino_current_scenery(uint32_t round_number);
uint32_t picolino_current_theme_index(uint32_t round_number);
void picolino_set_start_theme(uint32_t theme);
const scenery_palette_t *picolino_theme_scenery(uint32_t theme);
const char *picolino_theme_name_at(uint32_t theme);
const char *picolino_theme_name(uint32_t round_number);
void picolino_draw_background_animation(float scenery_scroll,
                                        float animation_phase,
                                        int ground_y,
                                        uint32_t round_number);
void picolino_draw_special_event_overlay(float special_event_timer,
                                         uint32_t round_number);
void picolino_draw_crystal_burst(float burst_timer, uint32_t round_number);
void picolino_draw_theme_collectible(int x, int y, uint32_t theme,
                                     uint8_t variant);
bool picolino_draw_theme_animal(int x, int y, uint32_t theme,
                                uint32_t animation_frame);
void picolino_draw_theme_enemy(int x, int y, uint32_t theme);

#endif
