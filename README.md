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
| D7 | TMC2209 EN (active LOW). Add a 10 kΩ pull-up to the LF33 rail so the motor stays off until the firmware starts. |
| ~D3 | joint_2 servo signal (DS51150), through an optocoupler |
| ~D5 | joint_3 servo signal (DS51150), through an optocoupler |
| ~D6 | joint_4 servo signal (DS3240), through an optocoupler |
| ~D9 | joint_5 servo signal (MG996R), through an optocoupler |
| ~D10 | joint_6 servo signal (MG996R), through an optocoupler |
| ~D11 | spare (reserved for a gripper) |
| SDA / SCL (D20 / D21) | TCA9548A SDA / SCL (100 kHz; add 4.7 kΩ pull-ups if the breakout has none) |
| D8 | TCA9548A RESET (optional; set `TCA_RESET_PIN = -1` if not wired) |
| TCA9548A channel 0…5 | AS5600 of joint_1…joint_6 |
| A2 | Bring-up only: potentiometer wiper (see below) |
| free | D12, D13, A0, A1, A3 (A4/A5 are a second I2C bus) |

**TMC2209 (standalone mode, no UART):**
- MS1 = MS2 = 3.3 V → 1/16 microstepping.
- PDN_UART → GND.
- VIO → LF33 rail.
- VM → 12 V, with a ≥ 100 µF capacitor close to the driver.
- Set the motor current with the VREF potentiometer before connecting the motor.

**Power:**
- 12 V rail: both DS51150 and the TMC2209's VM.
- 6 V rail: the DS3240 and both MG996R.
- UNO Q: VIN (7–24 V) from the 12 V rail. USB-C is only for uploading; it is diode-OR'd with VIN on the board, so both may be connected at once.
- LF33 rail: an LF33CV regulator fed from the 12 V rail (100 nF on its input, a 4.7–10 µF electrolytic on its output) powers the AS5600s, the TCA9548A and the TMC2209 logic (VIO, MS1, MS2, EN pull-up). This keeps a wiring fault on those modules away from the UNO Q's own 3.3 V supply. The potentiometer stays on the UNO Q's 3.3V pin, because that is also the reference for its analog reading.
- **Connect all grounds together.** Never power servos from the UNO Q.

**Pin protection:** an earlier UNO Q died when 12 V reached D3: the pin connects straight to the MCU, with no protection on the board. Every MCU pin that leaves the board is now protected:

| Lines | Protection | Against |
|---|---|---|
| Servo signals (D3, D5, D6, D9, D10) | PC817C optocoupler: MCU pin → 390 Ω → LED (pin 1), LED cathode (pin 2) → GND; collector (pin 4) → UNO Q 5V; emitter (pin 3) is the output, with 1 kΩ to GND and 470 Ω in series to the servo. Non-inverting. | 12 V on the servo wire: the MCU only drives the LED and never touches the servo side. The 470 Ω / 1 kΩ pair keeps the transistor within its 6 V emitter–collector rating. |
| STEP, DIR, EN (D2, D4, D7) | 4.7 V zener (BZX55C4V7 or 1N5230B) from the pin to GND, then 1 kΩ in series | 12 V from the TMC2209 module, e.g. a module plugged in backwards. A resistor alone does not protect a 5 V-tolerant pin (it has no clamp diode), so the zener holds the pin below 5 V. |
| D8, SDA, SCL | 1 kΩ on D8, 100 Ω on SDA and SCL | Back-powering the modules while 12 V (and so the LF33 rail) is off. Larger resistors would break I2C. These lines rely on the LF33 rail staying separate from 12 V. |
| A2 (knob) | 1 kΩ in series | Small faults on the knob wiring. |

Keep 12 V wiring physically apart from the LF33 rail and the signal wires, and use connectors that can't be plugged in the wrong way where possible.

**USB-UART:** the PC talks to the MCU through D0/D1. Any 3.3 V USB-UART adapter works, for example the virtual serial port of a CMSIS-DAP/DAPLink probe. Wire adapter TX → D0, adapter RX → D1, and GND → GND. Leave the adapter's power pin unconnected.

## Build and upload

The UNO Q's USB-C is wired to the Linux side (MPU). Flashing the MCU goes through it: `arduino-cli upload` runs OpenOCD on the board via adb. Linux is used only for flashing; the robot's serial link does not go through it.

