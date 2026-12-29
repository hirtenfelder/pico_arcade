#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "game.h"
#include "hardware/gpio.h"
#include "hardware/regs/io_qspi.h"
#include "hardware/regs/sio.h"
#include "hardware/spi.h"
#include "hardware/structs/ioqspi.h"
#include "hardware/structs/sio.h"
#include "hardware/sync.h"
#include "pico/platform.h"
#include "pico/stdlib.h"

#if !PICO_RP2350
#error "The BOOTSEL button reader in this game requires an RP2350 board."
#endif

#define PIN_SPI_SCK 10
#define PIN_SPI_MOSI 11
#define PIN_LCD_CS 9
#define PIN_LCD_DC 8
#define PIN_LCD_RESET 12
#define PIN_LCD_BACKLIGHT 13
#define FRAME_MS 20
#define SIMULATION_STEP_SECONDS 0.020f
#define GAME_OVER_ANIMATION_SECONDS 0.8f
#define MENU_GAME_COUNT 8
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

enum app_state {
    APP_MENU,
    APP_RUNNING,
    APP_GAME_OVER_ANIMATION,
    APP_GAME_OVER
};

static uint8_t framebuffer[SCREEN_WIDTH * SCREEN_HEIGHT * 2];
static enum app_state app_state = APP_MENU;
static size_t selected_game_index;
static const game_t *const games[MENU_GAME_COUNT] = {
    &picolino_game,
    &stardefender_game,
    &dino_game,
    &skyhopper_game,
    &trafficjam_game,
    &blackjack_game,
    &snake_game,
    &lunarlander_game
};

static inline void lcd_select(void) {
    gpio_put(PIN_LCD_CS, 0);
}

static inline void lcd_deselect(void) {
    gpio_put(PIN_LCD_CS, 1);
}

static void lcd_write_command(uint8_t command) {
    gpio_put(PIN_LCD_DC, 0);
    lcd_select();
    spi_write_blocking(spi1, &command, 1);
    lcd_deselect();
}

static void lcd_write_data(const uint8_t *data, size_t length) {
    gpio_put(PIN_LCD_DC, 1);
    lcd_select();
    spi_write_blocking(spi1, data, length);
    lcd_deselect();
}

static void lcd_command_data(uint8_t command, const uint8_t *data, size_t length) {
    lcd_write_command(command);
    if (length > 0) {
        lcd_write_data(data, length);
    }
}

static void lcd_set_window(void) {
    const uint8_t columns[] = {0, 1, 0, SCREEN_WIDTH};
    const uint8_t rows[] = {0, 2, 0, SCREEN_HEIGHT + 1};
    lcd_command_data(0x2A, columns, sizeof(columns));
    lcd_command_data(0x2B, rows, sizeof(rows));
    lcd_write_command(0x2C);
}

static void display_init(void) {
    spi_init(spi1, 20000000);
    gpio_set_function(PIN_SPI_SCK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_SPI_MOSI, GPIO_FUNC_SPI);

    const uint pins[] = {PIN_LCD_CS, PIN_LCD_DC, PIN_LCD_RESET, PIN_LCD_BACKLIGHT};
    for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i) {
        gpio_init(pins[i]);
        gpio_set_dir(pins[i], GPIO_OUT);
        gpio_put(pins[i], 1);
    }

    gpio_put(PIN_LCD_BACKLIGHT, 1);
    gpio_put(PIN_LCD_RESET, 0);
    sleep_ms(20);
    gpio_put(PIN_LCD_RESET, 1);
    sleep_ms(120);

    lcd_write_command(0x01);
    sleep_ms(150);

    const uint8_t frame_rate[] = {0x01, 0x2C, 0x2D};
    const uint8_t frame_rate3[] = {0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D};
    const uint8_t power1[] = {0xA2, 0x02, 0x84};
    const uint8_t power2[] = {0xC5};
    const uint8_t power3[] = {0x0A, 0x00};
    const uint8_t power4[] = {0x8A, 0x2A};
    const uint8_t power5[] = {0x8A, 0xEE};
    const uint8_t vcom[] = {0x0E};
    const uint8_t madctl[] = {0x70};
    const uint8_t pixel_format[] = {0x05};
    const uint8_t gamma_positive[] = {
        0x0F, 0x1A, 0x0F, 0x18, 0x2F, 0x28, 0x20, 0x22,
        0x1F, 0x1B, 0x23, 0x37, 0x00, 0x07, 0x02, 0x10
    };
    const uint8_t gamma_negative[] = {
        0x0F, 0x1B, 0x0F, 0x17, 0x33, 0x2C, 0x29, 0x2E,
        0x30, 0x30, 0x39, 0x3F, 0x00, 0x07, 0x03, 0x10
    };
    const uint8_t invctr[] = {0x07};
    const uint8_t test_command[] = {0x01};
    const uint8_t ram_power_save[] = {0x00};

    lcd_command_data(0x3A, pixel_format, sizeof(pixel_format));
    lcd_command_data(0x36, madctl, sizeof(madctl));
    lcd_command_data(0xB1, frame_rate, sizeof(frame_rate));
    lcd_command_data(0xB2, frame_rate, sizeof(frame_rate));
    lcd_command_data(0xB3, frame_rate3, sizeof(frame_rate3));
    lcd_command_data(0xB4, invctr, sizeof(invctr));
    lcd_command_data(0xC0, power1, sizeof(power1));
    lcd_command_data(0xC1, power2, sizeof(power2));
    lcd_command_data(0xC2, power3, sizeof(power3));
    lcd_command_data(0xC3, power4, sizeof(power4));
    lcd_command_data(0xC4, power5, sizeof(power5));
    lcd_command_data(0xC5, vcom, sizeof(vcom));
    lcd_command_data(0xE0, gamma_positive, sizeof(gamma_positive));
    lcd_command_data(0xE1, gamma_negative, sizeof(gamma_negative));
    lcd_command_data(0xF0, test_command, sizeof(test_command));
    lcd_command_data(0xF6, ram_power_save, sizeof(ram_power_save));
    lcd_write_command(0x11);
    sleep_ms(120);
    lcd_write_command(0x29);
    sleep_ms(120);
}

