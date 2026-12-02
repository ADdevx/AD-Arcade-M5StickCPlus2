# AD Arcade v1.9.5

Fixes from the GitHub issues (thanks @NiNE99410 and @Senshu-hiro2).

- **Tetris and Snake buttons follow the real sides** (like the Pinball fix in v1.9.4): in button mode, the button on the left of the screen now moves / turns left. On the StickC Plus2, StickC Plus and M5Stack, A (left) used to move right. StickS3 and Cardputer: unchanged. Flipped screen (Settings > Screen) swaps them too.
- **Cardputer / Cardputer-ADV: SD card backup of settings** (#21): settings, calibration and scores are copied to `/ad_arcade.cfg` on the SD card (when you go back to the menu and at the end of the first-boot setup). If the settings storage is found empty at boot, they are restored from this file. This is a workaround for settings being lost after power off when AD Arcade is started from M5Launcher; the root cause is still being investigated.
- **Diagnostics** (#21, #11): the serial boot line now shows the settings storage use and a boot counter (`[AD Arcade] nvs used=... boots=...`), and the Input test screen shows free memory, storage use and the boot counter.
- **Left/right also follow a custom screen rotation** (#11, report by @Senshu-hiro2): builds made with another base rotation (for example `-DSCR_ROT=1`) now put the left flipper / left move on the correct button.

## Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.9.5.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.9.5.bin`: M5StickC Plus (not tested on a real device yet)
- `AD-Arcade-M5StickS3-v1.9.5.bin`: M5StickS3 (earlier versions reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.9.5.bin`: Cardputer and Cardputer-ADV (not tested on a real device yet)
- `AD-Arcade-M5StackCore-v1.9.5.bin`: M5Stack Basic / Grey / Fire (experimental; earlier versions reported working on a Grey and a Core2)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.5.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).

Website: https://addevx.github.io/AD-Arcade-M5StickCPlus2/
