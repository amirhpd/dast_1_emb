# Wiring for `bringup/base`

All the wiring for the joint_1 test: NEMA17 + TMC2209, its AS5600 encoder, and a potentiometer for the target angle. It matches the final board, plus the potentiometer on A2. Do the wiring with the 12 V supply switched off.

![Wiring diagram](wiring.svg)

## Parts

- UNO Q
- DAPLink probe (serial link to the PC)
- TMC2209 module (StepStick type)
- NEMA17 stepper motor
- 12 V supply, plus a 100 µF electrolytic capacitor (rated 25 V or more)
- 10 kΩ resistor
- TCA9548A board
- AS5600 board, with a diametric magnet on the end of the motor shaft
- 10 kΩ linear potentiometer

## 1. DAPLink → UNO Q (serial to the PC)

| DAPLink | UNO Q |
|---|---|
| TX | D0 |
| RX | D1 |
| GND | GND |
| 3.3 V / 5 V | leave unconnected |

## 2. TMC2209 module

| TMC2209 pin | Connect to |
|---|---|
| STEP | UNO Q D2 |
| DIR | UNO Q D4 |
| EN | UNO Q D7, **plus a 10 kΩ resistor from EN to 3.3 V** (keeps the motor off until the sketch starts) |
| MS1 | UNO Q 3.3 V |
| MS2 | UNO Q 3.3 V (MS1 + MS2 high = 1/16 microstepping) |
| PDN/UART | GND |
| VIO | UNO Q 3.3 V |
| GND (logic side) | UNO Q GND |
| VM | 12 V + |
| GND (power side) | 12 V − |
| 1A / 1B | motor coil A (two wires) |
| 2A / 2B | motor coil B (two wires) |

Put the 100 µF capacitor across VM and GND, as close to the module as you can. Watch the polarity: − goes to GND.

To find which two motor wires form a coil, measure resistance between them: a coil pair reads a few ohms, while wires from different coils read as an open circuit.

## 3. TCA9548A

| TCA9548A pin | Connect to |
|---|---|
| VIN / VCC | UNO Q 3.3 V |
| GND | UNO Q GND |
| SDA | UNO Q SDA |
| SCL | UNO Q SCL |
| RST | UNO Q D8 |
| A0, A1, A2 | GND, or leave open (most boards pull them low, which gives address 0x70) |
| SD0 / SC0 | the AS5600 (next table) |

## 4. AS5600 (joint_1, mux channel 0)

| AS5600 pin | Connect to |
|---|---|
| VCC | UNO Q 3.3 V |
| GND | UNO Q GND |
| SDA | TCA9548A SD0 |
| SCL | TCA9548A SC0 |
| DIR | GND (don't leave it floating) |
| OUT, GPO | leave unconnected |

- **Pull-up resistors:** if neither board has pull-ups on SD0/SC0, add 4.7 kΩ from SD0 to 3.3 V and from SC0 to 3.3 V. Check your boards' schematics or look for the resistors.
- **3.3 V operation:** some AS5600 boards need a solder jumper or pad bridged for 3.3 V. Check your board's listing.
- **Magnet:** a diametric magnet, centred on the motor shaft, 0.5–3 mm above the chip.

## 5. Potentiometer

| Pot leg | Connect to |
|---|---|
| One outer leg | UNO Q 3.3 V |
| Other outer leg | UNO Q GND |
| Middle (wiper) | UNO Q A2 |

## 6. Before the first power-up

1. **Set the motor current.** With 12 V on and the motor not yet connected, turn the TMC2209's potentiometer until VREF (measured between that potentiometer and GND) reaches the right value. On common modules (BTT/FYSETC), VREF ≈ I_rms × 1.41. Use about 70 % of the motor's rated current: a 1.5 A motor gives about 1.0 A, so VREF ≈ 1.4 V. Check your module's documentation, because the formula depends on its sense resistors. Then switch 12 V off.
2. **Never connect or disconnect the motor while 12 V is on.** It can destroy the driver.
3. **Power-up order:**
   1. Plug the UNO Q into the PC with USB-C (12 V still off).
   2. Upload the sketch (`arduino-cli compile .` then `arduino-cli upload -p <port> .` in this folder).
   3. Open `picocom -b 115200 /dev/ttyACM0`.
   4. Switch on 12 V.
   5. Turn the knob to the middle (0°), and the base starts following it.

The UNO Q's 3.3 V pin powers the TMC2209 logic, the TCA9548A, the AS5600 and the potentiometer. All of them draw very little current, so that's fine.