Every sketch has a `sketch.yaml` with a default profile. The profile pins the board options (`wait_linux_boot=no`: start without waiting for Linux to boot), the core and library versions, and the shared local library `libraries/dast`. On the first build, arduino-cli downloads the pinned versions by itself. To change a version, edit the main `sketch.yaml` and the ones in `bringup/` together.

Build and upload the main firmware (in the repo root):

```bash
arduino-cli compile .
arduino-cli board list                 # find the UNO Q port
arduino-cli upload -p <port> .
```

If the upload fails, try another `arduino:zephyr` version in the profiles. You can also try static linking: `link_mode=static` in the profile's `fqbn`.

### Project layout

| Path | What |
|---|---|
| `dast_1_emb.ino` | Main firmware (ROS serial protocol, all six joints) |
| `libraries/dast/src/dast/` | Shared code: `config.h` (pins, calibration), `core/` (protocol, joint math), hardware wrappers |
| `bringup/<part>/<part>.ino` | Bring-up tests, one part of the arm at a time, using the same shared code and wiring |
| `tests/` | Host unit tests of `core/` |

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

## Bring-up tests

Use these to test each part while the arm is being built. Each one uses the final wiring. A potentiometer gives the target angle instead of ROS: outer legs to 3.3 V and GND, middle leg (wiper) to **A2**. Full knob travel is −90…+90°.

| Sketch | Tests |
|---|---|
| `bringup/base` | joint_1: NEMA17 + TMC2209 and its AS5600 (mux channel 0) |
| `bringup/joint_2` | joint_2: DS51150 servo on D3 and its AS5600 (mux channel 1). Only this servo is driven; the TMC2209 is kept off |

```bash
cd bringup/base
arduino-cli compile .
arduino-cli upload -p <port> .
picocom -b 115200 /dev/ttyACM0
```

After power-on the motor holds still. Turn the knob to the angle the sketch prints (0° until the encoders are calibrated), and the base then follows the knob. It prints `knob`, `target`, `stepper` (counted steps) and `enc` / `raw` (encoder) about four times per second. Printing and encoder reads pause the stepper briefly, so a little stutter is expected.

`bringup/joint_2` works the same way and prints `knob`, `target`, `servo` (commanded angle), `us` (pulse width) and `enc` / `raw`. Each folder has a `WIRING.md` with its wiring diagram, power-up order and calibration steps. For joints 3–6, copy `bringup/joint_2`, rename the folder and `.ino`, and change `JOINT_NUM`.

## Calibration

All values are in `libraries/dast/src/dast/config.h`.

1. **Servos** (one joint at a time with its bring-up sketch, e.g. `bringup/joint_2`; steps in its `WIRING.md`): check that 0° puts the joint at its RViz zero pose. Then adjust:
   - `zero_offset_deg` if the zero is off;
   - `dir` if the joint turns the wrong way;
   - `min_us` / `max_us` from the servo's datasheet.
2. **Stepper:** flip `STEPPER_DIR_INVERT` if joint_1 turns the wrong way.
3. **Encoders** (one joint at a time; joint_1 can use `bringup/base`, which prints `raw=`):
   1. **Direction:** move the joint in its positive direction (the direction RViz turns when you increase the joint value in `ros2 launch description display.launch.py`). If the encoder angle goes down, set that joint's `ENC_DIR` to `-1`. joint_1 is already measured: `-1`.
   2. **Zero:** with 12 V **off** (board on USB-C, so the motor turns freely by hand), put the joint in the pose RViz shows for joint value 0. Read the raw value (`raw=` in a bring-up sketch, or the `R` line after sending `E` to the main firmware), and write it into that joint's `ENC_ZERO_RAW`.
   3. Set that joint's `ENC_CALIBRATED` to `true` and upload again.
   4. **Check:** at rest, the encoder angle (`enc=`) should now match the joint angle (`stepper=` for joint_1, or the commanded angle) within about 1°, and RViz shows the same pose at that value.

   A joint that is not calibrated is assumed to be at 0° at power-on. **Place it there by hand before switching on**, otherwise it moves from a wrong start.

## License
This project is licensed under the GPLv3 License.
