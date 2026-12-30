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

Help Picolino run through a colorful side-scrolling world. Eight themed realms
await: green meadows, dusky skies, snowy peaks, bubbling oceans, desert dunes,
rocky cliffs and glowing lava, each with its own ground enemy and weather.
Choose your favorite theme in the start menu (tap to browse, hold to start)
and begin at round 1!

<img src="screenshots/picolino.png" width="320" alt="Picolino example screen">

Tap BOOTSEL for a short jump or hold it for a higher one. Grab coins, stomp
foxes and turtles for bonus points, and dodge pits and theme enemies. Every
100 coins awards an extra life, and special weather events such as rain,
blizzards and sandstorms sweep through your run. How long can you last?

### Star Defender

Star Defender puts you in command of a starfighter that fires on its own.
Enemy ships and meteors sweep across three lanes, and every shot counts: your
red ammo bar only refills when you switch lanes.

<img src="screenshots/star-defender.png" width="320" alt="Star Defender with shield coin and red ammo bar">

Tap BOOTSEL to switch lanes and keep weaving. Grab shield coins to absorb a
hit and earn bonus points while shielded. Clear the enemies to trigger a boss
every 100 points, dodge its aimed attack, then strike while it is vulnerable.
Later bosses have more health. How long can you defend the sector?

### Dino Run

Dino Run is pure reflex: tap BOOTSEL to jump over obstacles while the pace
keeps increasing. One tap, one jump. How long can you keep going?

<img src="screenshots/dino-run.png" width="320" alt="Dino Run example screen">

### Sky Hopper

Sky Hopper sends you flying: tap BOOTSEL to flap the red bird through the
gaps in the gates. Mind the ground and the ceiling. Every flap counts!

<img src="screenshots/sky-hopper.png" width="320" alt="Sky Hopper example screen">

### Traffic Jam

Traffic Jam puts you behind the wheel: dodge cars, buses, trucks and
potholes across two lanes while the traffic gets faster and faster. Tap
BOOTSEL to switch lanes at just the right moment.

<img src="screenshots/traffic-jam.png" width="320" alt="Traffic Jam example screen">

### Blackjack

Blackjack brings the casino to your Pico: draw cards and beat the dealer
without going over 21. Tap BOOTSEL to draw, hold it to stand. After each hand,
tap to play again or hold to return to the menu.

<img src="screenshots/blackjack.png" width="320" alt="Blackjack example screen">

### Snake

Snake is the classic test of nerve: eat to grow longer while dodging the
walls and your own tail. Each tap turns the snake clockwise. One wrong move
ends the run!

<img src="screenshots/snake.png" width="320" alt="Snake example screen">

### Lunar Lander

Lunar Lander is a test of patience and precision: tap BOOTSEL to fire short
thruster bursts and slow the descent. Use the BRAKE warning to time your
thrusts, fight the sideways drift and conserve fuel. Touch down gently on the
wider pad. Each safe landing makes the next descent harder.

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
