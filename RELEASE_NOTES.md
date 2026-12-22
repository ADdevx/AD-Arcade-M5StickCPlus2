# AD Arcade release notes

All versions, newest first. The `.bin` files of every version are on the [Releases](https://github.com/ADdevx/AD-Arcade-M5StickCPlus2/releases) page.

## v1.10.5 (2026-12-22)

Graphics release: six classic games are redrawn in 16-bit style, and the menu icons are easier to read. It also fixes a bug that blocked Invaders.

### New graphics
- **Meteors**: rotating rocks with craters and fire tails, ringed planet, banking ship.
- **Invaders**: new wasps, beetles and jellyfish, mossy stone shields, dusk sky, explosions.
- **Maze**: stone crypt with torches, dark pits and a spinning green portal.
- **Breakout**: a forge with lava, gem bricks, steel bricks that crack on the first hit, ember ball.
- **Stack**: plain colored blocks, and a sky that goes from morning to sunset to night as you climb.
- **Slalom**: snowy pine forest, a skier who leans into the turns, waving gate flags.
- **Menu**: 13 icons redrawn, most of them with one big subject. The icons on the sides are now darkened instead of striped.

### Fixes
- **Invaders was stuck after the first wave**: the "wave clear" screen never ended, since v1.8.0. The next waves now start.
- **Meteors**: the background stars move again.
- **Stack**: the score keeps counting after 220 blocks, and the view no longer jumps.
- **Skins**: the Lunar Lander preview was empty.
- **River, Fish, Flight**: the title screen shows "PRESS A" when there is no record yet.

### Tested
- All 5 builds compile with 0 warnings.
- PC test harness: all 25 menu entries run without a crash, 12 Invaders waves in a row, 500 Stack floors.
- Not tested on a real device for this version, including the frame rate of the new graphics: feedback is welcome.

## v1.10.4 (2026-12-11)

Fix release for every device: your settings and saves now survive updates.

### Fixes
- **Settings, records and saves were reset by every update.** The `.bin` file is flashed at address `0x0` and covers everything up to the end of the game. The settings storage (NVS, at `0x9000`) was inside that range, so each update overwrote it. The NVS is now placed after the game (`0x660000` on 8 MB devices, `0x300000` on the StickC Plus and M5Stack Core), so the next updates will keep your settings, calibration, records, medals and game saves. New partition tables: `parts_8MB.csv` and `parts_4MB.csv`.
- **Note:** updating to v1.10.4 still resets everything one last time, because the storage moves to its new place. Songs saved in the music editor are not affected.
- This does not change issue #21 (settings lost after power off on a Cardputer-ADV started from M5Launcher): M5Launcher keeps its own partition table.

### Tested
- All 5 builds compile with 0 warnings. The partition table inside each `.bin` was checked.
- StickC Plus2 and StickC Plus: boot in the M5Stack emulator, the new settings storage is found and written (`nvs used=4/2016 boots=1`). Not tested on a real device for this version: feedback is welcome.

## v1.10.3 (2026-12-08)

Bug fix release for the M5Stack (Grey, Basic, Core2, CoreS3). Thanks to @Senshu-hiro2 for the report and the photos (#36).

### Fixes
- **Tetris on M5Stack (320x240 screen)** (#36): Tetris was drawn sideways, as a small picture in the middle of the screen. Since v1.10.0, Tetris turns its picture by a quarter turn because you hold a Stick upright to play it. An M5Stack cannot be held that way, and its screen is 240 pixels high, so the picture now fits without turning it. On 320x240 screens, Tetris is now shown **upright**, centered, and you play with the device held normally:
  - Tilt: left/right to move, tilt toward you for soft drop (Grey, Core2, CoreS3).
  - Button mode: **A = move left, C = move right, B = rotate, hold A+C = drop**. The help text in the game menu shows these controls.
  - Other devices do not change.
- Known limit: on the M5Stack, the "new medal" banner is not shown during Tetris (you still get the medal).

### Tested
- All 5 builds compile with 0 warnings.
- M5Stack Tetris: checked in the PC test harness with a simulated 320x240 screen (picture upright and centered, A/C move, B rotates). Not tested on a real M5Stack yet: feedback is welcome.

## v1.10.2 (2026-12-06)

Bug fix release for the M5StickS3. Thanks to @Senshu-hiro2 for the reports and the tests on a real StickS3 (#16, #36, #37, #11).

### Fixes
- **Tetris on M5StickS3, button mode** (#36): moving left never worked. The StickS3 power button is read through its M5PM1 power chip, and M5Unified only reports a "click" from it, so `BtnPWR.isPressed()` is always false. On the StickS3, the button mode now uses only A and B: **A = move left, B = move right, tap A+B together = rotate, hold A+B (or shake) = drop**. Other devices keep PWR = left, B = right, A = rotate.
- **Tetris with the screen flipped** (#36, idea from #11): Tetris now keeps the A button at the bottom when Settings > Screen is "Flipped", so the buttons and the tilt stay on the same side.
- **Flipper (pinball) and Snake on M5StickS3** (#16): the flippers (and the Snake turns) were swapped. In landscape, the StickS3 A button is on the left of the screen, like on the StickC Plus2. The code assumed it was on the right.
- **Tetris help text** in the game menu: it still said "PWR: rotate". It now says "PWR/B: move, A: rotate, hold A+B: drop" (StickS3: "A/B: move, tap A+B: rotate, hold: drop").
- **CHANGELOG**: the v1.7.3 section is back in its place, between v1.8.0 and v1.7.2 (#37).

### Tested
- StickC Plus2: boots and runs (flashed on a real device).
- StickS3 controls: checked in the PC test harness only. Feedback from StickS3 owners is welcome.

## v1.10.1 (2026-12-04)

Bug fix release. Thanks to @Senshu-hiro2 for the reports (#29 to #32).

### Fixes
- **Music player**: the song title is readable again (#31). Light title bars (green, gold) now use dark text instead of light text with almost no contrast. This also improves the other screens with a gold title bar.
- **Skins**: pressing A on a locked skin now tells you how to unlock it: "Win medals in games", then "(not in EASY mode)" (#31). Skins unlock with medals, and Easy mode is a practice mode that gives no medals.
- **M5StickS3 sound** (#32): the StickS3 has a real speaker (ES8311 audio chip at 22050 Hz), so `M5.Speaker.tone()` played a soft sine wave, while the other sticks have a buzzer that plays a square wave. Sound effects on the StickS3 now use a square wave, like `M5.Buzzer.tone()` from M5Unified 0.3.1 suggested in #32. They still go through `M5.Speaker.tone()`, so short melodies of 2 or 3 notes keep all their notes (`Buzzer.tone()` replaces the note that is playing).
- **Compiler warnings**: no more `-Wextra` warnings in `fish.cpp`, `lander.cpp` and `zelda.cpp` (#30).
- **Cardputer Input test**: the back button is now labeled "G0", as printed on the device (#29).

### Repository
- `release/` now keeps only the two latest versions. Older bins are still on the [Releases](https://github.com/ADdevx/AD-Arcade-M5StickCPlus2/releases) page (#29).
- All release notes are now in one file: `RELEASE_NOTES.md` (#29).
- The README lists the first version that supported each device (#29).

Your scores, medals and settings are kept.

### Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.10.1.bin`: M5StickC Plus2
- `AD-Arcade-M5StickCPlus-v1.10.1.bin`: M5StickC Plus (feedback welcome)
- `AD-Arcade-M5StickS3-v1.10.1.bin`: M5StickS3 (feedback on the new sound welcome)
- `AD-Arcade-M5Cardputer-v1.10.1.bin`: Cardputer and Cardputer-ADV (feedback welcome)
- `AD-Arcade-M5StackCore-v1.10.1.bin`: M5Stack Grey / Fire (experimental. The Basic has no motion sensor, so tilt games can't be played on it)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.10.1.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

### Verify your download
`SHA256SUMS.txt` is attached. Check a file with `sha256sum -c SHA256SUMS.txt --ignore-missing` (Linux/macOS) or `Get-FileHash <file>` (Windows PowerShell) and compare.

Website: https://addevx.github.io/AD-Arcade-M5StickCPlus2/

## v1.10.0 (2026-12-03)

The biggest update so far: a second chapter for Legend of Emberwood and a 16-bit remaster of five games.

### Legend of Emberwood, chapter 2: The Frozen Ruins
After you beat the Ember Golem, the ice wall west of the village melts.
- **Snowy pass and frozen lake**: slippery ice that keeps your momentum, blocks to push across the ice, a chest on an island.
- **Ice caves**: dark rooms lit only around you. Find the **lantern** to see further and to go deeper. New enemies: ice slimes, frost bats and frost knights. A new heart container is hidden in the depths.
- **Frozen ruins**: the lantern melts the seal of the ruins door. Hit the three rune crystals quickly to break the ice wall.
- **Boss: the Frost Wyrm**, a serpent dragon with 3 phases. It charges, breathes ice shards and makes icicles fall. Hit it when it is stunned against a wall or when it opens its mouth.
- A **new medal** (Emberwood 2) for finishing the chapter.
- Your chapter 1 save is kept: continue your game and head west from the village.

### 16-bit remaster
Snake, Lunar Lander, Fish, River and Tetris now use the same pixel-art style as Emberwood (48-color palette, dithering, outlines). Your skin colors are used for the snake, the lander, the fish and the kayak.
- **Snake**: lawn, hedge and a tube-shaped snake with an animated head. Fixed: small head jitters in button mode.
- **Lunar Lander**: starry sky with the Earth, cratered ground, landing pads with lights.
- **Fish**: 9 fish species, coral reef, seaweed, a bubble gauge.
- **River**: pixel-art kayak with an animated paddle, banks with the Emberwood forest. Fixed: the river could jump sideways during a game.
- **Tetris**: now played **upright** (portrait). Gem blocks in a stone tower, small score and best at the top, next piece at the bottom. **Shake the console to drop the piece** in tilt mode and in button mode. Button mode: PWR = left, B = right, A = rotate, hold A+B = drop.

### Other changes
- **Flap Bird**: the bird is 20 % smaller.
- **Ember Pinball** is now called **Flipper**, and the ball save works once per ball (4 seconds) instead of after every launch.
- **Pocket Siege** is now called **Tower Defense**.
- **Music player**: 12 new public domain tunes (37 in total), such as the Can-Can, The Blue Danube, Clair de lune, Habanera and Spring by Vivaldi.
- **Intro**: same speed on every device (timed with `millis()`, suggested by @Senshu-hiro2 in #11).
- New Skins icon in the menu.

Your scores, medals and settings are kept.

### Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.10.0.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.10.0.bin`: M5StickC Plus (feedback welcome)
- `AD-Arcade-M5StickS3-v1.10.0.bin`: M5StickS3 (earlier versions reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.10.0.bin`: Cardputer and Cardputer-ADV (feedback welcome)
- `AD-Arcade-M5StackCore-v1.10.0.bin`: M5Stack Grey / Fire (experimental. The Basic has no motion sensor, so tilt games can't be played on it)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.10.0.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

### Verify your download
`SHA256SUMS.txt` is attached. Check a file with `sha256sum -c SHA256SUMS.txt --ignore-missing` (Linux/macOS) or `Get-FileHash <file>` (Windows PowerShell) and compare.

Website: https://addevx.github.io/AD-Arcade-M5StickCPlus2/

## v1.9.7 (2026-12-03)

A maintenance release that prepares the ground for bigger updates (thanks @Senshu-hiro2).

- **More room on the M5StickC Plus and M5Stack Core**: these two 4 MB devices now use a single 3 MB app partition instead of two 1.25 MB ones. The firmware used 90.7 % of the old space; it now uses 37.8 %, which leaves room for the upcoming 16-bit remaster and Legend of Emberwood chapter 2. Your settings, scores and saves are kept (the settings storage does not move). Over-the-air updates were never used by AD Arcade, so nothing is lost.
- **Smoother Input test on the StickS3 and Cardputer** (#11): on these USB devices each serial log line could wait up to 100 ms when no terminal was reading, which made the Input test screen stutter. Serial output no longer waits.
- **Website**: a new [Help section](https://addevx.github.io/AD-Arcade-M5StickCPlus2/#help) with the controls of every device, fixes for common problems and how to report a bug.
- **Community**: GitHub Discussions are open. See the [announcement](https://github.com/ADdevx/AD-Arcade-M5StickCPlus2/discussions/26).

### Downloads
Flash the bin for your device at address `0x0` (the full image, so the new partition table is written too):
- `AD-Arcade-M5StickCPlus2-v1.9.7.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.9.7.bin`: M5StickC Plus (boots in the emulator, feedback welcome)
- `AD-Arcade-M5StickS3-v1.9.7.bin`: M5StickS3 (earlier versions reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.9.7.bin`: Cardputer and Cardputer-ADV (boots in the emulator, feedback welcome)
- `AD-Arcade-M5StackCore-v1.9.7.bin`: M5Stack Grey / Fire (experimental, boots in the emulator; earlier versions reported working on a Grey and a Core2. The Basic has no motion sensor, so tilt games can't be played on it)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.7.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

### Verify your download
`SHA256SUMS.txt` is attached. Check a file with `sha256sum -c SHA256SUMS.txt --ignore-missing` (Linux/macOS) or `Get-FileHash <file>` (Windows PowerShell) and compare.

Website: https://addevx.github.io/AD-Arcade-M5StickCPlus2/

## v1.9.6 (2026-12-02)

New features from the GitHub issues (thanks @NiNE99410 and @Senshu-hiro2).

- **Medals and stats for Pocket Siege and Ember Pinball**: bronze, silver and gold medals (Pocket Siege: total stars over the 12 levels, 10 / 22 / 33; Ember Pinball: score of one game, 10,000 / 30,000 / 75,000), and play time / games played in Stats. 54 medals in total now.
- **Cardputer / Cardputer-ADV: choose your keys** (#22): Settings > Keys. Each action (A, B, pause, left, right, up, down) can use the key you want, for example W A S D. Enter, Space, Tab, Ctrl and Del always keep working, so you can't lock yourself out. Saved with the other settings (and in the SD backup).
- **Cardputer / Cardputer-ADV: volume keys** (#22): `=` (+) and `-` change the volume from any screen, with a small volume bar.
- **Input test screen** (#11, patch by @Senshu-hiro2): no PWR box on the StickS3 (its power button can't be read), the box and the exit hint say "C" on the M5Stack, and a PSRAM line is shown on devices with PSRAM.
- **Try it in your browser**: the website now has a "Play it in your browser" section (computer only) that runs AD Arcade in an emulator, thanks to [m5stack-esp-emulator](https://github.com/m5agent/m5stack-esp-emulator).

### Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.9.6.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.9.6.bin`: M5StickC Plus (boots in the emulator, feedback welcome)
- `AD-Arcade-M5StickS3-v1.9.6.bin`: M5StickS3 (earlier versions reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.9.6.bin`: Cardputer and Cardputer-ADV (boots in the emulator, feedback welcome)
- `AD-Arcade-M5StackCore-v1.9.6.bin`: M5Stack Grey / Fire (experimental; earlier versions reported working on a Grey and a Core2. The Basic has no motion sensor, so tilt games can't be played on it)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.6.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

### Verify your download
`SHA256SUMS.txt` is attached. Check a file with `sha256sum -c SHA256SUMS.txt --ignore-missing` (Linux/macOS) or `Get-FileHash <file>` (Windows PowerShell) and compare.

Website: https://addevx.github.io/AD-Arcade-M5StickCPlus2/

## v1.9.5 (2026-12-02)

Fixes from the GitHub issues (thanks @NiNE99410 and @Senshu-hiro2).

- **Tetris and Snake buttons follow the real sides** (like the Pinball fix in v1.9.4): in button mode, the button on the left of the screen now moves / turns left. On the StickC Plus2, StickC Plus and M5Stack, A (left) used to move right. StickS3 and Cardputer: unchanged. Flipped screen (Settings > Screen) swaps them too.
- **Cardputer / Cardputer-ADV: SD card backup of settings** (#21): settings, calibration and scores are copied to `/ad_arcade.cfg` on the SD card (when you go back to the menu and at the end of the first-boot setup). If the settings storage is found empty at boot, they are restored from this file. This is a workaround for settings being lost after power off when AD Arcade is started from M5Launcher; the root cause is still being investigated.
- **Diagnostics** (#21, #11): the serial boot line now shows the settings storage use and a boot counter (`[AD Arcade] nvs used=... boots=...`), and the Input test screen shows free memory, storage use and the boot counter.
- **Left/right also follow a custom screen rotation** (#11, report by @Senshu-hiro2): builds made with another base rotation (for example `-DSCR_ROT=1`) now put the left flipper / left move on the correct button.

### Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.9.5.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.9.5.bin`: M5StickC Plus (not tested on a real device yet)
- `AD-Arcade-M5StickS3-v1.9.5.bin`: M5StickS3 (earlier versions reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.9.5.bin`: Cardputer and Cardputer-ADV (not tested on a real device yet)
- `AD-Arcade-M5StackCore-v1.9.5.bin`: M5Stack Basic / Grey / Fire (experimental; earlier versions reported working on a Grey and a Core2)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.5.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

Website: https://addevx.github.io/AD-Arcade-M5StickCPlus2/

## v1.9.4 (2026-12-01)

Fixes from the GitHub issues (thanks @Senshu-hiro2 for the detailed reports, photos and patches).

- **Ember Pinball flippers follow the real buttons** (#16): each flipper is now driven by the button on its side of the screen. Before, B was always the left flipper, which was crossed on the M5Stack (A on the left) and on the StickC Plus2 (M5 button on the left). The on-screen labels ("A B flippers", "HOLD ... LAUNCH") now match the device. M5Stack: A = left flipper, B = right flipper and launch, C = pause. StickC Plus2: A = left flipper, B = right flipper and launch. StickS3 and Cardputer: unchanged. Flipped screen (Settings > Screen) swaps them too.
- **M5Stack menu direction** (#16): with A, B and C in a row, B (middle) now goes left (previous) and C (right) goes right (next). Holding B repeats.
- **Menu title no longer overlaps the counter** (#16): "AD ARCADE" is now centred between the battery and the "25/25" counter.
- **Daily challenge on devices without a clock chip** (#14): on the StickS3, Cardputer and other devices without an RTC, the date you set (first-boot setup or Settings > Date) now keeps running until the device is switched off. The daily challenge asks for the date when it is unknown, instead of showing "No clock on this device".
- **Device name** (#11, idea by @Senshu-hiro2): the intro now shows the detected device ("WELCOME - M5STICKS3 EDITION"...) instead of always "M5STICKC PLUS2". The Input test screen and the serial boot line show it too.
- **Libraries updated** (#17): all builds now use M5GFX 0.3.1 and M5Unified 0.3.1.

### Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.9.4.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.9.4.bin`: M5StickC Plus (not tested on a real device yet)
- `AD-Arcade-M5StickS3-v1.9.4.bin`: M5StickS3 (earlier versions reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.9.4.bin`: Cardputer and Cardputer-ADV (not tested on a real device yet)
- `AD-Arcade-M5StackCore-v1.9.4.bin`: M5Stack Basic / Grey / Fire (experimental; earlier versions reported working on a Grey and a Core2)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.4.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

## v1.9.3 (2026-11-28)

Diagnostics and menu navigation update.

- **Input test screen** (Settings > Input test): shows live the raw state of A, B and PWR, the G0 button and the keyboard keys (Cardputer), and the motion sensor. On the first-boot language screen, hold B (Tab on the Cardputer) for 2 seconds to open it, even if A does not work. Exit: hold A+B or PWR. The firmware also prints its version and detected board on the serial port (115200) at boot. If a button does not work on your device, a photo of this screen in an issue helps a lot (#8).
- **Go back in lists without PWR** (#12, idea by @Senshu-hiro2): short press B = next, hold B = previous (repeats while held). PWR still goes back. Works in the main menu, Settings, Skins, Trophies, Stats and the 2 Players game choice. Useful on the StickS3, where PWR cannot be read.
- **Cardputer**: the language screen now shows "Tab:change Enter:OK".

### Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.9.3.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.9.3.bin`: M5StickC Plus (not tested on a real device yet)
- `AD-Arcade-M5StickS3-v1.9.3.bin`: M5StickS3 (v1.9.1 reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.9.3.bin`: Cardputer and Cardputer-ADV (not tested on a real device yet)
- `AD-Arcade-M5StackCore-v1.9.3.bin`: M5Stack Basic / Grey / Fire (experimental; the Plus2 build was reported working on a Grey and a Core2)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.3.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

## v1.9.2 (2026-11-28)

Bug fix release for the Cardputer-ADV and the M5Stack Core.

- **Cardputer / Cardputer-ADV**: Enter, Space and the G0 button work again as A, so the language screen and the menus can be validated (#8, thanks @Osamaex, @BadMustard and @Senshu-hiro2). The G0 button was read with `digitalRead(0)`, which always returns LOW with Arduino-ESP32 3.x when the pin was not set up with Arduino's `pinMode()`. Button A then stayed "pressed" forever and never fired a new press. The G0 button is now read directly, like M5Unified does.
- **M5Stack Core (Basic / Grey / Fire / Core2)**: the screen now uses the normal landscape orientation, with the buttons below the screen (#9, patch by @Senshu-hiro2).

### Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.9.2.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.9.2.bin`: M5StickC Plus (not tested on a real device yet)
- `AD-Arcade-M5StickS3-v1.9.2.bin`: M5StickS3 (v1.9.1 reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.9.2.bin`: Cardputer and Cardputer-ADV (not tested on a real device yet)
- `AD-Arcade-M5StackCore-v1.9.2.bin`: M5Stack Basic / Grey / Fire (experimental, not tested on a real device yet)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.2.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

## v1.9.1 (2026-11-27)

Bug fix release: Cardputer Arduino IDE builds, experimental M5Stack Core support, Tetris on StickS3, random number fix.

- **Cardputer / Cardputer-ADV**: building with the Arduino IDE now works. The Cardputer board is detected automatically (`ARDUINO_M5STACK_CARDPUTER` / `ARDUINO_M5STACK_CARDPUTER_ADV`), so the keyboard is read and Enter/Space validate the language screen (#8, thanks @BadMustard and @Senshu-hiro2). An empty `src/src.ino` lets the `src` folder open directly in the Arduino IDE.
- **M5Stack Core (Basic / Grey / Fire), experimental**: new build `AD-Arcade-M5StackCore`. Button C acts as PWR, and the 240x135 game image is centered on the 320x240 screen (#9). Not tested on a real device yet: feedback welcome.
- **Portability**: every PWR button read now goes through one macro, `BTN_PWR` in `common.h` (#9).
- **Tetris with buttons**: a quick tap on A+B now rotates (for the StickS3, where PWR cannot be read). Holding A+B still hard drops (#6).
- **Bug fixes**: the random number helper could not return negative values. Because of this, Emberwood enemies could get a huge speed when changing direction, a charging enemy aimed at a random angle, and some particles in Pocket Siege, Emberwood and Music flew off screen. Chrome Dino no longer paints the whole display white (only its game area).
- Compiles with no warnings under `-Wall -Wextra`.

### Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.9.1.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.9.1.bin`: M5StickC Plus (not tested on a real device yet)
- `AD-Arcade-M5StickS3-v1.9.1.bin`: M5StickS3 (not tested on a real device yet)
- `AD-Arcade-M5Cardputer-v1.9.1.bin`: Cardputer and Cardputer-ADV (not tested on a real device yet)
- `AD-Arcade-M5StackCore-v1.9.1.bin`: M5Stack Basic / Grey / Fire (experimental, not tested on a real device yet)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.1.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

## v1.9.0 (2026-11-26)

Two new games, new menu icons and many small fixes. **18 games** in total.

![Ember Pinball](docs/images/pinball.gif)

### New games
- **Ember Pinball**: an original pinball table that scrolls with the ball. 3 pop bumpers, 2 slingshots, drop targets (+2500 bonus), 3 top lanes that raise the multiplier up to x5 (the flippers move the lit lanes), a kick-out saucer, ball save and nudging. B = left flipper, A = right flipper, hold A to launch harder.
- **Pocket Siege**: a tower defense with 12 levels in 4 worlds (Meadow, Desert, Snow, Volcano). 4 towers with 3 levels each, 6 enemies including the Ogre King boss, 1 to 3 stars per level and a Shop of permanent upgrades bought with coins.

### Improvements
- New menu icons: the game icons now show real pixels from each game, the apps have new bold symbols
- The FLAT/UPRIGHT message no longer covers the game icon
- Stack and Slalom title screens fixed
- Everything from v1.8 (Legend of Emberwood, tilt or buttons in Tetris and Snake, screen rotation, Cardputer fixes)

### Downloads (flash at address 0x0)

| Device | File | Status |
|---|---|---|
| M5StickC Plus2 | `AD-Arcade-M5StickCPlus2-v1.9.0.bin` | tested |
| M5StickC Plus | `AD-Arcade-M5StickCPlus-v1.9.0.bin` | community testing needed |
| M5StickS3 | `AD-Arcade-M5StickS3-v1.9.0.bin` | community testing needed |
| M5Cardputer / ADV | `AD-Arcade-M5Cardputer-v1.9.0.bin` | community testing needed |

```
esptool.py --chip esp32 --port COMx write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.0.bin
```
(use `--chip esp32s3` for the StickS3 and the Cardputer)

Full list: [CHANGELOG.md](CHANGELOG.md)

## v1.8.2 (2026-11-25)

The v1.8 update: **Legend of Emberwood**, a full pixel-art adventure with a 3-phase boss, plus everything since v1.5.

![Emberwood](docs/images/emberwood.gif)

### Highlights since v1.5
- **New game: Legend of Emberwood** (village, forest, crypt, Ember Golem boss), with original music, medals and auto-save
- **Tilt or buttons** in Tetris and Snake (Settings > Controls). Tetris: B = left, A = right, PWR = rotate, hold A+B = drop
- **Screen rotation**: Settings > Screen (normal / flipped)
- New retro look, first-boot setup (language, calibration, date and time), Skins screen, restyled menu and screens
- Builds for the **M5StickC Plus, M5StickS3 and M5Cardputer / Cardputer-ADV** (landscape screen and keyboard fixes)

### Changes in v1.8.2
- Buttons mode is now only offered in Tetris and Snake
- Tetris with buttons: PWR rotates (no pause in this mode), hold A+B to drop; A+B no longer rotates by accident

Full list: [CHANGELOG.md](CHANGELOG.md)

### Downloads (flash at address 0x0)

| Device | File | Status |
|---|---|---|
| M5StickC Plus2 | `AD-Arcade-M5StickCPlus2-v1.8.2.bin` | tested |
| M5StickC Plus | `AD-Arcade-M5StickCPlus-v1.8.2.bin` | community testing needed |
| M5StickS3 | `AD-Arcade-M5StickS3-v1.8.2.bin` | community testing needed |
| M5Cardputer / ADV | `AD-Arcade-M5Cardputer-v1.8.2.bin` | community testing needed |

```
esptool.py --chip esp32 --port COMx write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.8.2.bin
```
(use `--chip esp32s3` for the StickS3 and the Cardputer)

## v1.8.1 (2026-11-25)

![Controls](docs/images/controls.png)

- **Tilt or buttons**: Meteors, Breakout, Invaders, Slalom, Racing, River, Tetris, Snake and Lunar Lander can be played with the buttons. A screen asks before the game (the choice is remembered), or set it once in Settings > Controls (Ask / Tilt / Buttons).
  - B = left, A = right. Racing: A+B = nitro. Invaders: auto fire. Tetris: A+B = rotate, hold A+B = drop. Snake: A/B = turn. Lunar Lander: A/B = rotate, A+B = thrust.
- **Screen rotation**: Settings > Screen (Normal / Flipped 180 degrees). Tilt follows the screen.
- **Legend of Emberwood**: original background music (village & forest, crypt, boss), medals and a final score (bronze for beating the Ember Golem, silver and gold for fast runs), now listed in Trophies and Stats. Fixed getting stuck in a tree at the forest clearing and not being able to leave the village.
- **Cardputer / Cardputer-ADV**: the screen was rotated 90 degrees (now landscape), Enter/Space now work as A (the language screen could not be validated before), Ctrl also works as B. Thanks to the Reddit tester!

### Downloads (flash at address 0x0)

| Device | File | Status |
|---|---|---|
| M5StickC Plus2 | `AD-Arcade-M5StickCPlus2-v1.8.1.bin` | played on a real device |
| M5StickC Plus | `AD-Arcade-M5StickCPlus-v1.8.1.bin` | community testing needed |
| M5StickS3 | `AD-Arcade-M5StickS3-v1.8.1.bin` | community testing needed |
| M5Cardputer / ADV | `AD-Arcade-M5Cardputer-v1.8.1.bin` | community testing needed (fixes from an ADV user report) |

```
python -m esptool --chip esp32 --port COMx write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.8.1.bin
```
(use `--chip esp32s3` for the StickS3 and the Cardputer)

## v1.8.0 (2026-11-25)

**New game: Legend of Emberwood**, a top-down pixel-art adventure with an original hero, Kiri.

![Emberwood](docs/images/emberwood.gif)

- 10 screens: the village (merchant, blacksmith, old Magda, Pip and the gate guard), the forest (river, waterfall, bridge, clearing, ruins), the torch-lit crypt and the volcanic arena of the **Ember Golem**.
- Boss in 3 phases: ground slam with shockwave, fire eruptions, then flaming boulders and orbiting rock shards.
- Tilt to walk, **A** = sword / talk / open, **B** = roll (dodge), **PWR** = pause. Hold PWR (or A + B) to go back to the menu.
- Hearts, gems, keys, chests, breakable urns, cuttable tall grass, day/night cycle with fireflies, dynamic torch lighting in the crypt.
- Auto-save: Continue or New game from the title screen.
- Hand-made 48-colour pixel art (animated hero, 6 enemies with particle deaths, articulated golem), stored as compact 4-bit / RLE data.

Also in this release: everything from v1.6 to v1.7.3 (new retro look, first-boot wizard with date and time, Skins screen, restyled menu and screens, colourful backgrounds, new Meteors). See [CHANGELOG.md](CHANGELOG.md).

### Downloads (flash at address 0x0)

| Device | File | Status |
|---|---|---|
| M5StickC Plus2 | `AD-Arcade-M5StickCPlus2-v1.8.0.bin` | played on a real device |
| M5StickC Plus | `AD-Arcade-M5StickCPlus-v1.8.0.bin` | community testing needed |
| M5StickS3 | `AD-Arcade-M5StickS3-v1.8.0.bin` | community testing needed (older versions confirmed working) |
| M5Cardputer | `AD-Arcade-M5Cardputer-v1.8.0.bin` | community testing needed |

```
python -m esptool --chip esp32 --port COMx write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.8.0.bin
```
(use `--chip esp32s3` for the StickS3 and the Cardputer)

If tilting feels wrong, recalibrate in **Settings**. Please report how it runs on your device in the Issues tab.

## v1.5 (2026-11-20)

A new daily challenge, a 2 player mode and a lot more to unlock.

**New**
- Daily Challenge: a new game every day, 3 tries, streak and 7-day history
- 1-2 Players: solo mode, or pass the M5 around with the same start for both (best of 3 if you like)
- Stats screen
- Difficulty setting (Easy / Normal / Hard) with separate records and medals for Hard
- Skins unlocked with medals
- Volume with 5 levels, Date setting, louder game music

**Install**
Flash with [M5Burner](https://burner.m5stack.com/Q5BB26), or flash `AD-Arcade-M5StickCPlus2-v1.5.bin` at address `0x0`.

The first time you open the Daily Challenge, set today's date (the clock keeps it afterwards).

## v1.4 (2026-11-18)

Medals, themes and a new look for Flap Bird.

**New**
- Trophies: bronze, silver and gold medals for every game
- Theme setting to change the menu colours
- New original music for all the games
- About page in Settings with a QR code to my profile
- Redrawn Flap Bird character

**Fixed**
- Lunar Lander now restarts with M5 after game over

**Install**
Flash with [M5Burner](https://burner.m5stack.com/Q5BB26), or flash `AD-Arcade-M5StickCPlus2-v1.4.bin` at address `0x0`.

Bugs and ideas welcome in the Issues tab.

## v1.3 (2026-11-17)

17 games for the M5StickC Plus2, now with music in every game.

**New**
- Tetris, Snake, Lunar Lander
- Reworked Flap Bird
- Redesigned animated menu
- Background chiptune music in every game (can be turned off)
- 25 public domain tunes in the music player
- Tilt controls adapt to flat or upright play
- Version number in Settings

**Install**
Flash with [M5Burner](https://burner.m5stack.com/Q5BB26), or flash `AD-Arcade-M5StickCPlus2-v1.3.bin` at address `0x0`.

Bugs and ideas welcome in the Issues tab.

## v1.1 (2026-11-11)

- A real arcade menu.
- The title is now "AD Arcade" instead of "M5 Arcade".
- English added (v1.0 was French only).
- Race: fewer cars. Other game bugs fixed.

## v1.0 (2026-11-09)

First public release, for the M5StickC Plus2.

- 12 very simple games.
- French only.
- Plain text intro.
