# AD Arcade v1.9.4

Fixes from the GitHub issues (thanks @Senshu-hiro2 for the detailed reports, photos and patches).

- **Ember Pinball flippers follow the real buttons** (#16): each flipper is now driven by the button on its side of the screen. Before, B was always the left flipper, which was crossed on the M5Stack (A on the left) and on the StickC Plus2 (M5 button on the left). The on-screen labels ("A B flippers", "HOLD ... LAUNCH") now match the device. M5Stack: A = left flipper, B = right flipper and launch, C = pause. StickC Plus2: A = left flipper, B = right flipper and launch. StickS3 and Cardputer: unchanged. Flipped screen (Settings > Screen) swaps them too.
- **M5Stack menu direction** (#16): with A, B and C in a row, B (middle) now goes left (previous) and C (right) goes right (next). Holding B repeats.
- **Menu title no longer overlaps the counter** (#16): "AD ARCADE" is now centred between the battery and the "25/25" counter.
- **Daily challenge on devices without a clock chip** (#14): on the StickS3, Cardputer and other devices without an RTC, the date you set (first-boot setup or Settings > Date) now keeps running until the device is switched off. The daily challenge asks for the date when it is unknown, instead of showing "No clock on this device".
- **Device name** (#11, idea by @Senshu-hiro2): the intro now shows the detected device ("WELCOME - M5STICKS3 EDITION"...) instead of always "M5STICKC PLUS2". The Input test screen and the serial boot line show it too.
- **Libraries updated** (#17): all builds now use M5GFX 0.3.1 and M5Unified 0.3.1.

## Downloads
Flash the bin for your device at address `0x0`:
- `AD-Arcade-M5StickCPlus2-v1.9.4.bin`: M5StickC Plus2 (reference device; earlier versions tested on it, v1.9.4 checked in the PC test harness)
- `AD-Arcade-M5StickCPlus-v1.9.4.bin`: M5StickC Plus (not tested on a real device yet)
- `AD-Arcade-M5StickS3-v1.9.4.bin`: M5StickS3 (earlier versions reported working by a tester)
- `AD-Arcade-M5Cardputer-v1.9.4.bin`: Cardputer and Cardputer-ADV (not tested on a real device yet)
- `AD-Arcade-M5StackCore-v1.9.4.bin`: M5Stack Basic / Grey / Fire (experimental; earlier versions reported working on a Grey and a Core2)

Example: `esptool.py --chip esp32 write_flash 0x0 AD-Arcade-M5StickCPlus2-v1.9.4.bin` (use `--chip esp32s3` for the StickS3 and the Cardputer).
