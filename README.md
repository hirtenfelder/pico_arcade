# Pico 2 W Mini Games

All games are played using the BOOTSEL button on the Raspberry Pi Pico 2 W
and shown on a 128x160 ST7735 display: Dino Run, Sky Hopper, Traffic Jam, Blackjack,
Snake, and Star Defender. The display is rotated to landscape. Each game is
implemented in its own C file.

## Controls

- In the game menu, tap BOOTSEL to switch games and hold it for about 0.6
  seconds to start the highlighted game.
- In Dino Run, tap BOOTSEL to jump. In Sky Hopper, tap to flap.
- In Star Defender, the ship fires automatically; tap to cycle between three
  lanes and dodge enemy ships and meteors. The red ammo bar in the top HUD
  tracks 10 shots and refills when you switch lanes. Collect shield power-ups
  to survive one collision; extra shield coins while shielded give 5 points
  each.
- Traffic Jam has two lanes; each tap switches to the other lane. Traffic appears
  in random lanes, sometimes in a row, with different car colors and occasional
  buses, trucks, and potholes to avoid.
- In Blackjack, tap to draw a card and hold to stand; tap after a hand to deal
  the next one or hold to return to the menu.
- In Snake, each tap turns clockwise.
- After game over, tap to retry or hold to return to the game menu.

## Example Screens

Each preview is 160x128 pixels, matching the display resolution. They are
shown at 2x size here.

| Dino Run | Sky Hopper |
| --- | --- |
| <img src="screenshots/dino-run.png" width="320" alt="Dino Run example screen"> | <img src="screenshots/sky-hopper.png" width="320" alt="Sky Hopper example screen"> |
| Traffic Jam | Blackjack |
| <img src="screenshots/traffic-jam.png" width="320" alt="Traffic Jam example screen"> | <img src="screenshots/blackjack.png" width="320" alt="Blackjack example screen"> |
| Snake | Star Defender |
| <img src="screenshots/snake.png" width="320" alt="Snake example screen"> | <img src="screenshots/star-defender.png" width="320" alt="Star Defender with shield coin and red ammo bar"> |

## Wiring

The Waveshare Pico-LCD-1.8 is designed to plug directly onto the Pico headers.
Align the USB ends of the boards before powering it. If you are wiring the
signals separately, use this pinout:

| Display pin | Pico 2 W |
| --- | --- |
| VCC | VSYS |
| GND | GND |
| DIN / MOSI | GP11 (SPI1 TX) |
| CLK / SCK | GP10 (SPI1 SCK) |
| CS | GP9 |
| DC | GP8 |
| RST / RES | GP12 |
| BL / LED | GP13 |

The pin mapping is defined near the top of `pico_games.c`. BOOTSEL is read from
the Pico 2 W's flash chip-select line; do not connect anything else to the
board's BOOTSEL button or QSPI pins.

## Build and flash

Configure and build with the Raspberry Pi Pico SDK:

```sh
cmake -S . -B build
cmake --build build
```

Copy `build/pico_games.uf2` to the Pico 2 W while it is in BOOTSEL mode.
