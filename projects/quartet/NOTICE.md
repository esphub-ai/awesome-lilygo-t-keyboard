# Hardware references and licenses

Quartet is an original C++ project. The board interface follows the published pin assignments and STM32 register protocol for the rotary version of the [LILYGO T-Keyboard-S3-Pro](https://github.com/Xinyuan-LilyGO/T-Keyboard-S3-Pro/tree/3347b02e986c8221ae5b33645a9bae1b2c4bd2f0).

- The two-write chip-select sequence and key mapping follow [LILYGO's driver](https://github.com/Xinyuan-LilyGO/T-Keyboard-S3-Pro-Library/blob/a536442dbd1c10d2c12cb6364f8c1745f7843589/src/TKeyboardS3Pro.cpp). See [LILYGO-license.txt](LILYGO-license.txt) for its MIT license.
- GC9107 initialization values in main.cpp follow [LovyanGFX Panel_GC9A01.hpp](https://github.com/lovyan03/LovyanGFX/blob/6b09d5c3bec906ad1b4b736ef5bb0060f097cdf9/src/lgfx/v1/panel/Panel_GC9A01.hpp). See [LovyanGFX-license.txt](LovyanGFX-license.txt) for the upstream notices.
