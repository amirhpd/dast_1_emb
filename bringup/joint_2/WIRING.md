# Wiring for `bringup/joint_2`

All the wiring for the joint_2 (shoulder) test: the DS51150 servo behind a PC817C optocoupler, its AS5600 encoder on mux channel 1, and the potentiometer for the target angle. It matches the final board, including the LF33 3.3 V rail and the pin protection (see README.md, "Pin protection", for why each part is there). If the base circuit (`bringup/base`) is already built, keep it: this test only adds the servo and a second AS5600 on SD1/SC1. The sketch keeps the TMC2209 switched off, so the base is unpowered and turns freely during this test. Do the wiring with the 12 V supply switched off.

![Wiring diagram](wiring.svg)

The diagram is generated: to change it, update the `joint_2` entry in `.claude/skills/wiring-diagram/scripts/diagram.py` (or ask Claude to use the `wiring-diagram` skill).

## Not shown in the diagram

- **Servo leads:** servo cables are usually brown or black = GND, red = V+, orange, yellow or white = signal. Check your DS51150's label or listing before connecting.
- **PC817C optocoupler:** the dot or notch marks pin 1. Pins: 1 = anode (A), 2 = cathode (K), 3 = emitter (E), 4 = collector (C). The MCU only lights its LED (about 5 mA through 390 Ω), so a fault on the servo wire can't reach D3. The output (emitter) is powered from the UNO Q's 5V pin and gives the servo a signal of about 4.5 V. Wired this way the signal is not inverted, and the servo sees no pulses while the UNO Q is off or resetting.
- **Optocoupler timing:** the PC817 switches in a few µs, which shifts the servo's pulse width slightly. The servo zero calibration below absorbs it.
- **LF33CV, zeners, resistors:** as in `bringup/base/WIRING.md`. If the base circuit is already built, the LF33 rail and the encoder resistors are already there.
- **12 V supply size:** the DS51150 can draw about 8 A at stall at 12 V (retailer spec, not an official datasheet). With the stepper and the UNO Q on the same supply, use a 12 V supply of **at least 10 A**, and thick wires (about 1 mm², 18 AWG) from the supply to the servo.
- **1000 µF capacitor:** electrolytic, rated 25 V or more, across the servo's V+ and GND close to the servo. Its − side (the striped side) goes to GND. It covers the current peaks when the servo starts.
- **AS5600 magnet:** a **diametric** magnet on the joint's axis of rotation (not on the servo motor), centred over the chip.
- **AS5600 at 3.3 V:** some AS5600 boards need a solder jumper or pad bridged for 3.3 V. Check your board's listing.
- **UNO Q power:** as for the base: the board runs from the 12 V supply through VIN, and USB-C is only for uploading.

## Before the first power-up

1. **Find the ports.** Plug the UNO Q (USB-C) and the DAPLink into the PC, then run:
   ```bash
   arduino-cli board list
   ```
   The row named **Arduino UNO Q** is the upload port. The other `/dev/ttyACM*` row is the DAPLink, used by picocom. Which one gets `ttyACM0` can change after replugging, so check every time, or use the fixed names from `ls -l /dev/serial/by-id/`.
2. **First time only:** leave the arm off the servo horn, or keep clear of it. Until joint_2 is calibrated, the servo jumps to 0° (its middle) as soon as 12 V comes on.
3. **Power-up order** (in this folder):
   1. Keep 12 V off. Plug in USB-C: it powers the board for the upload.
   2. Upload the sketch:
      ```bash
      arduino-cli compile .
      arduino-cli upload -p <UNO Q port> .
      ```
   3. Open the serial output: `picocom -b 115200 <DAPLink port>`.
   4. Switch on 12 V. The board now runs from VIN, and you can unplug USB-C.
   5. Turn the knob to the angle the sketch prints (`# turn the knob to X deg to start`), and the joint starts following it.

## Calibration

All values are in `libraries/dast/src/dast/config.h`. For joint_2, the servo is `SERVO_CAL[0]` and the encoder is index 1 of `ENC_ZERO_RAW`, `ENC_DIR` and `ENC_CALIBRATED`. The DS51150 is too stiff to turn by hand, so calibrate with power on, using the knob. Compare with RViz: `ros2 launch description display.launch.py` in dast_1.

1. **Horn position:** at the first power-up the servo goes to 0°. Mount the horn and arm so the joint is roughly at the pose RViz shows for joint_2 = 0.
2. **Servo direction:** turn the knob up. The joint must move the way RViz moves when you increase joint_2. If not, set `SERVO_CAL[0].dir = -1` and upload again.
3. **Servo zero:** turn the knob until the joint is exactly at the RViz zero pose. Note `target=`, then set `SERVO_CAL[0].zero_offset_deg = dir × target` (add it to the old value if that wasn't 0). Upload again.
4. **Encoder:** turn the knob to 0 (the joint is now at its zero pose) and note `raw=`:
   - put it in `ENC_ZERO_RAW[1]`;
   - if `enc` goes down when the knob goes up, set `ENC_DIR[1] = -1`;
   - set `ENC_CALIBRATED[1] = true`, and upload again.
5. **Check:** at rest, `enc` should match `servo` within about 2° across −90…+90. If the gap grows with the angle, the servo's scale is off: adjust `range_deg` (270) or `min_us` / `max_us`. Once calibrated, the sketch reads the joint's real angle at boot, so the servo no longer jumps at power-up.
