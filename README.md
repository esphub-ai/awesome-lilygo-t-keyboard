# LILYGO T-Keyboard projects

[![Four LCD keys showing animated characters, a music scene and games](projects/quartet/images/quartet.gif)](projects/quartet/)

**[Quartet 2](projects/quartet/)** turns the four physical display keys into a tiny arcade. Pass a star from one character to the next with the dial, find your way through a maze across all four screens, or challenge a friend to tug-of-war.

[Quartet 2 on EspHub](https://esphub.ai/projects/quartet-2) · [Controls and games](projects/quartet/) · [中文玩法](projects/quartet/README.zh-CN.md) · [Releases](https://github.com/esphub-ai/awesome-lilygo-t-keyboard/releases)

## Supported Boards

| Board ID | Hardware | SoC | Flash | PSRAM |
|---|---|---|---|---|
| [lilygo/t-keyboard-s3-pro](https://esphub.ai/boards/lilygo/t-keyboard-s3-pro) | LILYGO T-Keyboard-S3-Pro V1.1 | ESP32-S3 | 16 MiB quad | 8 MiB octal |

Use a single unit with four GC9107 screens and the rotary encoder in the fifth slot. The five-screen and magnetically linked layouts are unsupported. Quartet replaces the keyboard application while it runs. It leaves the STM32 firmware alone.

## Projects (1)

| Project | Slug | Board | EspHub project ID |
|---|---|---|---|
| [Quartet 2](projects/quartet/) | quartet | lilygo/t-keyboard-s3-pro | `304560df-358d-4c84-92e6-c3f7b7497dea` |

## Build the EspHub app

Use Node.js 24 and an ESP-IDF v5.5.4 shell. The build script fetches the EspHub SDK version pinned in [sdk.version](sdk.version).

```sh
npm run validate
npm test
python3 scripts/build.py --project quartet --out dist
cd dist/quartet/lilygo_t-keyboard-s3-pro
sha256sum -c app.sha256
```

The resulting `app.bin` needs an EspHub Launcher installation. It contains no bootloader or partition table. Use EspHub to install it in the active layout. Keep a full flash backup before changing layouts. For the standalone USB firmware and its source, see [Releases](https://github.com/esphub-ai/awesome-lilygo-t-keyboard/releases).

## Return to EspHub Bootloader

On an EspHub installation, send `bootloader_enter` through EspHub while the device is connected to return to the Launcher. Holding the dial in Quartet returns to the scene carousel.
