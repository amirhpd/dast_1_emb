# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

Firmware for the 6-DOF DAST-1 arm. The host-side ROS 2 project is `../dast_1` (https://github.com/amirhpd/dast_1).

- **Board:** Arduino UNO Q, MCU side only (STM32U585, `arduino:zephyr` core). The Linux side (MPU) is used only for flashing.
- **Toolchain:** an `arduino-cli` sketch. The repo root is the sketch folder, so `dast_1_emb.ino` must keep the folder's name.
- **Shared code:** all firmware code except the sketches lives in the local Arduino library `libraries/dast/src/dast/`. Sketches include `<dast.h>` first (that is how arduino-cli finds the library), then `<dast/...>`.
- **Sketches:** the main firmware `dast_1_emb.ino`, and bring-up tests in `bringup/<part>/<part>.ino` (one part at a time, final wiring, potentiometer on A2 instead of serial commands). Bring-up sketches share `dast/bringup_knob.h` (knob reading and arming) and drive only their own joint (`ServoJoints::begin(start, mask)`). `bringup/joint_2` is the template for joints 3–6: copy it and change `JOINT_NUM`.
- **`sketch.yaml` (one per sketch):** a default profile pins the FQBN, core and library versions and adds `libraries/dast` via `dir:`. The core needs `Arduino_RouterBridge` and its dependencies listed, even unused. Keep all `sketch.yaml` files in sync.
- **No PlatformIO:** there is no official UNO Q support.

README.md has the wiring table, protocol table and calibration steps. Keep it in sync with `libraries/dast/src/dast/config.h`.

## Commands

```bash
arduino-cli compile .              # in the repo root or a bringup/<part> folder; uses the sketch.yaml profile
arduino-cli upload -p <port> .     # port from `arduino-cli board list`; flashes via the MPU (adb + OpenOCD)
make -C tests                      # host unit tests of libraries/dast/src/dast/core (g++, no dependencies)
picocom -b 115200 /dev/ttyACM0     # host serial link (USB-UART adapter on D0/D1), not the UNO Q USB-C
```

The first build downloads the pinned core and libraries.

## Architecture

Paths below are in `libraries/dast/src/dast/`.

- **`core/`:** pure C++ with no Arduino headers, so `tests/` can build it with g++ on the PC. Put protocol and math logic here, with tests.
  - `protocol.*`: `LineAssembler`, `parseCommand`, and the formatters.
  - `joint_math.*`: degrees ↔ servo µs, steps and AS5600 raw.
- **`config.h`:** the single place for pins, per-joint servo calibration (`SERVO_CAL`), stepper constants, and encoder zeros and directions.
- **Hardware wrappers:**
  - `encoders.*`: AS5600 behind a TCA9548A. Mux channel i is joint_(i+1).
  - `servo_joints.*`: joints 2–6, speed-limited ramp in 10 ms ticks.
  - `stepper_joint.*`: joint_1, AccelStepper DRIVER mode.
- **`dast_1_emb.ino`:**
  - `setup()`: enables the stepper first and waits `STEPPER_SETTLE_MS` (the rotor snaps a few degrees when energised), then seeds the start pose from the encoders, per joint, only where `ENC_CALIBRATED[j]` is true (others start at 0°). Then it ramps slowly to home (all 0°).
  - `loop()`: non-blocking. It must keep calling `stepper.run()` often, so no blocking I2C or delays during motion. Encoders are read only at boot and on `E`.

### Contract with dast_1 (`src/controller/src/hw_interface.cpp` there)

- **Command:** the host sends 6 comma-separated integer degrees (joint_1…6, each −90…90) with **no terminator**. A message ends after `MSG_IDLE_MS` of silence or at `\n`.
- **Reply:** the firmware sends `F<6 values>` once the move is finished. The host uses those values as joint state.
- **Other lines:** lines not starting with `F` (`#`, `E`, `R`) are ignored by the host.
- **Home:** the host assumes all joints are at 0° on activation.
- **Changing the contract:** change both repos together.

## Notes

- **Hardware status:** nothing is built yet, so pins and calibration values are first guesses.
- **`HOST_SERIAL` (`Serial1`):** in the core's variant overlay (`~/.arduino15/packages/arduino/hardware/zephyr/<ver>/variants/arduino_uno_q_stm32u585xx/`), `Serial1` is `usart1` = D0/D1. Plain `Serial` is the Linux router link, not the PC. `usart1` is also the Zephyr console, so boot messages show up on the host line; the host ignores lines not starting with `F`.
- **Servo pulses (`servo_pwm.*`):** hardware timers, not the Servo library. The Servo library on Zephyr makes pulses in software from a 4 µs timer interrupt; other interrupts (serial, I2C) shifted them by a few µs and the servos ticked. `ServoPwm::begin()` lets `analogWrite()` connect each pin to its timer, then reprograms TIM1/TIM3/TIM4 registers (ST LL API) to 50 Hz with 0.4 µs steps. It checks the timer clock (160 MHz) from what the core programmed and refuses to start otherwise. Servo pins must be D3, D5, D6, D9 or D10, and nothing may call `analogWrite()` on them afterwards. `degToServoUs()` does the clamping.
- **`wait_linux_boot=no`** in `sketch.yaml` starts the sketch without waiting for Linux to boot.
- **Wiring diagrams:** `bringup/<part>/wiring.svg` is generated by the project skill `.claude/skills/wiring-diagram` (`scripts/diagram.py <part>`: one table entry per part, part blocks in `scripts/parts.py`). Regenerate it, never hand-edit it, when that part's wiring changes.
- **`todo_6dof.md`:** an older plan for the Nano 33 BLE. This rewrite supersedes it.
