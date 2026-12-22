# Changelog

Short summary of each version. Full release notes: [RELEASE_NOTES.md](RELEASE_NOTES.md).

## v1.10.5
- **16-bit remaster** of Meteors, Invaders, Maze, Breakout, Stack and Slalom.
- **Menu**: 13 icons redrawn, side icons darkened instead of striped.
- **Invaders**: no longer stuck after the first wave (bug since v1.8.0).
- **Meteors**: background stars move again. **Stack**: the score counts past 220 blocks. **Skins**: Lunar Lander preview fixed.

## v1.10.4
- **All devices**: settings, records and saves are no longer reset by updates (the NVS storage is moved after the game, out of the range covered by the `.bin`). Updating to v1.10.4 resets them one last time.

## v1.10.3
- **M5Stack (320x240) Tetris**: shown upright and centered instead of sideways. Button mode: A = left, C = right, B = rotate, hold A+C = drop (#36).

## v1.10.2
- **M5StickS3 Tetris** (button mode): A = left, B = right, tap A+B = rotate, hold A+B = drop. The StickS3 power button cannot be held, so left never worked (#36).
- **Tetris**: keeps A at the bottom when the screen is flipped (#36, #11). Menu help text fixed.
- **M5StickS3**: Flipper (pinball) flippers and Snake turns were swapped (#16).
- CHANGELOG: v1.7.3 section moved to its place (#37).

## v1.10.1
- **Music player**: readable song title (dark text on light title bars) (#31).
- **Skins**: A on a locked skin explains how to unlock it (win medals, not in Easy mode) (#31).
- **M5StickS3**: sound effects use a square wave, like the buzzer of the other sticks (#32).
- No more `-Wextra` warnings in `fish.cpp`, `lander.cpp`, `zelda.cpp` (#30). Cardputer Input test shows "G0" (#29).
- Repository: `release/` keeps the two latest versions, release notes in one file, device support table in the README (#29).

## v1.10.0
- **Legend of Emberwood, chapter 2 "The Frozen Ruins"**: snowy pass, frozen lake (ice sliding, push blocks), dark ice caves with the lantern, frozen ruins with rune crystals, Frost Wyrm boss (3 phases). New enemies: ice slime, frost bat, frost knight. New heart container and a new medal (Emberwood 2).
- **16-bit remaster** of Snake, Lunar Lander, Fish, River and Tetris (Emberwood palette, skin colors kept).
- **Tetris**: played upright (portrait); shake the console to drop; button mode PWR = left, B = right, A = rotate.
- **Snake**: no more head jitter in button mode. **River**: the river no longer jumps sideways.
- **Flap Bird**: smaller bird. **Flipper** (was Ember Pinball): one 4 s ball save per ball. **Tower Defense** (was Pocket Siege).
- **Music player**: 37 public domain tunes (+12).
- **Intro**: fixed frame timing with `millis()`, same speed on every device (#11).
- New Skins icon.

## v1.9.7
- **M5StickC Plus / M5Stack Core**: 3 MB app partition (`huge_app.csv`) instead of 1.25 MB; firmware now uses 37.8 % instead of 90.7 %. Settings and saves are kept.
- **StickS3 / Cardputer**: serial output no longer blocks when no terminal reads it (`Serial.setTxTimeoutMs(0)`), smoother Input test (#11).
- Website: Help section. GitHub Discussions opened.

## v1.9.6
- **Pocket Siege / Ember Pinball**: bronze, silver and gold medals, and stats.
- **Cardputer / Cardputer-ADV**: Settings > Keys to choose a key for each action (#22); `=` and `-` change the volume from any screen (#22).
- **Input test**: no PWR box on the StickS3, "C" on the M5Stack, PSRAM line (#11).
- Website: "Play it in your browser" section (emulator).

## v1.9.5
- **Tetris / Snake** (button mode): the button on the left of the screen moves / turns left (StickC Plus2, StickC Plus, M5Stack).
- **Cardputer / Cardputer-ADV**: settings, calibration and scores backed up to `/ad_arcade.cfg` on the SD card and restored if the settings storage is empty at boot (#21).
- **Diagnostics**: storage use and boot counter on the serial boot line and on the Input test screen, free memory on the Input test screen (#21, #11).
- Left/right controls follow a custom base screen rotation (`SCR_ROT`) (#11).

## v1.9.4
- **Ember Pinball**: each flipper follows the button on its side of the screen, labels match the device (#16). M5Stack: A = left, B = right + launch, C = pause. StickC Plus2: A = left, B = right + launch.
- **M5Stack menu**: B (middle) = previous, C (right) = next (#16).
- **Menu title** no longer overlaps the "25/25" counter (#16).
- **Devices without a clock chip** (StickS3, Cardputer): the date set in the setup or in Settings > Date keeps running until power off; the daily challenge asks for the date when unknown (#14).
- **Device name** shown in the intro, the Input test screen and the serial boot line (#11).
- M5GFX and M5Unified updated to 0.3.1 for all builds (#17).

## v1.9.3
- **Input test screen** (Settings > Input test): shows live the raw state of A, B and PWR, the G0 button and the keyboard keys (Cardputer) and the motion sensor. On the first-boot language screen, hold B (Tab on the Cardputer) for 2 seconds to open it, even if A does not work. Exit: hold A+B or PWR. The firmware also prints its version and detected board on the serial port (115200) at boot. This helps to report button problems like #8.
- **Go back in lists without PWR** (#12, idea by @Senshu-hiro2): short press B = next, hold B = previous (repeats while held). PWR still goes back. Works in the main menu, Settings, Skins, Trophies, Stats and the 2 Players game choice. Useful on the StickS3, where PWR cannot be read.
- **Cardputer**: the language screen now shows "Tab:change Enter:OK".

## v1.9.2
- **Cardputer / Cardputer-ADV**: Enter, Space and the G0 button work again as A (the language screen could not be validated). The G0 button was read with `digitalRead(0)`, which always returns LOW with Arduino-ESP32 3.x, so A stayed pressed forever (#8).
- **M5Stack Core (Basic / Grey / Fire / Core2)**: normal landscape orientation, buttons below the screen (#9, patch by @Senshu-hiro2).

## v1.9.1
- **Cardputer / Cardputer-ADV**: building with the Arduino IDE now works. The Cardputer board is detected automatically (`ARDUINO_M5STACK_CARDPUTER` / `ARDUINO_M5STACK_CARDPUTER_ADV`), so the keyboard is read and Enter/Space validate the language screen (#8, thanks @BadMustard and @Senshu-hiro2). An empty `src/src.ino` lets the `src` folder open directly in the Arduino IDE.
- **M5Stack Core (Basic / Grey / Fire), experimental**: new build `AD-Arcade-M5StackCore`. Button C acts as PWR, and the 240x135 game image is centered on the 320x240 screen (#9). Not tested on a real device yet: feedback welcome.
- **Portability**: every PWR button read now goes through one macro, `BTN_PWR` in `common.h` (#9).
- **Tetris with buttons**: a quick tap on A+B now rotates (for the StickS3, where PWR cannot be read). Holding A+B still hard drops (#6).
- **Bug fixes**: the random number helper could not return negative values. Because of this, Emberwood enemies could get a huge speed when changing direction, a charging enemy aimed at a random angle, and some particles in Pocket Siege, Emberwood and Music flew off screen. Chrome Dino no longer paints the whole display white (only its game area).
- Compiles with no warnings under `-Wall -Wextra`.

## v1.9.0
- NEW GAME: **Ember Pinball**, an original pinball table (ember dragon theme) that scrolls with the ball: 3 pop bumpers, 2 slingshots, a drop target bank (+2500 bonus), 3 top lanes that raise the multiplier up to x5 (flippers move the lit lanes), a kick-out saucer, ball save, plunger (hold A for more power) and nudging by shaking the console (too much = TILT). B = left flipper, A = right flipper.
- New menu icons: Meteors, Maze, Breakout, Invaders, Slalom, Stack, Racing and Lunar Lander now show real pixels from each game; Daily, 2 Players, Trophies, Stats, Music, Skins and Settings have new bold, clean symbols.
- Pocket Siege: clear cursor (bouncing arrow + corners), selected option ringed in gold with an info bar, worlds blend into each other on the map.
- Interface fixes: the FLAT/UPRIGHT message no longer covers the game icon, Stack title text no longer touches the window edge, new Slalom title panel.
- NEW GAME: **Pocket Siege**, a tower defense with 12 levels in 4 worlds (Meadow, Desert, Snow, Volcano) and rising difficulty.
- 4 towers with 3 levels each (Archer, Cannon with splash, Frost that slows, Storm with chain lightning), 6 enemies (slime, goblin runner, armored orc knight, flying bat, healing shaman, Ogre King boss at the end of each world).
- Radial build menu, coins and damage numbers popping, critical hits, health bars, explosions, x2 speed / early wave button.
- Earn 1 to 3 stars per level and coins to buy permanent upgrades in the Shop (damage, range, starting gold, lives, fire rate).

## v1.8.2
- Buttons mode is now only offered in **Tetris** and **Snake** (the other games are better with tilt).
- Tetris with buttons: B = left, A = right, **PWR = rotate** (no pause in this mode), hold A+B = hard drop. A+B no longer rotates, so pieces are not dropped by accident.

## v1.8.1
- **Tilt or buttons**: Meteors, Breakout, Invaders, Slalom, Racing, River, Tetris, Snake and Lunar Lander can now be played with the buttons. A screen asks before the game (your choice is remembered), or pick it once in Settings > Controls (Ask / Tilt / Buttons). Buttons: B = left, A = right (Racing: A+B = nitro, Invaders: auto fire, Tetris: A+B = rotate, hold A+B = drop, Snake: A/B = turn, Lander: A/B = rotate, A+B = thrust).
- **Screen rotation**: Settings > Screen (Normal / Flipped 180 degrees); tilt follows the screen.
- **Emberwood**: original background music (village & forest, crypt, boss), medals (bronze for beating the Ember Golem, silver and gold for fast runs) and a final score; it now appears in Trophies and Stats.
- **Emberwood fixes**: you could get stuck in a tree when entering the forest clearing, and then not leave the village to the right; the river boulder no longer blocks the path.
- **Cardputer / Cardputer-ADV**: screen was rotated 90 degrees (now landscape), Enter/Space now work as A (the language screen could not be validated), Ctrl also works as B. Thanks to the Reddit tester!

## v1.8.0 (beta: played on the StickC Plus2; StickC Plus, StickS3 and Cardputer builds need community testing)
- NEW GAME: **Legend of Emberwood**, a top-down adventure (original hero Kiri). 10 screens: village (merchant, blacksmith, old Magda, Pip, guard), forest (river, waterfall, bridge, clearing, ruins), crypt (torch-lit rooms, spike traps) and the volcanic arena of the **Ember Golem** boss (3 phases: slam + shockwave, fire eruptions, flaming boulders and orbiting shards).
- Tilt to walk, A = sword / talk / open, B = roll (dodge), PWR = pause. Hearts, gems, keys, chests, breakable urns, cuttable tall grass, day/night cycle with fireflies in the forest, dynamic torch lighting in the crypt, auto-save (NVS) with Continue / New game.
- Hand-made 48-colour pixel art (16x24 hero with walk/attack/roll/hurt/victory, 6 animated enemies with particle deaths, articulated 64x64 golem). Art stored as 4-bit / RLE data (~95 KB).

## v1.7.3
- Code cleanup: compiles with no `-Wall` warnings (unused variables, switch defaults, misleading indentation, buffer sizes). Thanks to hiroyukisenshu-commits for the report and patch (#2).
- New ports (first release, simulation-tested): M5StickC Plus, M5StickS3, M5Cardputer.

## v1.7.2
- Meteors: new rocky asteroids (lit from top-left, craters) with a fiery tapered trail; violet/blue night sky in Meteors, Invaders and Breakout.

## v1.7.1
- More colourful backgrounds: banded sky, stars, parallax mountains and checker ground (instead of the grey checkerboard).

## v1.7
- New common retro look: strict 8-colour pixel-art palette, pixel fonts everywhere, light checkerboard backgrounds (no more dark screens).
- New first-boot wizard: language, 3-step tilt calibration, **date and time** setup.
- Redesigned main menu; icons redrawn (Daily, 2 Players, Trophies, Stats, Music, Settings). "1-2 Players" is now **"2 Players"**.
- New **Skins** screen with live preview (bird, ship, kayak, lander, snake, ball). The river kayak now uses skins.
- Settings, About, Trophies, Stats, Daily, 2 Players and Music screens restyled; new Game Over screen; point pop-ups ("+10", "OUCH"...) restyled.
- Hidden admin (6 presses of A in About) now has 18 options: unlock/pick skins, skip intro, FPS counter, set medals per game or all, clear records, daily tools, redo setup, plus fun ones (CRT lines, invert colours, rainbow menu, confetti, beep party, secret messages).

## v1.6
- Graphics overhaul: Breakout, Invaders, Stack, Meteors and Maze redrawn (backgrounds, shaded sprites, particles, trails, glow).

## v1.5.1
- Redesigned Daily Challenge screen (game card, tries, streak flame, 7-day chart, pulsing play button).
- Redesigned Trophies screen (progress bar toward the next medal, coloured medal strip, page dots).
- Tetris: tilt is less sensitive (higher threshold, short delay before the first step, slower repeat) so a small tilt moves one square.
- About: M5 button no longer closes the page.

## v1.5
- New **Daily Challenge**: one game and one seed per day (from the built-in clock), 3 tries, best score of the day, day streak and a 7-day history
- New **1-2 Players** mode: play solo to beat your best, or pass the M5 around (same start for both, 1 round or best of 3)
- New **Stats** screen: total play time, games played, favourite game, medals, streak
- New **Difficulty** setting (Easy, Normal, Hard). Easy is practice (no medals), Hard has its own records and medals
- New **Skins** for the hero of Flap Bird, Snake, Meteors, Invaders, Lunar Lander, Breakout, Fish and Maze, unlocked with medals
- New **Volume** setting with 5 levels
- New **Date** setting (used by the Daily Challenge)
- Louder in-game music

## v1.4
- Redrawn **Flap Bird** character (new purple bird with crest, tail and animated wing)
- **New music**: original chiptune tunes with melody and bass for all 15 games
- Fixed **Lunar Lander**: pressing M5 after game over now restarts the game
- New **Trophies** screen: bronze, silver and gold medals for every game, with a banner when you win one
- New **Theme** setting: change the colours of the menu (Auto, Ocean, Sunset, Forest, Sakura, Gold, Mono)
- New **About** page in Settings: version, credits and a QR code to the developer profile

## v1.3
- New games: **Tetris**, **Snake**, **Lunar Lander** (17 games in total)
- Reworked **Flap Bird**: parallax backgrounds, day and night, moving pipes, medals
- Redesigned animated menu
- Quiet chiptune **background music in every game** (setting: Game music)
- Music player now has **25 public domain tunes**
- Tilt controls **adapt automatically** to flat or upright play
- Longer 90s style intro
- Version number shown in Settings
- Hold **A + B** for 1.2 s to go back to the menu (in addition to holding PWR)

## Earlier versions
- First releases with 13 games and apps, tilt controls, saved high scores, battery indicator, brightness and sound settings, English and French
