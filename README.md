<p align="center"><img src="docs/images/cover.png" alt="AD Arcade" width="720"></p>

# AD Arcade

A retro handheld game console firmware for the **M5StickC Plus2** (also built for the M5StickC Plus, M5StickS3, M5Cardputer and M5Stack Core). Boot it, enjoy a 90s style intro, pick a game in the animated menu and play. **18 games**, including a full pixel-art adventure, a tower defense, a pinball, medals, a daily challenge, a 2-player mode, stats, skins and a music player, all in one `.bin`.

**[Website: see every game and try it in your browser](https://addevx.github.io/AD-Arcade-M5StickCPlus2/)** (9 languages) · [Download](../../releases/latest) · [Release notes](RELEASE_NOTES.md)

<p align="center"><img src="docs/images/menu.gif" alt="Animated menu" width="480"></p>

## New in v1.10.5: six more games in 16-bit style

**Meteors, Invaders, Maze, Breakout, Stack and Slalom** are fully redrawn, and 13 menu icons are easier to read. Invaders no longer gets stuck after the first wave, and Stack keeps counting after 220 blocks.

| | | |
|---|---|---|
| ![Meteors](docs/images/meteors.png) | ![Invaders](docs/images/invaders.png) | ![Maze](docs/images/maze.png) |
| ![Breakout](docs/images/breakout.png) | ![Stack](docs/images/stack.png) | ![Slalom](docs/images/slalom.png) |

This version was checked with PC tests and an emulator, not on a real device yet: feedback is welcome.

## New in v1.10: Emberwood chapter 2 and a 16-bit remaster

<p align="center"><img src="docs/images/emberwood2_wyrm.png" alt="Frost Wyrm" width="480"></p>

**Legend of Emberwood, chapter 2: The Frozen Ruins.** After the Ember Golem, an ice wall west of the village melts. Cross the snowy pass and the frozen lake (slippery ice, push blocks), find the lantern in the dark ice caves, light the three rune crystals of the ruins and face the **Frost Wyrm**, a serpent dragon boss with 3 phases. New enemies (ice slimes, frost bats, frost knights), a new heart container and a medal of its own.

| | | |
|---|---|---|
| ![Frozen lake](docs/images/emberwood2_lake.png) | ![Ice caves](docs/images/emberwood2_cave.png) | ![Frost Wyrm](docs/images/emberwood2_wyrm.png) |

**16-bit remaster** of Snake, Lunar Lander, Fish, River and Tetris, in the same pixel-art style as Emberwood. Tetris is now played **upright** (portrait), with gem blocks in a stone tower, and you can **shake the console to drop** the piece.

| | | |
|---|---|---|
| ![Snake](docs/images/remaster_snake.png) | ![Lunar Lander](docs/images/remaster_lander.png) | ![Fish](docs/images/remaster_fish.png) |
| ![River](docs/images/remaster_river.png) | ![Tetris](docs/images/tetris.png) | |

## New in v1.8: Legend of Emberwood

<p align="center"><img src="docs/images/emberwood.gif" alt="Legend of Emberwood" width="480"></p>

A top-down pixel-art adventure with an original hero, Kiri. Talk to the villagers, get a sword, cross the forest (river, waterfall, clearing, ruins), explore the torch-lit crypt and defeat the **Ember Golem**, a 3-phase boss.

| | | |
|---|---|---|
| ![Village](docs/images/emberwood_village.png) | ![Forest](docs/images/emberwood_forest.png) | ![Forest at night](docs/images/emberwood_night.png) |
| ![Crypt](docs/images/emberwood_crypt.png) | ![Boss](docs/images/emberwood_boss.png) | ![Title](docs/images/emberwood_title.png) |

- Tilt to walk, **A** = sword / talk / open, **B** = roll, **PWR** = pause
- Hearts, gems, keys, chests, breakable urns, cuttable grass
- Day/night cycle with fireflies, dynamic torch lighting in the crypt
- Original music, medals and a final score, auto-save (Continue / New game)

## New in v1.9: Tower Defense (was Pocket Siege)

<p align="center"><img src="docs/images/pocket_siege.png" alt="Tower Defense" width="480"></p>

A tower defense with **12 levels in 4 worlds** (Meadow, Desert, Snow, Volcano) and rising difficulty.

| | |
|---|---|
| ![Build menu](docs/images/pocket_siege_build.png) | ![World map](docs/images/pocket_siege_map.png) |

- 4 towers with 3 levels each: Archer (critical hits), Cannon (splash), Frost (slows), Storm (chain lightning)
- 6 enemies including flyers, a healing shaman and the Ogre King boss at the end of each world
- Radial build menu, coins and damage numbers, x2 speed
- 1 to 3 stars per level, coins buy permanent upgrades in the Shop (damage, range, starting gold, lives, fire rate)
- B = next spot, A = build / upgrade / sell, PWR = pause

## New in v1.9: Flipper (was Ember Pinball)

<p align="center"><img src="docs/images/pinball.gif" alt="Flipper" width="480"></p>

An original pinball table that scrolls with the ball: 3 pop bumpers, 2 slingshots, drop targets, 3 top lanes that raise the multiplier up to x5, a kick-out saucer and ball save. **B** = left flipper, **A** = right flipper, hold **A** to launch harder, shake the console to nudge (too much = TILT).

## Games

| | | |
|---|---|---|
| ![Legend of Emberwood](docs/images/emberwood_title.png) **Legend of Emberwood** | ![Tower Defense](docs/images/pocket_siege.png) **Tower Defense** | ![Flipper](docs/images/pinball.png) **Flipper** |
| ![Chrome Dino](docs/images/dino.png) **Chrome Dino** | ![Flap Bird](docs/images/flap.png) **Flap Bird** | ![Meteors](docs/images/meteors.png) **Meteors** |
| ![Maze](docs/images/maze.png) **Maze** | ![Breakout](docs/images/breakout.png) **Breakout** | ![Invaders](docs/images/invaders.png) **Invaders** |
| ![Slalom](docs/images/slalom.png) **Slalom** | ![Stack](docs/images/stack.png) **Stack** | ![Racing](docs/images/race.png) **Racing** |
| ![Flight](docs/images/flight.png) **Flight** | ![River](docs/images/river.png) **River** | ![Fish](docs/images/fish.png) **Fish** |
| ![Tetris](docs/images/tetris.png) **Tetris** | ![Snake](docs/images/snake.png) **Snake** | ![Lunar Lander](docs/images/lander.png) **Lunar Lander** |

| | | |
|---|---|---|
| ![Daily](docs/images/daily.png) **Daily Challenge** | ![2 Players](docs/images/2players.png) **2 Players** | ![Trophies](docs/images/trophies.png) **Trophies** |
| ![Stats](docs/images/stats.png) **Stats** | ![Skins](docs/images/skins.png) **Skins** | ![Settings](docs/images/settings.png) **Settings** |

## Features

- **Tilt controls** with the built-in motion sensor. It detects whether you hold the stick flat or upright and adapts
- **Tilt or buttons** in Tetris and Snake (in Tetris you can also shake the console to drop): a screen asks before the game, or set it once in Settings > Controls

  <img src="docs/images/controls.png" alt="Tilt or buttons" width="360">
- **Medals** (bronze, silver, gold) for every game, on Normal and Hard
- **Daily Challenge** (one game and one seed per day, 3 tries, streak) and **2 Players** (pass and play)
- **Stats**: play time, games played, favourite game
- **Skins** for the heroes, unlocked with medals
- **Difficulty**: Easy (practice), Normal, Hard
- Original chiptune music in every game, plus a **music player** with 37 public domain tunes
- **Settings**: brightness, volume, game music, controls, screen rotation (normal / flipped), difficulty, skin, menu theme, sleep time, tilt calibration, language, date and time
- First-boot setup: language, tilt calibration, date and time
- English and French

## Controls

| Button | Action |
|---|---|
| **A** | Select / main action |
| **B** | Secondary action / next |
| **PWR** | Pause (previous item in the menu) |
| **Hold PWR 1.5 s** or **hold A + B 1.2 s** | Back to the menu |
| **Tilt** | Steer in the games that use it |

Buttons mode: **Tetris** (held upright) PWR = left, B = right, A = rotate, hold A+B or shake = drop. On the **StickS3**: A = left, B = right, tap A+B = rotate, hold A+B or shake = drop. On the **M5Stack** (320x240, shown upright): A = left, C = right, B = rotate, hold A+C = drop. **Snake** A = turn right, B = turn left.

**Cardputer keys:** Enter / Space (or the G0 button) = A, Tab or Ctrl = B, Del or `` ` `` = PWR, `,` `/` `;` `.` = tilt on models without a motion sensor.

If tilting feels wrong, recalibrate in **Settings > Calibrate**.

## Supported devices

| Device | File | Supported since | Status |
|---|---|---|---|
| M5StickC Plus2 | `AD-Arcade-M5StickCPlus2-v1.10.5.bin` | v1.0 (2026-11-09) | main device |
| M5StickC Plus | `AD-Arcade-M5StickCPlus-v1.10.5.bin` | v1.8.0 (2026-11-25) | reported working on earlier versions |
| M5StickS3 | `AD-Arcade-M5StickS3-v1.10.5.bin` | v1.8.0 (2026-11-25) | tested by a tester up to v1.10.2 (sound and Tetris buttons included) |
| M5Cardputer / Cardputer-ADV | `AD-Arcade-M5Cardputer-v1.10.5.bin` | v1.8.0 (2026-11-25) | earlier versions tested by a tester on the Cardputer-ADV |
| M5Stack Grey / Fire (experimental) | `AD-Arcade-M5StackCore-v1.10.5.bin` | v1.9.1 (2026-11-27) | earlier versions reported working on a Grey and a Core2 |

The `release/` folder keeps the two latest versions. Older versions are on the [Releases](../../releases) page, and all release notes are in [RELEASE_NOTES.md](RELEASE_NOTES.md).

## Install

**Easiest:** open M5Burner for your device and click Burn: [StickC Plus2](https://burner.m5stack.com/VNDLC2) · [StickS3](https://burner.m5stack.com/W53746) · [Cardputer / Cardputer-ADV](https://burner.m5stack.com/2QAPT7) · [StickC Plus](https://burner.m5stack.com/928VGY). The M5Stack version is on the [AD Arcade developer page](https://burner.m5stack.com/developers/504625). A new version can take some time to appear there, because M5Stack reviews it first.

**Manual:** download the `.bin` for your device from the [Releases](../../releases) page and flash it at address `0x0`:

```
esptool.py --chip esp32 --port <your port> write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.10.5.bin
```
for example, port `COM3`. Use `--chip esp32s3` for the StickS3 and the Cardputer.

## Build from source

Requires [PlatformIO](https://platformio.org/).

```
pio run -e m5stickc-plus2      # or m5stickc-plus, m5sticks3, m5cardputer, m5stack-core
```

The result is a single image in the project root (for example `AD-Arcade-M5StickCPlus2.bin`) to flash at `0x0`. StickC builds use M5Unified 0.2.7 / M5GFX 0.2.9, StickS3 and Cardputer builds use M5Unified / M5GFX 0.3.0.

The pixel art of Emberwood is generated by the Python scripts in `tools/art` (`python export_zelda.py` writes `src/zelda_art.h`). `tools/hs` contains a PC test harness.

## Feedback

Found a bug or have an idea for a new game? Open an [issue](../../issues). I can only test on my own M5StickC Plus2, so reports from other devices are very welcome.

*(I use Claude to make updates faster)*

## License

AD Arcade is **free to use but not open source**: you can flash it, use it and share the unmodified firmware for free with credit, but you cannot sell it or publish modified copies. See [LICENSE](LICENSE) for the full terms. The tunes in the music player are public domain, and the games, art and music loops are original. The Cardputer keyboard library in `vendor/M5Cardputer` is © M5Stack, MIT license.
