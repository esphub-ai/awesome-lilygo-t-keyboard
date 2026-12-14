# Quartet 2

[中文玩法](README.zh-CN.md) · [Supported board and build instructions](../../README.md)

![Tangerine, Pip, Miso and Mochi](images/cover.png)

Tangerine, Pip, Miso and Mochi each live under one of the four keys. Turn the dial to pass the star. Tap a character for a smile, hold for heart eyes, or press two keys together for a celebration. Try tapping a character during fireworks or at the campfire.

## Start playing

1. Click the dial. Turn it to browse five **PLAY** pages followed by five **SHOW** pages.
2. Press the screen you want. A selected scene stays put. The game saves high scores locally.
3. Click the dial again for the menu, or hold for 0.75 seconds to resume the 18-second scene rotation.

![Game selection on four keys](images/menu.png)

If your dial is on the left, hold the outer two keys together for 2.3 seconds during a scene. The display and key mapping rotate together. Quartet remembers the orientation after a restart.

## Game guide

| Page | Key 1 | Key 2 | Key 3 | Key 4 |
|---|---|---|---|---|
| 1 | **STAR** Tap the gold frame. | **ECHO** Repeat the sequence. | **DUET** Press both stars at once. | **GO** Wait for green, then tap. |
| 2 | **DROP** Catch the falling star. | **JUMP** Clear the red obstacle. | **BEAT** Tap as the dot hits the ring. | **DIAL** Stop the pointer in green. |
| 3 | **DARK** Toggle neighboring lights to turn them all off. | **SORT** Swap pairs into ascending order. | **CODE** Cycle digits using the hints. | **SUM** Choose two numbers that add up to the target. |
| 4 | **PONG** Turn the dial to move the paddle. | **SNAKE** Collect hearts and wrap around edges. | **MAZE** Reach the bottom right. Hold to keep moving. | **STACK** Drop each block onto the last. |
| 5 | **CUPS** Track the hidden ball. | **PAIRS** Turn the dial to switch rows and match faces. | **DASH** Alternate the outer keys to sprint. | **TUG** Two players each take a pair of keys and race to pull the mark their way. |

![A maze spanning all four LCD keys](images/maze.png)

In **SNAKE** and **MAZE**, read the keys from left to right as **← ↑ ↓ →**. Turn the dial during **STAR** or **ECHO** to change the pace.

## Scenes

![Disco scene](images/disco.png)

| Page | Key 1 | Key 2 | Key 3 | Key 4 |
|---|---|---|---|---|
| 1 | HOME | REEF | SNOW | RAIN |
| 2 | ORBIT | DISCO | SUSHI | TRAIN |
| 3 | BLOOM | SPOOK | BEACH | MOON |
| 4 | BOOM | CAFE | FLOAT | PIXEL |
| 5 | PETAL | SKATE | CAMP | DREAM |

## Hardware and firmware

One T-Keyboard-S3-Pro, four 128 × 128 GC9107 panels and a knob. Play works offline. The EspHub SDK uses saved Wi-Fi networks for remote management. The app stores scores and orientation in the `quartet` NVS namespace.

The ESP32-S3 renders one screen at a time. It writes chip select twice through the STM32, drawing and packing changed pixels during the two wait intervals. It uses a 20 MHz SPI bus and a single internal DMA buffer. The renderer merges windows when sending the extra pixels costs less than setting up another window.

These previews come from the actual C++ renderer running on a host. The standalone USB firmware was tested on a physical unit. The native ESP-IDF integration has separate display, input, storage and Wi-Fi initialization and has not been tested on hardware.

See [hardware references and licenses](NOTICE.md).
