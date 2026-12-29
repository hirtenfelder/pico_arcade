<p align="center">
  <img src="screenshots/pico-arcade-banner.png" width="100%" alt="Pico Arcade banner with Picolino in a pixel-art world">
</p>

# Pico 2 Arcade Mini Games

All games are played using the BOOTSEL button on the Raspberry Pi Pico 2
and shown on a 128x160 ST7735 display: Picolino, Star Defender, Dino Run,
Sky Hopper, Traffic Jam, Blackjack, Snake, and Lunar Lander. The display is
rotated to landscape. Each game is implemented in its own C file.

Only two hardware components are required to play: the
[Raspberry Pi Pico 2](https://www.raspberrypi.com/products/raspberry-pi-pico-2/)
and the [Waveshare Pico-LCD-1.8](https://www.waveshare.com/pico-lcd-1.8.htm)
(ST7735S, 160x128 pixels). USB can power the setup; a suitable battery or LiPo
with compatible charging and protection circuitry is optional for portable
use. The two required components typically cost under US$15 total, depending
on the seller and region, before shipping and taxes.

[Download the UF2](https://github.com/hirtenfelder/pico_arcade/actions/workflows/build-uf2.yml)
from the latest successful GitHub Actions run. Download the
`pico-games-pico2-uf2` artifact.

## Games and Controls

In the game menu, tap BOOTSEL to move through the games and hold it for about
0.6 seconds to start the highlighted game. After losing, the screen dims and
the Game Over panel slides in from the bottom; BOOTSEL input is ignored during
the animation and until the button is released. On the Game Over screen, tap
to retry or hold BOOTSEL to return to the menu.

### Picolino

Help Picolino run through a colorful side-scrolling world. Tap BOOTSEL for a
short jump or hold it for a higher jump. Avoid the theme-specific ground enemy,
foxes, turtles, and pits;
collect coins on the more frequent floating platforms.

<img src="screenshots/picolino.png" width="320" alt="Picolino example screen">

On hills, Picolino runs a little slower uphill and faster downhill. The score counts
coins only: collecting one adds a coin, and stomping a fox or turtle awards
three. Touching a crab or hitting a fox or turtle from the side ends the run.
Start with three lives; every 100 collected coins awards an extra life. The HUD
shows lives, coin score, and round; the best coin score appears on the Game
Over screen. Rounds use the same procedural patterns: 24 in each of the first
two rounds, then four more every two rounds up to 40, with spawn gaps gradually
shortening. The running speed stays constant; later rounds become harder through
denser patterns and more frequent crabs and pits. The top HUD shows the round
number and right-aligned theme name,
for example "ROUND 3 NIGHT". After the patterns, touch the moving finish flag
to complete the round. Press BOOTSEL to continue to the next round. After a lost life,
press BOOTSEL to restart the current round. Losing all lives ends the run.
Foxes and turtles walk slowly across the screen. Sparse trees and flowers are
scattered across the scrolling background. Each theme has its own ground enemy:
crab in green, raccoon at dusk, owl at night, penguin in snow, octopus in ocean,
scorpion in desert, mountain goat in rocky, and salamander in lava. Scenery colors
cycle by round through green, dusk, night, snow, ocean, desert, rocky, and lava
themes. The snow theme uses a white-and-blue landscape with falling snow, ocean
has rising bubbles, and lava has a red-and-orange fire rain.

### Star Defender

The ship fires automatically while you dodge enemy ships and meteors across
three lanes. Tap to switch lanes. The red ammo bar shows up to 10 shots and
refills when you change lanes. Collect a shield coin to absorb one collision;
extra shield coins while shielded award 5 points. Every 100 points, a boss
appears after the remaining enemies are cleared. Dodge its lane-targeted
attack, then shoot while it is vulnerable. Later bosses have more health.

<img src="screenshots/star-defender.png" width="320" alt="Star Defender with shield coin and red ammo bar">

### Dino Run

Jump over obstacles and keep running as the pace increases. Tap BOOTSEL to jump.

<img src="screenshots/dino-run.png" width="320" alt="Dino Run example screen">

### Sky Hopper

Guide the red bird through the gaps in the gates without hitting a gate, the
ground, or the ceiling. Tap BOOTSEL to flap.

<img src="screenshots/sky-hopper.png" width="320" alt="Sky Hopper example screen">

### Traffic Jam

Dodge cars, buses, trucks, and potholes across two lanes. Traffic gets faster
over time; tap BOOTSEL to switch lanes.

<img src="screenshots/traffic-jam.png" width="320" alt="Traffic Jam example screen">

### Blackjack

Draw cards and try to beat the dealer without going over 21. Tap BOOTSEL to
draw and hold to stand. After a hand, tap to deal again or hold to return to
the menu.

<img src="screenshots/blackjack.png" width="320" alt="Blackjack example screen">

### Snake

Eat the food to grow, while avoiding the walls and your own tail. Each tap
turns the snake clockwise.

<img src="screenshots/snake.png" width="320" alt="Snake example screen">

### Lunar Lander

Tap BOOTSEL to fire a short thruster burst and slow the lander's descent.
Use the BRAKE warning to help time your thrusts. Conserve fuel, account for
the sideways drift, and land gently on the wider pad. Each safe landing starts
a harder descent.

<img src="screenshots/lunar-lander.png" width="320" alt="Lunar Lander example screen">

## Wiring

The Waveshare Pico-LCD-1.8 is designed to plug directly onto the Pico headers.
Align the USB ends of the boards before powering it. If you are wiring the
signals separately, use this pinout:

| Display pin | Pico 2 |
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
the Pico 2's flash chip-select line; do not connect anything else to the
board's BOOTSEL button or QSPI pins.

## Build and flash

Configure and build with the Raspberry Pi Pico SDK:

```sh
cmake -S . -B build
cmake --build build
```

Copy `build/pico_games.uf2` to the Pico 2 while it is in BOOTSEL mode.

GitHub Actions builds this UF2 on pushes, pull requests, and manual workflow
runs.

## License

Unless otherwise noted, original project files are licensed under the GNU
General Public License v3.0 or any later version
(SPDX-License-Identifier: GPL-3.0-or-later); see [LICENSE](LICENSE).
The bundled `pico_sdk_import.cmake` is an upstream Raspberry Pi file and keeps
its included BSD-3-Clause license notice.
