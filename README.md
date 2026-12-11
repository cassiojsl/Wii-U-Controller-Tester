# Wii U Controller Tester

A controller tester for the Wii U, made for **Aroma**. It shows everything a controller sends in real time, so you can check the quality of every button, stick and sensor.

![Buttons tab](docs/preview/1_gamepad_buttons.png)

## Supported controllers

- Wii U GamePad
- Wii U Pro Controller
- Wii Remote and Wii Remote Plus (MotionPlus)
- Nunchuk
- Classic Controller and Classic Controller Pro. The console reports both models the same way, so a **Model** button on the GamePad screen switches the picture between them.
- GameCube controller (up to 4), through the official GameCube adapter for Wii U (USB). It shows the analog triggers from 0 to 255. For rumble, also plug in the adapter's gray cable.

## What you can test

| Tab | What it shows |
|-----|---------------|
| Buttons | Each button lights up when pressed, with a counter. Green = already tested. |
| Sticks | Position, range reached, maximum radius, **drift** (resting point) and **gate shape**: turn the stick along its edge and the app draws the outline and shows its roundness. Analog triggers on the original Classic and the GameCube controllers: the pull of each trigger, a lamp for the click at the end of the travel, and a marker showing where the click fired. The Classic Pro has digital L and R, so it shows no trigger part. |
| Motion | A cube with X, Y and Z axes that turns with the controller, gyroscope (°/s), accelerometer (g) and, on the GamePad, the **magnetometer**. |
| Pointer/Touch | The GamePad touch screen or the Wii Remote IR pointer. On the GamePad, the **screen test** fills the screen with solid colors (white, red, green, blue, gray, black and a rainbow) to find dead pixels: tap or A for the next color, B to leave. |
| Battery & Rumble | Battery level, rumble in three patterns (short, long and pulsing) and the **LEDs** of the Wii Remote and Pro Controller (turn each one on and off). |
| Sound | GamePad: the GamePad speakers (left/right, beep or sweep), the **volume slider**, the **headphone jack** and a **microphone meter**. Wii Remote: a beep on the **Wii Remote speaker**. |
| Camera | GamePad only: the live camera image, to check that it turns on and the picture is clean. |
| Data | Polling rate (Hz), sample count, raw values. |

The app shows **only the controller you are using**, nice and big. Press a button on another controller to switch.

## How to use it

- **Change tab:** tap the tabs on the GamePad screen, or, on any controller, hold B and press D-pad Right (Left goes back). On the GameCube controller, hold START for 3 seconds to exit.
- **Change controller:** press any button on the other controller, or tap its name at the top.
- **Reset counters / rumble:** buttons on the GamePad screen.
- **Music and sounds:** the music starts on, at a low volume (use the Music button at the top to turn it off). Buttons and tabs make a short, quiet sound.
- **Exit:** on the Buttons tab, hold HOME for 3 seconds (on the GameCube controller, hold START on any tab). A quick tap on HOME is only the button test: the exit notice appears after holding for 1 second, then counts 2 more seconds. On the other tabs, HOME opens the Wii U HOME Menu.

No controller button navigates the app, so you can test them all without moving away.

## Install

1. Download `WiiUControllerTester.wuhb` (GitHub *Actions* tab → latest build → *Artifacts*).
2. Copy it to `sd:/wiiu/apps/WiiUControllerTester.wuhb`.
3. Open it from the Wii U menu (Aroma).

## Build

Needs Docker. It uses the official devkitPro image:

```bash
scripts/docker-build.sh
```

Logic tests (on a computer, with g++):

```bash
make test
```

Preview the screens without a Wii U (needs SDL2, SDL2_image and SDL2_ttf):

```bash
make preview
```

The images go to `build/preview/`.

## Layout

```
src/core/      pure logic (tested on a computer)
src/platform/  controller reading (VPAD/KPAD) and app lifecycle
src/ui/        screens and drawing code (SDL2)
tools/         preview and helper scripts
tests/         logic tests
```

## Credits

[Galmuri](https://github.com/quiple/galmuri) font (Galmuri11 Bold and Regular, subset to the characters used; SIL Open Font License, in `romfs/fonts/OFL.txt`).

## License

Copyright (C) 2026 cassiojsl

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY. See the [LICENSE](LICENSE) file for the full text.

The Galmuri font keeps its own license (SIL Open Font License, see Credits).
