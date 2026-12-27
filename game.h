#ifndef PICO_GAMES_GAME_H
#define PICO_GAMES_GAME_H

#include <stdbool.h>
#include <stdint.h>

#define SCREEN_WIDTH 160
#define SCREEN_HEIGHT 128

#define COLOR_BG 0x0818
#define COLOR_BLACK 0x0000
#define COLOR_SKY 0x2D7F
#define COLOR_GROUND 0x62EC
#define COLOR_DINO 0xF7BE
#define COLOR_DINO_DARK 0x2945
#define COLOR_CACTUS 0x36A6
#define COLOR_GATE 0x0320
#define COLOR_GATE_LIGHT 0x04A0
#define COLOR_BIRD 0xFFE0
#define COLOR_CAR 0xF800
#define COLOR_CAR_GLASS 0x7DFF
#define COLOR_ROAD 0x39C7
#define COLOR_ACCENT 0xF6C5
#define COLOR_TEXT 0xD7BF
#define COLOR_MUTED 0x7B9F

typedef struct {
    bool pressed;
    bool down;
    bool tap;
    bool long_press;
} game_input_t;

typedef struct {
    const char *name;
    void (*start)(void);
    void (*update)(float delta_seconds, game_input_t input);
    void (*draw)(void);
    bool (*is_over)(void);
    bool (*take_menu_request)(void);
    uint32_t (*score)(void);
    uint32_t (*best_score)(void);
} game_t;

extern const game_t dino_game;
extern const game_t skyhopper_game;
extern const game_t trafficjam_game;
extern const game_t blackjack_game;
extern const game_t snake_game;
extern const game_t stardefender_game;
extern const game_t lunarlander_game;
extern const game_t picolino_game;

void ui_clear_screen(uint16_t color);
void ui_fill_rect(int x, int y, int width, int height, uint16_t color);
void ui_draw_text(int x, int y, const char *text, uint16_t color, int scale);
void ui_draw_number(int x, int y, uint32_t value, uint16_t color);

#endif