static void set_pixel(int x, int y, uint16_t color) {
    if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) {
        return;
    }
    const size_t offset = ((size_t)y * SCREEN_WIDTH + (size_t)x) * 2;
    framebuffer[offset] = (uint8_t)(color >> 8);
    framebuffer[offset + 1] = (uint8_t)color;
}

void ui_fill_rect(int x, int y, int width, int height, uint16_t color) {
    if (width <= 0 || height <= 0) {
        return;
    }
    int x_end = x + width;
    int y_end = y + height;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x_end > SCREEN_WIDTH) x_end = SCREEN_WIDTH;
    if (y_end > SCREEN_HEIGHT) y_end = SCREEN_HEIGHT;

    for (int py = y; py < y_end; ++py) {
        for (int px = x; px < x_end; ++px) {
            set_pixel(px, py, color);
        }
    }
}

void ui_clear_screen(uint16_t color) {
    for (size_t i = 0; i < sizeof(framebuffer); i += 2) {
        framebuffer[i] = (uint8_t)(color >> 8);
        framebuffer[i + 1] = (uint8_t)color;
    }
}

static const uint8_t *glyph_for(char character) {
    static const uint8_t glyphs[][5] = {
        {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00},
        {0x42, 0x61, 0x51, 0x49, 0x46}, {0x21, 0x41, 0x45, 0x4B, 0x31},
        {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39},
        {0x3C, 0x4A, 0x49, 0x49, 0x30}, {0x01, 0x71, 0x09, 0x05, 0x03},
        {0x36, 0x49, 0x49, 0x49, 0x36}, {0x06, 0x49, 0x49, 0x29, 0x1E},
        {0x7E, 0x11, 0x11, 0x11, 0x7E}, {0x7F, 0x49, 0x49, 0x49, 0x36},
        {0x3E, 0x41, 0x41, 0x41, 0x22}, {0x7F, 0x41, 0x41, 0x22, 0x1C},
        {0x7F, 0x49, 0x49, 0x49, 0x41}, {0x7F, 0x09, 0x09, 0x09, 0x01},
        {0x3E, 0x41, 0x49, 0x49, 0x7A}, {0x7F, 0x08, 0x08, 0x08, 0x7F},
        {0x00, 0x41, 0x7F, 0x41, 0x00}, {0x20, 0x40, 0x41, 0x3F, 0x01},
        {0x7F, 0x08, 0x14, 0x22, 0x41}, {0x7F, 0x40, 0x40, 0x40, 0x40},
        {0x7F, 0x02, 0x0C, 0x02, 0x7F}, {0x7F, 0x04, 0x08, 0x10, 0x7F},
        {0x3E, 0x41, 0x41, 0x41, 0x3E}, {0x7F, 0x09, 0x09, 0x09, 0x06},
        {0x3E, 0x41, 0x51, 0x21, 0x5E}, {0x7F, 0x09, 0x19, 0x29, 0x46},
        {0x46, 0x49, 0x49, 0x49, 0x31}, {0x01, 0x01, 0x7F, 0x01, 0x01},
        {0x3F, 0x40, 0x40, 0x40, 0x3F}, {0x1F, 0x20, 0x40, 0x20, 0x1F},
        {0x3F, 0x40, 0x38, 0x40, 0x3F}, {0x63, 0x14, 0x08, 0x14, 0x63},
        {0x07, 0x08, 0x70, 0x08, 0x07}, {0x61, 0x51, 0x49, 0x45, 0x43}
    };

    if (character >= '0' && character <= '9') {
        return glyphs[character - '0'];
    }
    if (character >= 'A' && character <= 'Z') {
        return glyphs[10 + character - 'A'];
    }
    if (character == '/') {
        static const uint8_t slash[] = {0x40, 0x20, 0x10, 0x08, 0x04};
        return slash;
    }
    return NULL;
}

