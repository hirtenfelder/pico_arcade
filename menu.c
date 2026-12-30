#include <stddef.h>
#include <stdint.h>

#include "game.h"
#include "menu.h"
#include "display.h"

#define MENU_BACKGROUND 0x2104
#define MENU_PANEL 0x39A7
#define MENU_PANEL_EDGE 0x5AEB
#define MENU_TEXT 0xFFDF
#define MENU_MUTED 0xB596
#define MENU_ICON_DINO_BELLY 0xD69A
#define MENU_ICON_BIRD_BELLY 0xF986
#define MENU_ICON_CAR_SHADE 0x7800
#define MENU_ICON_ENGINE 0xFD20
#define MENU_ICON_CARD_EDGE 0x18E3
#define MENU_ICON_CARD_BACK 0x2D7F
#define MENU_ICON_SNAKE_HEAD 0xAFE5
#define MENU_ICON_SNAKE_BODY 0x07E0
#define MENU_ICON_SNAKE_SHADE 0x05A0
#define MENU_ICON_SHIP 0x07FF
#define MENU_ICON_SHIP_DARK 0x021F
#define MENU_ICON_SHIP_LIGHT 0xDFFF
#define MENU_ICON_LANDER 0x923C
#define MENU_ICON_LANDER_DARK 0x38AB
#define MENU_ICON_LANDER_LIGHT 0xFFFF
#define MENU_ICON_PICOLINO_BODY 0x2116
#define MENU_ICON_PICOLINO_DARK 0x1082
#define MENU_ICON_PICOLINO_FACE 0xFDB6
#define MENU_ICON_PICOLINO_BOOT 0x7800
#define MENU_ICON_PICOLINO_CAP 0xF800
#define MENU_ICON_PICOLINO_PACK 0xA145
#define MENU_ICON_PICOLINO_SCARF 0xFFE0

static void draw_menu_icon_rect(int origin_x, int origin_y, int x, int y,
                                int width, int height, int scale, uint16_t color) {
    ui_fill_rect(origin_x + x * scale, origin_y + y * scale,
                 width * scale, height * scale, color);
}

