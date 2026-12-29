# Yie Ar Kung Fu

An enhancer for the ZX Spectrum Next. It plays your own copy of Yie Ar Kung Fu, Imagine's 1985 game for the 48K Spectrum, with 256-colour scenes, fighters in 16 colours as hardware sprites, and movement on every frame of the display. The rules, the opponents, the scores and the tunes are those of the original.

The program is a new engine, made with [SPO/OGE](https://github.com/StalePixels/SPOOGE). The original's pictures, texts, tables and tunes come from your tape file on the SD card, and the program does not start without it.

<img src="docs/screenshots/falls.png" width="256" height="192" alt="Oolong leaps at Buchu, who kicks, in front of the waterfalls"> <img src="docs/screenshots/temple.png" width="256" height="192" alt="Oolong jumps over the kick of Tonfun, in front of the temple"> <img src="docs/screenshots/title.png" width="256" height="192" alt="The loading screen: the name of the game in front of a sunset">

## Get the game

The game is on SPUN, the Next's package manager: [Yie Ar Kung Fu Enhancer](https://spun.nextbestnetwork.com/catalogue/up5j08). On a Next with SPUN:

```
.spun get up5j08
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/up5j08/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/yie_ar_kung_fu](https://www.stalepixels.com/dev/spooge/yie_ar_kung_fu/).

## Play

Put these in one folder on the SD card:

- `YieArKungFu.nex`
- `Yie Ar Kung Fu.tzx`, 50057 bytes. If it is not there and your Next is on WiFi, the program downloads it.

Open the NEX in the NextZXOS Browser. It runs on a Next with 1 MB or 2 MB, at 50 or 60 Hz.

You are Oolong. Nine opponents wait, one after the other, and then they start again and are faster. Each fighter has eight points of energy.

| | Keys |
|---|---|
| Move, jump, crouch | Q W E, A D, Z X C, for the eight ways |
| Hit | S and a way |
| Punch or kick | SPACE changes it |
| Stop | CAPS SHIFT, and SPACE to go on |
| Leave the game | CAPS SHIFT and SPACE |

A way with S is another blow for each of the eight, for punches and for kicks. Menu item 6 changes the keys. A Kempston or a Sinclair joystick works too. Two players take turns.

## Build

You need git, GNU make, Python 3.9 or later, and Docker with the image `z88dk/z88dk:latest`.

```
git submodule update --init
make release
```

This gives `build/release/YieArKungFu.nex`. The build does not need the tape. The painters in `tools/art/` do: put it in `original/`.

`docs/map.md` describes the original. `AGENTS.md` describes the program, and `test/README.md` the tests.

The original game belongs to its owners. Nothing of it is in this repository or in the NEX.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