void ui_draw_text(int x, int y, const char *text, uint16_t color, int scale) {
    while (*text != '\0') {
        const uint8_t *glyph = glyph_for(*text++);
        if (glyph != NULL) {
            for (int column = 0; column < 5; ++column) {
                for (int row = 0; row < 7; ++row) {
                    if ((glyph[column] & (1u << row)) != 0) {
                        ui_fill_rect(x + column * scale, y + row * scale,
                                     scale, scale, color);
                    }
                }
            }
        }
        x += 6 * scale;
    }
}

void ui_draw_number(int x, int y, uint32_t value, uint16_t color) {
    char digits[11];
    unsigned count = 0;
    do {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    } while (value != 0 && count < sizeof(digits));

    while (count > 0) {
        const char digit[] = {digits[--count], '\0'};
        ui_draw_text(x, y, digit, color, 1);
        x += 6;
    }
}

static void display_frame(void) {
    lcd_set_window();
    gpio_put(PIN_LCD_DC, 1);
    lcd_select();
    for (int y = 0; y < SCREEN_HEIGHT; ++y) {
        spi_write_blocking(spi1, &framebuffer[(size_t)y * SCREEN_WIDTH * 2],
                           SCREEN_WIDTH * 2);
    }
    lcd_deselect();
}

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

static void draw_menu(void) {
    ui_clear_screen(MENU_BACKGROUND);
    ui_fill_rect(0, 0, SCREEN_WIDTH, 3, COLOR_ACCENT);
    ui_draw_text(14, 5, "PICO ARCADE", MENU_TEXT, 2);
    ui_draw_text(10, 26, "SELECT GAME", MENU_MUTED, 1);
    const char page[] = {(char)('1' + selected_game_index), '/', '8', '\0'};
    ui_draw_text(130, 26, page, COLOR_ACCENT, 1);

    ui_fill_rect(12, 39, 136, 49, COLOR_ACCENT);
    ui_fill_rect(14, 41, 132, 45, MENU_PANEL);
    ui_fill_rect(22, 50, 1, 28, MENU_PANEL_EDGE);
    draw_menu_icon(selected_game_index, 27, 52, 2);
    ui_draw_text(58, 59, games[selected_game_index]->name, MENU_TEXT, 1);

    const int progress_x = 18;
    for (size_t i = 0; i < MENU_GAME_COUNT; ++i) {
        const uint16_t color = i == selected_game_index ? COLOR_ACCENT : MENU_PANEL_EDGE;
        ui_fill_rect(progress_x + (int)i * 16, 95, 12, 3, color);
    }

    ui_draw_text(41, 105, "TAP NEXT GAME", MENU_TEXT, 1);
    ui_draw_text(41, 117, "HOLD TO START", COLOR_ACCENT, 1);
}

