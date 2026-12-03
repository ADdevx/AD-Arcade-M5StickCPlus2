# AD Arcade v1.10.0

The biggest update so far: a second chapter for Legend of Emberwood and a 16-bit remaster of five games.

## Legend of Emberwood, chapter 2: The Frozen Ruins
After you beat the Ember Golem, the ice wall west of the village melts.
- **Snowy pass and frozen lake**: slippery ice that keeps your momentum, blocks to push across the ice, a chest on an island.
- **Ice caves**: dark rooms lit only around you. Find the **lantern** to see further and to go deeper. New enemies: ice slimes, frost bats and frost knights. A new heart container is hidden in the depths.
- **Frozen ruins**: the lantern melts the seal of the ruins door. Hit the three rune crystals quickly to break the ice wall.
- **Boss: the Frost Wyrm**, a serpent dragon with 3 phases. It charges, breathes ice shards and makes icicles fall. Hit it when it is stunned against a wall or when it opens its mouth.
- A **new medal** (Emberwood 2) for finishing the chapter.
- Your chapter 1 save is kept: continue your game and head west from the village.

## 16-bit remaster
Snake, Lunar Lander, Fish, River and Tetris now use the same pixel-art style as Emberwood (48-color palette, dithering, outlines). Your skin colors are used for the snake, the lander, the fish and the kayak.
- **Snake**: lawn, hedge and a tube-shaped snake with an animated head. Fixed: small head jitters in button mode.
- **Lunar Lander**: starry sky with the Earth, cratered ground, landing pads with lights.
- **Fish**: 9 fish species, coral reef, seaweed, a bubble gauge.
- **River**: pixel-art kayak with an animated paddle, banks with the Emberwood forest. Fixed: the river could jump sideways during a game.
- **Tetris**: now played **upright** (portrait). Gem blocks in a stone tower, small score and best at the top, next piece at the bottom. **Shake the console to drop the piece** in tilt mode and in button mode. Button mode: PWR = left, B = right, A = rotate, hold A+B = drop.

## Other changes
- **Flap Bird**: the bird is 20 % smaller.
- **Ember Pinball** is now called **Flipper**, and the ball save works once per ball (4 seconds) instead of after every launch.
- **Pocket Siege** is now called **Tower Defense**.
- **Music player**: 12 new public domain tunes (37 in total), such as the Can-Can, The Blue Danube, Clair de lune, Habanera and Spring by Vivaldi.
- **Intro**: same speed on every device (timed with `millis()`, suggested by @Senshu-hiro2 in #11).
- New Skins icon in the menu.

Your scores, medals and settings are kept.

## Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.10.0.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.10.0.bin`: M5StickC Plus (feedback welcome)
- `AD-Arcade-M5StickS3-v1.10.0.bin`: M5StickS3 (earlier versions reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.10.0.bin`: Cardputer and Cardputer-ADV (feedback welcome)
- `AD-Arcade-M5StackCore-v1.10.0.bin`: M5Stack Grey / Fire (experimental. The Basic has no motion sensor, so tilt games can't be played on it)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.10.0.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

## Verify your download
`SHA256SUMS.txt` is attached. Check a file with `sha256sum -c SHA256SUMS.txt --ignore-missing` (Linux/macOS) or `Get-FileHash <file>` (Windows PowerShell) and compare.

Website: https://addevx.github.io/AD-Arcade-M5StickCPlus2/
