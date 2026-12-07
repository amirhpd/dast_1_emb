# DAST-1 (embedded)

## About
* The firmware for the project [DAST-1](https://github.com/amirhpd/dast_1), a 6-DOF arm.
* Hardware: [Arduino UNO Q](https://docs.arduino.cc/hardware/uno-q/), **MCU side only** (STM32U585, Zephyr-based Arduino core).
* It is an Arduino sketch built with [`arduino-cli`](https://arduino.github.io/arduino-cli/). PlatformIO has no official UNO Q support.

| Joint | Drive | Range |
|---|---|---|
| joint_1 (base) | NEMA17 + TMC2209, direct drive | stepper |
| joint_2, joint_3 | DS51150 (12 V) | 270° servo |
| joint_4 | DS3240 | 270° servo |
| joint_5, joint_6 | MG996R | 180° servo |

Every joint has an AS5600 magnetic encoder. All of them sit behind a TCA9548A I2C multiplexer. The firmware uses the encoders only at boot (start pose) and for the `E` debug command. The ROS side does not receive encoder feedback yet.

## Wiring

All MCU pins use 3.3 V logic. They are 5 V tolerant, except A0/A1.

| UNO Q pin | Connects to |
|---|---|
| D0 (Serial1 RX) | USB-UART TX (DAPLink virtual serial port) |
| D1 (Serial1 TX) | USB-UART RX |
| D2 | TMC2209 STEP |
| D4 | TMC2209 DIR |
| D7 | TMC2209 EN (active LOW). Add a 10 kΩ pull-up to 3.3 V so the motor stays off until the firmware starts. |
| ~D3 | joint_2 servo signal (DS51150) |
| ~D5 | joint_3 servo signal (DS51150) |
| ~D6 | joint_4 servo signal (DS3240) |
| ~D9 | joint_5 servo signal (MG996R) |
| ~D10 | joint_6 servo signal (MG996R) |
| ~D11 | spare (reserved for a gripper) |
| SDA / SCL (D20 / D21) | TCA9548A SDA / SCL (100 kHz; add 4.7 kΩ pull-ups if the breakout has none) |
| D8 | TCA9548A RESET (optional; set `TCA_RESET_PIN = -1` if not wired) |
| TCA9548A channel 0…5 | AS5600 of joint_1…joint_6 |
| free | D12, D13, A0–A3 (A4/A5 are a second I2C bus) |

**TMC2209 (standalone mode, no UART):**
- MS1 = MS2 = 3.3 V → 1/16 microstepping.
- PDN_UART → GND.
- VIO → UNO Q 3.3 V.
- VM → 12 V, with a ≥ 100 µF capacitor close to the driver.
- Set the motor current with the VREF potentiometer before connecting the motor.

**Power:**
- 12 V rail: both DS51150 and the TMC2209's VM.
- 6 V rail: the DS3240 and both MG996R.
- UNO Q: USB-C or VIN (7–24 V).
- AS5600s and TCA9548A: 3.3 V from the UNO Q.
- **Connect all grounds together.** Never power servos from the UNO Q.

**USB-UART:** the PC talks to the MCU through D0/D1. Any 3.3 V USB-UART adapter works, for example the virtual serial port of a CMSIS-DAP/DAPLink probe. Wire adapter TX → D0, adapter RX → D1, and GND → GND. Leave the adapter's power pin unconnected.

## Build and upload

The UNO Q's USB-C is wired to the Linux side (MPU). Flashing the MCU goes through it: `arduino-cli upload` runs OpenOCD on the board via adb. Linux is used only for flashing; the robot's serial link does not go through it.

One-time setup:

```bash
arduino-cli core update-index
arduino-cli core install arduino:zephyr
arduino-cli lib install Servo AccelStepper
```

Build and upload (run in the repo root; the board is set in `sketch.yaml`):

```bash
arduino-cli compile .
arduino-cli board list                 # find the UNO Q port
arduino-cli upload -p <port> .
```

If the upload fails, try a different core version (`arduino-cli core install arduino:zephyr@<version>`). You can also try static linking: `-b arduino:zephyr:unoq:link_mode=static,wait_linux_boot=no`. `sketch.yaml` already sets `wait_linux_boot=no`, so the sketch starts without waiting for Linux to boot.

**Pin versions:** once a combination works, record it in `sketch.yaml` as a profile, then build with `--profile unoq`:

```yaml
profiles:
  unoq:
    fqbn: arduino:zephyr:unoq
    platforms:
      - platform: arduino:zephyr (<version from `arduino-cli core list`>)
    libraries:
      - Servo (<version from `arduino-cli lib list`>)
      - AccelStepper (<version>)
```

Unit tests of the pure logic (protocol, joint math) run on the PC:

```bash
make -C tests
```

## Serial protocol

115200 baud on D0/D1.

| Direction | Message | Meaning |
|---|---|---|
| host → MCU | `0,-15,30,0,10,0` | Six integer joint angles in degrees (joint_1…6), each limited to −90…90. No terminator is needed: the message ends after 3 ms of silence or at `\n`. Anything else is ignored. A new command replaces the current target, even mid-move. |
| MCU → host | `F0,-15,30,0,10,0` | Sent once when the commanded move is finished. It echoes the (clamped) command. |
| host → MCU | `E` | Debug: read the encoders. |
| MCU → host | `E…` and `R…` | The six encoder angles in degrees, then the six raw values (0…4095, or −1 if unreadable). |
| MCU → host | `# …` | Status and warnings. ROS ignores them. |

D0/D1 is also the Zephyr system console, so Zephyr's boot messages appear on this line after a reset. ROS ignores them.

At boot every joint moves slowly to 0° (the home pose ROS assumes).

Test by hand: `picocom -b 115200 /dev/ttyACM0` (use the adapter's port).

## Calibration

All values are in `src/config.h`.

1. **Servos:** for each joint, check that `0,0,0,0,0,0` puts it at its mechanical zero. Then adjust:
   - `zero_offset_deg` if the zero is off;
   - `dir` if the joint turns the wrong way;
   - `min_us` / `max_us` from the servo's datasheet.
2. **Stepper:** flip `STEPPER_DIR_INVERT` if joint_1 turns the wrong way.
3. **Encoders:**
   1. Put the arm in the home pose.
   2. Send `E`, then copy the `R` values into `ENC_ZERO_RAW`.
   3. Move each joint in the positive direction and send `E` again. If the angle went negative, set that joint's `ENC_DIR` to `-1`.
   4. Set `ENCODERS_CALIBRATED = true`.

   Until step 4, the firmware assumes the arm is at home at power-on. **Place it there by hand before switching on**, otherwise the servos jump.

## License
This project is licensed under the GPLv3 License.