static void draw_menu_icon(size_t game_index, int x, int y, int scale) {
    if (game_index == 0) {
        draw_menu_icon_rect(x, y, 4, 3, 5, 6, scale, MENU_ICON_PICOLINO_DARK);
        draw_menu_icon_rect(x, y, 5, 4, 4, 4, scale, MENU_ICON_PICOLINO_FACE);
        draw_menu_icon_rect(x, y, 4, 2, 6, 2, scale, MENU_ICON_PICOLINO_DARK);
        draw_menu_icon_rect(x, y, 5, 2, 4, 1, scale, MENU_ICON_PICOLINO_CAP);
        draw_menu_icon_rect(x, y, 6, 5, 1, 1, scale, COLOR_BLACK);
        draw_menu_icon_rect(x, y, 1, 8, 3, 2, scale, MENU_ICON_PICOLINO_PACK);
        draw_menu_icon_rect(x, y, 3, 8, 7, 2, scale, MENU_ICON_PICOLINO_BODY);
        draw_menu_icon_rect(x, y, 2, 8, 3, 1, scale, MENU_ICON_PICOLINO_BODY);
        draw_menu_icon_rect(x, y, 4, 8, 5, 1, scale, MENU_ICON_PICOLINO_SCARF);
        draw_menu_icon_rect(x, y, 4, 10, 2, 1, scale, MENU_ICON_PICOLINO_DARK);
        draw_menu_icon_rect(x, y, 8, 10, 2, 1, scale, MENU_ICON_PICOLINO_DARK);
        draw_menu_icon_rect(x, y, 3, 11, 3, 1, scale, MENU_ICON_PICOLINO_BOOT);
        draw_menu_icon_rect(x, y, 8, 11, 3, 1, scale, MENU_ICON_PICOLINO_BOOT);
    } else if (game_index == 2) {
        draw_menu_icon_rect(x, y, 0, 5, 3, 2, scale, COLOR_DINO_DARK);
        draw_menu_icon_rect(x, y, 2, 4, 7, 5, scale, COLOR_DINO_DARK);
        draw_menu_icon_rect(x, y, 6, 2, 4, 4, scale, COLOR_DINO_DARK);
        draw_menu_icon_rect(x, y, 9, 3, 3, 3, scale, COLOR_DINO_DARK);
        draw_menu_icon_rect(x, y, 3, 8, 2, 3, scale, COLOR_DINO_DARK);
        draw_menu_icon_rect(x, y, 7, 8, 2, 3, scale, COLOR_DINO_DARK);
        draw_menu_icon_rect(x, y, 2, 5, 6, 3, scale, COLOR_DINO);
        draw_menu_icon_rect(x, y, 7, 3, 2, 3, scale, COLOR_DINO);
        draw_menu_icon_rect(x, y, 9, 4, 2, 1, scale, COLOR_DINO);
        draw_menu_icon_rect(x, y, 4, 7, 4, 1, scale, MENU_ICON_DINO_BELLY);
        draw_menu_icon_rect(x, y, 9, 3, 1, 1, scale, COLOR_BLACK);
    } else if (game_index == 3) {
        draw_menu_icon_rect(x, y, 1, 5, 6, 4, scale, COLOR_DINO_DARK);
        draw_menu_icon_rect(x, y, 6, 2, 4, 5, scale, COLOR_DINO_DARK);
        draw_menu_icon_rect(x, y, 0, 6, 2, 2, scale, COLOR_DINO_DARK);
        draw_menu_icon_rect(x, y, 3, 6, 5, 2, scale, COLOR_CAR);
        draw_menu_icon_rect(x, y, 7, 3, 3, 3, scale, COLOR_CAR);
        draw_menu_icon_rect(x, y, 2, 7, 3, 2, scale, MENU_ICON_BIRD_BELLY);
        draw_menu_icon_rect(x, y, 4, 4, 4, 2, scale, COLOR_ACCENT);
        draw_menu_icon_rect(x, y, 10, 4, 2, 2, scale, COLOR_BIRD);
        draw_menu_icon_rect(x, y, 8, 3, 1, 1, scale, COLOR_BLACK);
        draw_menu_icon_rect(x, y, 4, 10, 2, 1, scale, COLOR_ACCENT);
        draw_menu_icon_rect(x, y, 7, 10, 2, 1, scale, COLOR_ACCENT);
    } else if (game_index == 4) {
        draw_menu_icon_rect(x, y, 3, 0, 6, 12, scale, MENU_ICON_CAR_SHADE);
        draw_menu_icon_rect(x, y, 2, 3, 8, 7, scale, MENU_ICON_CAR_SHADE);
        draw_menu_icon_rect(x, y, 4, 1, 4, 10, scale, COLOR_CAR);
        draw_menu_icon_rect(x, y, 3, 4, 6, 4, scale, COLOR_CAR);
        draw_menu_icon_rect(x, y, 4, 3, 4, 2, scale, COLOR_CAR_GLASS);
        draw_menu_icon_rect(x, y, 4, 6, 4, 2, scale, COLOR_CAR_GLASS);
        draw_menu_icon_rect(x, y, 4, 0, 1, 1, scale, COLOR_BIRD);
        draw_menu_icon_rect(x, y, 7, 0, 1, 1, scale, COLOR_BIRD);
        draw_menu_icon_rect(x, y, 4, 10, 1, 1, scale, MENU_ICON_ENGINE);
        draw_menu_icon_rect(x, y, 7, 10, 1, 1, scale, MENU_ICON_ENGINE);
    } else if (game_index == 5) {
        draw_menu_icon_rect(x, y, 0, 2, 7, 10, scale, MENU_ICON_CARD_EDGE);
        draw_menu_icon_rect(x, y, 1, 3, 5, 8, scale, MENU_ICON_CARD_BACK);
        draw_menu_icon_rect(x, y, 3, 0, 8, 11, scale, MENU_ICON_CARD_EDGE);
        draw_menu_icon_rect(x, y, 4, 1, 6, 9, scale, COLOR_TEXT);
        draw_menu_icon_rect(x, y, 5, 2, 1, 2, scale, COLOR_CAR);
        draw_menu_icon_rect(x, y, 4, 3, 3, 1, scale, COLOR_CAR);
        draw_menu_icon_rect(x, y, 5, 4, 1, 2, scale, COLOR_CAR);
        draw_menu_icon_rect(x, y, 8, 7, 1, 1, scale, COLOR_ACCENT);
    } else if (game_index == 6) {
        draw_menu_icon_rect(x, y, 0, 7, 3, 3, scale, MENU_ICON_SNAKE_SHADE);
        draw_menu_icon_rect(x, y, 3, 7, 3, 3, scale, MENU_ICON_SNAKE_BODY);
        draw_menu_icon_rect(x, y, 3, 4, 3, 3, scale, MENU_ICON_SNAKE_SHADE);
        draw_menu_icon_rect(x, y, 3, 4, 2, 2, scale, MENU_ICON_SNAKE_BODY);
        draw_menu_icon_rect(x, y, 6, 2, 4, 4, scale, MENU_ICON_SNAKE_SHADE);
        draw_menu_icon_rect(x, y, 6, 2, 3, 3, scale, MENU_ICON_SNAKE_HEAD);
        draw_menu_icon_rect(x, y, 9, 3, 1, 1, scale, COLOR_BLACK);
        draw_menu_icon_rect(x, y, 9, 5, 1, 1, scale, COLOR_BLACK);
    } else if (game_index == 1) {
        draw_menu_icon_rect(x, y, 0, 8, 2, 2, scale, COLOR_ACCENT);
        draw_menu_icon_rect(x, y, 10, 2, 2, 2, scale, COLOR_ACCENT);
        draw_menu_icon_rect(x, y, 4, 10, 2, 2, scale, MENU_ICON_ENGINE);
        draw_menu_icon_rect(x, y, 7, 10, 2, 2, scale, MENU_ICON_ENGINE);
        draw_menu_icon_rect(x, y, 4, 0, 4, 9, scale, MENU_ICON_SHIP_DARK);
        draw_menu_icon_rect(x, y, 2, 5, 8, 5, scale, MENU_ICON_SHIP_DARK);
        draw_menu_icon_rect(x, y, 0, 7, 4, 3, scale, MENU_ICON_SHIP_DARK);
        draw_menu_icon_rect(x, y, 8, 7, 4, 3, scale, MENU_ICON_SHIP_DARK);
        draw_menu_icon_rect(x, y, 5, 1, 2, 7, scale, MENU_ICON_SHIP);
        draw_menu_icon_rect(x, y, 4, 4, 4, 4, scale, MENU_ICON_SHIP);
        draw_menu_icon_rect(x, y, 1, 8, 3, 2, scale, MENU_ICON_SHIP);
        draw_menu_icon_rect(x, y, 8, 8, 3, 2, scale, MENU_ICON_SHIP);
        draw_menu_icon_rect(x, y, 5, 3, 2, 3, scale, MENU_ICON_SHIP_LIGHT);
    } else if (game_index == 7) {
        draw_menu_icon_rect(x, y, 0, 10, 12, 2, scale, COLOR_MUTED);
        draw_menu_icon_rect(x, y, 2, 9, 8, 1, scale, COLOR_ACCENT);
        draw_menu_icon_rect(x, y, 3, 7, 2, 3, scale, MENU_ICON_LANDER_DARK);
        draw_menu_icon_rect(x, y, 8, 7, 2, 3, scale, MENU_ICON_LANDER_DARK);
        draw_menu_icon_rect(x, y, 2, 9, 4, 1, scale, MENU_ICON_LANDER_LIGHT);
        draw_menu_icon_rect(x, y, 7, 9, 4, 1, scale, MENU_ICON_LANDER_LIGHT);
        draw_menu_icon_rect(x, y, 4, 3, 5, 5, scale, MENU_ICON_LANDER_DARK);
        draw_menu_icon_rect(x, y, 5, 4, 3, 4, scale, MENU_ICON_LANDER);
        draw_menu_icon_rect(x, y, 5, 1, 3, 3, scale, MENU_ICON_LANDER_DARK);
        draw_menu_icon_rect(x, y, 6, 2, 1, 1, scale, COLOR_CAR_GLASS);
        draw_menu_icon_rect(x, y, 5, 8, 3, 2, scale, MENU_ICON_ENGINE);
    }
}