static void dim_region(int x, int y, int width, int height) {
    const int x_end = x + width;
    const int y_end = y + height;
    for (int py = y; py < y_end; ++py) {
        for (int px = x; px < x_end; ++px) {
            const size_t offset = ((size_t)py * SCREEN_WIDTH + (size_t)px) * 2;
            const uint16_t color =
                (uint16_t)((uint16_t)framebuffer[offset] << 8) |
                framebuffer[offset + 1];
            const uint16_t red = ((color >> 11) & 0x1Fu) / 2;
            const uint16_t green = ((color >> 5) & 0x3Fu) / 2;
            const uint16_t blue = (color & 0x1Fu) / 2;
            const uint16_t dimmed = (uint16_t)((red << 11) | (green << 5) | blue);
            framebuffer[offset] = (uint8_t)(dimmed >> 8);
            framebuffer[offset + 1] = (uint8_t)dimmed;
        }
    }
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

static void draw_game_over(const game_t *game) {
    game->draw();
    dim_region(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    draw_game_over_panel(game, 31);
}

static void draw_game_over_animation(const game_t *game, float elapsed_seconds) {
    game->draw();
    dim_region(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    const float progress =
        elapsed_seconds / GAME_OVER_ANIMATION_SECONDS;
    const float remaining = 1.0f - progress;
    const float eased_progress = 1.0f - remaining * remaining * remaining;
    const int panel_y = SCREEN_HEIGHT - (SCREEN_HEIGHT - 31) * eased_progress;
    draw_game_over_panel(game, panel_y);
}

static void draw_game_menu_return(void) {
    ui_clear_screen(COLOR_BG);
    ui_draw_text(32, 50, "PICO ARCADE", COLOR_TEXT, 1);
}

static bool __no_inline_not_in_flash_func(bootsel_button_is_pressed)(void) {
    const uint32_t interrupt_state = save_and_disable_interrupts();

    hw_write_masked(&ioqspi_hw->io[1].ctrl,
                    GPIO_OVERRIDE_LOW << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB,
                    IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS);
    for (volatile uint32_t delay = 0; delay < 1000; ++delay) {
    }

    const bool button_line_high =
        (sio_hw->gpio_hi_in & SIO_GPIO_HI_IN_QSPI_CSN_BITS) != 0;
    hw_write_masked(&ioqspi_hw->io[1].ctrl,
                    GPIO_OVERRIDE_NORMAL << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB,
                    IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS);
    restore_interrupts(interrupt_state);

    return !button_line_high;
}

int main(void) {
    stdio_init_all();
    display_init();

    bool previous_button_pressed = false;
    bool button_press_was_long = false;
    bool game_over_wait_for_release = false;
    float game_over_animation_elapsed = 0;
    absolute_time_t next_frame = get_absolute_time();
    absolute_time_t previous_frame = next_frame;
    absolute_time_t button_pressed_since = next_frame;

    while (true) {
        next_frame = delayed_by_ms(next_frame, FRAME_MS);
        sleep_until(next_frame);

        const absolute_time_t now = get_absolute_time();
        float delta_seconds =
            (float)absolute_time_diff_us(previous_frame, now) / 1000000.0f;
        previous_frame = now;
        if (delta_seconds > 0.08f) {
            delta_seconds = 0.08f;
        }

        const bool button_pressed = bootsel_button_is_pressed();
        const bool button_edge = button_pressed && !previous_button_pressed;
        const bool button_released = !button_pressed && previous_button_pressed;
        previous_button_pressed = button_pressed;
        if (button_edge) {
            button_pressed_since = now;
            button_press_was_long = false;
        }
        const bool long_press = button_pressed && !button_press_was_long &&
                                absolute_time_diff_us(button_pressed_since, now) >= 600000;
        if (long_press) {
            button_press_was_long = true;
        }
        const bool tap = button_released && !button_press_was_long;
        const game_input_t input = {
            .pressed = button_edge,
            .down = button_pressed,
            .tap = tap,
            .long_press = long_press
        };

        const game_t *game = games[selected_game_index];
        if (app_state == APP_MENU) {
            if (long_press) {
                game->start();
                app_state = APP_RUNNING;
            } else if (tap) {
                selected_game_index = (selected_game_index + 1) % MENU_GAME_COUNT;
            }
            draw_menu();
        } else if (app_state == APP_RUNNING) {
            int update_steps = (int)(delta_seconds /
                                     SIMULATION_STEP_SECONDS + 0.5f);
            if (update_steps < 1) {
                update_steps = 1;
            } else if (update_steps > 4) {
                update_steps = 4;
            }

            for (int step = 0; step < update_steps; ++step) {
                const game_input_t step_input = step == 0 ? input :
                    (game_input_t){
                        .pressed = false,
                        .down = input.down,
                        .tap = false,
                        .long_press = false
                    };
                game->update(SIMULATION_STEP_SECONDS, step_input);
            }
            if (game->take_menu_request != NULL && game->take_menu_request()) {
                app_state = APP_MENU;
                draw_menu();
            } else if (game->is_over()) {
                app_state = APP_GAME_OVER_ANIMATION;
                game_over_animation_elapsed = 0;
                game_over_wait_for_release = button_pressed;
                draw_game_over_animation(game, game_over_animation_elapsed);
            } else {
                game->draw();
            }
        } else if (app_state == APP_GAME_OVER_ANIMATION) {
            if (button_pressed) {
                game_over_wait_for_release = true;
            } else if (button_released) {
                game_over_wait_for_release = false;
            }
            game_over_animation_elapsed += delta_seconds;
            if (game_over_animation_elapsed >= GAME_OVER_ANIMATION_SECONDS) {
                app_state = APP_GAME_OVER;
                draw_game_over(game);
            } else {
                draw_game_over_animation(game, game_over_animation_elapsed);
            }
        } else {
            if (game_over_wait_for_release) {
                if (!button_pressed) {
                    game_over_wait_for_release = false;
                }
                draw_game_over(game);
            } else if (long_press) {
                app_state = APP_MENU;
                draw_game_menu_return();
            } else if (tap) {
                game->start();
                app_state = APP_RUNNING;
                game->draw();
            } else {
                draw_game_over(game);
            }
        }

        if (button_released) {
            button_press_was_long = false;
        }
        display_frame();
    }
}
