# Project Notes for Agents

## Hardware and display

- Target: Raspberry Pi Pico 2 (RP2350) with the Waveshare Pico-LCD-1.8 using
  an ST7735S controller.
- The game uses a landscape framebuffer of 160x128 RGB565 pixels.
- Wiring: SPI1 SCK GP10, MOSI GP11, LCD CS GP9, DC GP8, reset GP12, backlight
  GP13.
- BOOTSEL is read through the RP2350 QSPI chip-select line. Keep the existing
  flash-safe reader in `pico_games.c`; do not use the QSPI pins for other
  hardware.
- **Preserve the empirically tested LCD window in `lcd_set_window()` in
  `display.c`:**
  columns 1..160 and rows 2..129, with 128 rows transmitted in 320-byte
  scanlines. This specific row offset fixed a persistent one- or two-line
  artifact at the bottom of the fitted display. Do not normalize it to a
  generic ST7735 offset or change the scanline transfer without testing on the
  hardware.

## Adding or changing a game

- Each game is a separate C module under `games/`, implementing the `game_t`
  interface declared in the root `game.h`.
- When adding a game, update its `game.h` declaration, `CMakeLists.txt`, the
  game array and `MENU_GAME_COUNT` in `pico_games.c`, the menu icon, and the
  game list/controls/example image in `README.md`. Keep the page counter and
  menu progress indicators sized for the new game count.
- BOOTSEL taps cycle games in the menu and start a game with a hold of about
  0.6 seconds. In-game actions use `game_input_t`; `pressed` is an edge event
  and `down` remains true while BOOTSEL is held.
- The shared framebuffer is 160x128x2 bytes (40 KiB). Game state is module
  local; do not add another full-screen buffer unless necessary.

## Game-over input handling

- Players were accidentally restarting immediately after losing because a
  short BOOTSEL press retries from the game-over screen.
- Preserve the 0.8-second transition: dim the frozen game and slide the
  game-over panel up from the bottom. Ignore BOOTSEL input during this
  animation and until any held button is released.
- Only a new input after the transition can act: tap to retry or hold to return
  to the menu. Keep the transition and release gate in sync if changing the
  application state handling in `pico_games.c`.

## Build and flash

```sh
cmake -S . -B build
cmake --build build
```

The flashable image is `build/pico_games.uf2`. Hardware-only display issues
must be checked on the actual Pico and LCD; a successful build cannot verify
the panel output.

## Picolino movement and difficulty

- Keep Picolino's world speed capped at 50 pixels per second. Do not increase
  the scrolling speed in later rounds, because the 160x128 pixel display makes
  faster movement visibly wobble.
- Increase later-round difficulty through denser patterns, shorter spawn gaps,
  and a higher frequency of enemies and pits instead of increasing world speed.
- Ground and platform enemies are balanced across the theme enemy, fox, and
  turtle: `enemy_spawn_counts` in `games/picolino.c` keeps their per-round
  counts within one of each other. Foxes and turtles walk at 1.2x speed
  everywhere; on platforms they start at the right end, walk across it and
  fall with gravity at the left edge, landing on lower platforms or the
  ground. Hopping theme enemies (crab type) start in the platform center and
  keep platform speed (`update_animal_vertical`, `add_platform_enemy`).