void menu_draw(size_t selected_game_index, const game_t *const *games,
               size_t game_count) {
    ui_clear_screen(MENU_BACKGROUND);
    ui_fill_rect(0, 0, SCREEN_WIDTH, 3, COLOR_ACCENT);
    ui_draw_text(14, 5, "PICO ARCADE", MENU_TEXT, 2);
    ui_draw_text(10, 26, "SELECT GAME", MENU_MUTED, 1);
    const char page[] = {(char)('1' + selected_game_index), '/',
                         (char)('0' + game_count), '\0'};
    ui_draw_text(130, 26, page, COLOR_ACCENT, 1);

    ui_fill_rect(12, 39, 136, 49, COLOR_ACCENT);
    ui_fill_rect(14, 41, 132, 45, MENU_PANEL);
    ui_fill_rect(22, 50, 1, 28, MENU_PANEL_EDGE);
    draw_menu_icon(selected_game_index, 27, 52, 2);
    ui_draw_text(58, 59, games[selected_game_index]->name, MENU_TEXT, 1);

    const int progress_x = 18;
    for (size_t i = 0; i < game_count; ++i) {
        const uint16_t color = i == selected_game_index ? COLOR_ACCENT : MENU_PANEL_EDGE;
        ui_fill_rect(progress_x + (int)i * 16, 95, 12, 3, color);
    }

    ui_draw_text(41, 105, "TAP NEXT GAME", MENU_TEXT, 1);
    ui_draw_text(41, 117, "HOLD TO START", COLOR_ACCENT, 1);
}

