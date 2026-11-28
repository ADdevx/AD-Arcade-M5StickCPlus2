# AD Arcade v1.9.3

Diagnostics and menu navigation update.

- **Input test screen** (Settings > Input test): shows live the raw state of A, B and PWR, the Go button and the keyboard keys (Cardputer), and the motion sensor. On the first-boot language screen, hold B (Tab on the Cardputer) for 2 seconds to open it, even if A does not work. Exit: hold A+B or PWR. The firmware also prints its version and detected board on the serial port (115200) at boot. If a button does not work on your device, a photo of this screen in an issue helps a lot (#8).
- **Go back in lists without PWR** (#12, idea by @Senshu-hiro2): short press B = next, hold B = previous (repeats while held). PWR still goes back. Works in the main menu, Settings, Skins, Trophies, Stats and the 2 Players game choice. Useful on the StickS3, where PWR cannot be read.
- **Cardputer**: the language screen now shows "Tab:change Enter:OK".

## Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.9.3.bin`: M5StickC Plus2 (tested)
- `AD-Arcade-M5StickCPlus-v1.9.3.bin`: M5StickC Plus (not tested on a real device yet)
- `AD-Arcade-M5StickS3-v1.9.3.bin`: M5StickS3 (v1.9.1 reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.9.3.bin`: Cardputer and Cardputer-ADV (not tested on a real device yet)
- `AD-Arcade-M5StackCore-v1.9.3.bin`: M5Stack Basic / Grey / Fire (experimental; the Plus2 build was reported working on a Grey and a Core2)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.3.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).
