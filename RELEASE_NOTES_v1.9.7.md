# AD Arcade v1.9.7

A maintenance release that prepares the ground for bigger updates (thanks @Senshu-hiro2).

- **More room on the M5StickC Plus and M5Stack Core**: these two 4 MB devices now use a single 3 MB app partition instead of two 1.25 MB ones. The firmware used 90.7 % of the old space; it now uses 37.8 %, which leaves room for the upcoming 16-bit remaster and Legend of Emberwood chapter 2. Your settings, scores and saves are kept (the settings storage does not move). Over-the-air updates were never used by AD Arcade, so nothing is lost.
- **Smoother Input test on the StickS3 and Cardputer** (#11): on these USB devices each serial log line could wait up to 100 ms when no terminal was reading, which made the Input test screen stutter. Serial output no longer waits.
- **Website**: a new [Help section](https://addevx.github.io/AD-Arcade-M5StickCPlus2/#help) with the controls of every device, fixes for common problems and how to report a bug.
- **Community**: GitHub Discussions are open. See the [announcement](https://github.com/ADdevx/AD-Arcade-M5StickCPlus2/discussions/26).

## Downloads
Flash the bin for your device at address `0x0` (the full image, so the new partition table is written too):
- `AD-Arcade-M5StickCPlus2-v1.9.7.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.9.7.bin`: M5StickC Plus (boots in the emulator, feedback welcome)
- `AD-Arcade-M5StickS3-v1.9.7.bin`: M5StickS3 (earlier versions reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.9.7.bin`: Cardputer and Cardputer-ADV (boots in the emulator, feedback welcome)
- `AD-Arcade-M5StackCore-v1.9.7.bin`: M5Stack Grey / Fire (experimental, boots in the emulator; earlier versions reported working on a Grey and a Core2. The Basic has no motion sensor, so tilt games can't be played on it)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.7.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

## Verify your download
`SHA256SUMS.txt` is attached. Check a file with `sha256sum -c SHA256SUMS.txt --ignore-missing` (Linux/macOS) or `Get-FileHash <file>` (Windows PowerShell) and compare.

Website: https://addevx.github.io/AD-Arcade-M5StickCPlus2/
