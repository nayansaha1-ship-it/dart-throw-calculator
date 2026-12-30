# Dart angle on the M5StickC Plus2

The calculator running on its own small device. It works out the angle, reads its own gyro and shows both on its built-in screen. No phone, Wi-Fi, internet or login.

It has been compiled, its angles match the web app, and its screens and tilt maths were tested in simulation. It has not yet been run on a real device.

## Install

You need the M5StickC **Plus2** (not the older M5StickC or Plus), a USB-C **data** cable, and a computer with Chrome or Edge. iPads and iPhones can't install it.

1. Download `dart-stick-plus2.bin` from this folder.
2. Connect the device to the computer. Hold button C for 2 seconds if it is off.
3. Open https://espressif.github.io/esptool-js/ in Chrome.
4. Under Program, keep the baud rate offered, click Connect and choose the USB serial port.
5. Set Flash Address to `0x0`, choose `dart-stick-plus2.bin`, and click Program.
6. When it finishes, unplug the device and hold button C for 2 seconds to switch it on.

This replaces the demo program that comes on the device.

If no port appears, try another cable first. Then install the CH9102 (CP34X) driver from the [M5StickC Plus2 page](https://docs.m5stack.com/en/core/M5StickC%20PLUS2).

## Buttons

Front is the large button below the screen. B and C are the small side buttons, and C is also the power button.

| Where | Button | What it does |
|---|---|---|
| Aim screen | Front | Open settings |
| Aim screen | B | Set target direction (for side wind) |
| Aim screen | Hold C | Switch off |
| Settings | Front | Next page |
| Settings | Hold front | Save and go back to aiming |
| Settings | B / C | More / less, hold to go faster |

Let go of C when "Bye" shows. It also switches off after 4 minutes without use.

## First use

1. Press Front until you reach **Set level**. Lay the device flat on a level table, screen up, and press B.
2. Open settings again and set your **Throwing speed**. If you don't know it, enter your **Farthest throw** on flat ground instead.
3. Check it: point the top edge (the end away from the USB port) upwards. The number must go up. If it goes down, change **Pointing end**.

## Use

1. Hold the device along your throwing line, with the top edge towards the target.
2. Tilt it until the screen turns green and it beeps. That is within 1 degree of the calculated angle.
3. Remember how that feels, put the device down, then throw.

For side wind, point it straight at the target and press B. It then tells you to turn left or right. The device has no compass, so this direction drifts over a few minutes: press B again before each throw.

Don't fix the device to the dart. Throw only when nobody is near the target or in front of you.

## Build it yourself

With [PlatformIO](https://platformio.org/): run `pio run -t upload` in this folder.

| File | Purpose |
|---|---|
| `src/dart.h` | Flight maths, the same model as the web app |
| `src/tilt.h` | Combines gyro and accelerometer into a steady angle |
| `src/menu.h` | Settings pages |
| `src/ui.h` | Screen drawing |
| `src/main.cpp` | Buttons, sensor, saving and power |
