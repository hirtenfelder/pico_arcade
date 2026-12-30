#include <stddef.h>
#include <stdint.h>

#include "game.h"
#include "display.h"
#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"

#define PIN_SPI_SCK 10
#define PIN_SPI_MOSI 11
#define PIN_LCD_CS 9
#define PIN_LCD_DC 8
#define PIN_LCD_RESET 12
#define PIN_LCD_BACKLIGHT 13

static uint8_t framebuffer[SCREEN_WIDTH * SCREEN_HEIGHT * 2];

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

void display_init(void) {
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

void display_frame(void) {
    lcd_set_window();
    gpio_put(PIN_LCD_DC, 1);
    lcd_select();
    for (int y = 0; y < SCREEN_HEIGHT; ++y) {
        spi_write_blocking(spi1, &framebuffer[(size_t)y * SCREEN_WIDTH * 2],
                           SCREEN_WIDTH * 2);
    }
    lcd_deselect();
}

void display_dim_region(int x, int y, int width, int height) {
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
