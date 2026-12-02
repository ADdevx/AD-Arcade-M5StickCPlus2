# AD Arcade v1.9.6

New features from the GitHub issues (thanks @NiNE99410 and @Senshu-hiro2).

- **Medals and stats for Pocket Siege and Ember Pinball**: bronze, silver and gold medals (Pocket Siege: total stars over the 12 levels, 10 / 22 / 33; Ember Pinball: score of one game, 10,000 / 30,000 / 75,000), and play time / games played in Stats. 54 medals in total now.
- **Cardputer / Cardputer-ADV: choose your keys** (#22): Settings > Keys. Each action (A, B, pause, left, right, up, down) can use the key you want, for example W A S D. Enter, Space, Tab, Ctrl and Del always keep working, so you can't lock yourself out. Saved with the other settings (and in the SD backup).
- **Cardputer / Cardputer-ADV: volume keys** (#22): `=` (+) and `-` change the volume from any screen, with a small volume bar.
- **Input test screen** (#11, patch by @Senshu-hiro2): no PWR box on the StickS3 (its power button can't be read), the box and the exit hint say "C" on the M5Stack, and a PSRAM line is shown on devices with PSRAM.
- **Try it in your browser**: the website now has a "Play it in your browser" section (computer only) that runs AD Arcade in an emulator, thanks to [m5stack-esp-emulator](https://github.com/m5agent/m5stack-esp-emulator).

## Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.9.6.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.9.6.bin`: M5StickC Plus (boots in the emulator, feedback welcome)
- `AD-Arcade-M5StickS3-v1.9.6.bin`: M5StickS3 (earlier versions reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.9.6.bin`: Cardputer and Cardputer-ADV (boots in the emulator, feedback welcome)
- `AD-Arcade-M5StackCore-v1.9.6.bin`: M5Stack Grey / Fire (experimental; earlier versions reported working on a Grey and a Core2. The Basic has no motion sensor, so tilt games can't be played on it)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.6.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

## Verify your download
`SHA256SUMS.txt` is attached. Check a file with `sha256sum -c SHA256SUMS.txt --ignore-missing` (Linux/macOS) or `Get-FileHash <file>` (Windows PowerShell) and compare.

Website: https://addevx.github.io/AD-Arcade-M5StickCPlus2/