static void draw_game_over_panel(const game_t *game, int y) {
    ui_fill_rect(21, y + 3, 124, 90, COLOR_BLACK);
    ui_fill_rect(18, y, 124, 90, MENU_PANEL);
    ui_fill_rect(18, y, 124, 2, COLOR_ACCENT);
    ui_draw_text(53, y + 10, "GAME OVER", COLOR_ACCENT, 1);
    ui_draw_text(38, y + 28, "SCORE", COLOR_MUTED, 1);
    ui_draw_number(78, y + 28, game->score(), COLOR_TEXT);
    ui_draw_text(38, y + 41, "BEST", COLOR_MUTED, 1);
    ui_draw_number(68, y + 41, game->best_score(), COLOR_TEXT);
    ui_draw_text(44, y + 60, "TAP TO RETRY", COLOR_TEXT, 1);
    ui_draw_text(41, y + 74, "HOLD FOR MENU", COLOR_MUTED, 1);
    ui_fill_rect(18, y + 88, 124, 2, COLOR_ACCENT);
}

void menu_draw_game_over(const game_t *game) {
    game->draw();
    display_dim_region(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    draw_game_over_panel(game, 31);
}

void menu_draw_game_over_animation(const game_t *game, float elapsed_seconds) {
    game->draw();
    display_dim_region(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    const float progress =
        elapsed_seconds / MENU_GAME_OVER_ANIMATION_SECONDS;
    const float remaining = 1.0f - progress;
    const float eased_progress = 1.0f - remaining * remaining * remaining;
    const int panel_y = SCREEN_HEIGHT - (SCREEN_HEIGHT - 31) * eased_progress;
    draw_game_over_panel(game, panel_y);
}

void menu_draw_return(void) {
    ui_clear_screen(COLOR_BG);
    ui_draw_text(32, 50, "PICO ARCADE", COLOR_TEXT, 1);
}
