# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

Firmware for the DAST-1 robot arm (host-side project: https://github.com/amirhpd/dast_1). It is a PlatformIO project targeting the **Arduino Nano 33 BLE Sense Rev2** (`nordicnrf52` platform, `nano33ble` board, Arduino framework). Licensed GPLv3.

## Commands

```bash
pio run                      # build
pio run -t upload            # flash the board
pio device monitor           # serial monitor (115200 baud, set via monitor_speed)
pio run -t clean
```

There is a single environment, `nano33ble`. Programming/debugging is meant to go through a CMSIS-DAP probe; the `debug_tool` / `upload_protocol = cmsis-dap` lines in `platformio.ini` are commented out, so uncomment them to use the probe instead of the default USB bootloader upload. There are no unit tests (`test/` only holds the PlatformIO template README).

Dependencies (`lib_deps`): `arduino-libraries/Servo`, `arduino-libraries/LiquidCrystal` (LCD code is currently commented out).

## Architecture

All firmware lives in `src/main.cpp`.

**Hardware mapping**
- Five hobby servos for joints 1–5 on pins 12, 11, 10, 9, 8 (`JOINT_n_PIN`), with power-on poses in `JOINT_n_START` (degrees, servo frame 0–180).
- Gripper is a DC motor driven by two direction pins (`GRIPPER_OPEN` = 7, `GRIPPER_CLOSE` = 6) with a limit switch on pin 5 (`GRIPPER_LIMIT`). `gripper_init()` drives it open until the limit switch reads HIGH, then sets `gripper_state = 0`. There is no serial command for the gripper yet.
- `LED_BUILTIN` is lit while the gripper homes and while a motion is executing.

**Serial protocol** (115200 baud, `Serial.setTimeout(1)`)
- Host sends one line of 5 comma-separated integer joint angles in the kinematic frame **-90..90** degrees, e.g. `10,-20,0,45,0`. Messages that don't split into exactly 5 fields are silently ignored.
- Each angle is converted to the servo frame with `corrector(x, a, b) + 90` (i.e. `x*a + b + 90`). Per-joint calibration constants are inline in `loop()`: joint 2 uses scale `0.7222` / offset `-5.0`, joint 3 is inverted (`-1.0`). Adjust calibration there, not in the host code.
- After motion completes the board replies with `F` followed by the original (uncorrected) command echoed back, e.g. `F10,-20,0,45,0`. The host uses this as the "finished" acknowledgement.

**Motion**: `reach_goal()` steps every joint by 1° per tick toward its goal for up to 180 ticks (all joints move simultaneously, `delay_` ms between ticks; currently called with 0). It is blocking — serial input is not processed during a move.
