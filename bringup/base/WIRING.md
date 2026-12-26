# Wiring for `bringup/base`

All the wiring for the joint_1 test: NEMA17 + TMC2209, its AS5600 encoder, and a potentiometer for the target angle. It matches the final board, plus the potentiometer on A2, including the LF33 3.3 V rail and the pin protection (see README.md, "Pin protection", for why each part is there). Do the wiring with the 12 V supply switched off.

![Wiring diagram](wiring.svg)

The diagram is generated: to change it, update the `base` entry in `.claude/skills/wiring-diagram/scripts/diagram.py` (or ask Claude to use the `wiring-diagram` skill).

## Not shown in the diagram

- **TMC2209:** a StepStick-type module.
- **AS5600 magnet:** use a **diametric** magnet (magnetised across its diameter, not along its axis).
- **AS5600 at 3.3 V:** some AS5600 boards need a solder jumper or pad bridged for 3.3 V. Check your board's listing.
- **LF33CV:** TO-220, pins seen from the front with the legs down: 1 = IN, 2 = GND, 3 = OUT. Put a 100 nF capacitor from IN to GND and a 4.7–10 µF electrolytic from OUT to GND, both close to the regulator. Use an electrolytic, not a ceramic: the LF33 needs some ESR on its output to stay stable. Its input may take at most 16 V, which the 12 V supply respects. It powers the TMC2209 logic, the TCA9548A and the AS5600: tens of mA, so it stays cool without a heatsink.
- **Knob on the UNO Q:** the potentiometer stays on the UNO Q's own 3.3V pin (the `3V3` flags), so its full travel still reads −90…+90°.
- **Zeners:** BZX55C4V7 or 1N5230B (4.7 V, 0.5 W). The striped end (cathode) goes to the signal wire, the other end to GND. Place them close to the UNO Q, on the pin side of the 1 kΩ resistors.
- **Resistors:** ¼ W is enough everywhere.
- **With 12 V off** (e.g. while uploading over USB-C), the LF33 rail is off too: the encoder doesn't answer and the sketch prints a warning. That's expected; the series resistors keep the UNO Q from back-powering the modules.
- **UNO Q power:** the board runs from the 12 V supply through VIN (7–24 V). USB-C is only for uploading. They are diode-OR'd on the board (datasheet §4.3), so USB-C can stay plugged in while 12 V is on.
- **12 V supply size:** it now feeds the UNO Q as well as the motor. The UNO Q's 5 V rail can draw up to 3 A (about 15 W, or 1.3 A at 12 V) at peaks, so use a 12 V supply of at least 3 A.

## Before the first power-up

1. **Set the motor current.** With 12 V on and the motor not yet connected, turn the TMC2209's potentiometer until VREF (measured between that potentiometer and GND) reaches the right value. On common modules (BTT/FYSETC), VREF ≈ I_rms × 1.41. Use about 70 % of the motor's rated current: a 1.5 A motor gives about 1.0 A, so VREF ≈ 1.4 V. Check your module's documentation, because the formula depends on its sense resistors. Then switch 12 V off before you connect the motor.
2. **Find the ports.** Plug the UNO Q (USB-C) and the DAPLink into the PC, then run:
   ```bash
   arduino-cli board list
   ```
   The row named **Arduino UNO Q** is the upload port. The other `/dev/ttyACM*` row (usually with an empty board name) is the DAPLink, used by picocom. Both are `/dev/ttyACM*`, and which one gets `ttyACM0` can change after replugging, so check every time. For names that never change, use the paths from `ls -l /dev/serial/by-id/` instead.
3. **Power-up order** (in this folder):
   1. Keep 12 V off. Plug in USB-C: it powers the board for the upload.
   2. Upload the sketch:
      ```bash
      arduino-cli compile .
      arduino-cli upload -p <UNO Q port> .
      ```
   3. Open the serial output: `picocom -b 115200 <DAPLink port>`.
   4. Switch on 12 V. The board now runs from VIN, and you can unplug USB-C.
   5. Turn the knob to the middle (0°), and the base starts following it.
