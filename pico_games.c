#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "game.h"
#include "display.h"
#include "menu.h"
#include "hardware/regs/io_qspi.h"
#include "hardware/regs/sio.h"
#include "hardware/structs/ioqspi.h"
#include "hardware/structs/sio.h"
#include "hardware/sync.h"
#include "pico/platform.h"
#include "pico/stdlib.h"

#if !PICO_RP2350
#error "The BOOTSEL button reader in this game requires an RP2350 board."
#endif

#define FRAME_MS 20
#define SIMULATION_STEP_SECONDS 0.020f
#define MENU_GAME_COUNT 8

enum app_state {
    APP_MENU,
    APP_RUNNING,
    APP_GAME_OVER_ANIMATION,
    APP_GAME_OVER
};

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
            menu_draw(selected_game_index, games, MENU_GAME_COUNT);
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
                menu_draw(selected_game_index, games, MENU_GAME_COUNT);
            } else if (game->is_over()) {
                app_state = APP_GAME_OVER_ANIMATION;
                game_over_animation_elapsed = 0;
                game_over_wait_for_release = button_pressed;
                menu_draw_game_over_animation(game, game_over_animation_elapsed);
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
            if (game_over_animation_elapsed >= MENU_GAME_OVER_ANIMATION_SECONDS) {
                app_state = APP_GAME_OVER;
                menu_draw_game_over(game);
            } else {
                menu_draw_game_over_animation(game, game_over_animation_elapsed);
            }
        } else {
            if (game_over_wait_for_release) {
                if (!button_pressed) {
                    game_over_wait_for_release = false;
                }
                menu_draw_game_over(game);
            } else if (long_press) {
                app_state = APP_MENU;
                menu_draw_return();
            } else if (tap) {
                game->start();
                app_state = APP_RUNNING;
                game->draw();
            } else {
                menu_draw_game_over(game);
            }
        }

        if (button_released) {
            button_press_was_long = false;
        }
        display_frame();
    }
}
