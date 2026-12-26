#!/usr/bin/env python3
"""Wiring diagram of one bring-up test, drawn from the table below.

Usage: python3 diagram.py <part> [out.svg]      default out: <repo>/bringup/<part>/wiring.svg

To add a bring-up test, add an entry to PARTS. Pins must match libraries/dast/src/dast/config.h
and the part's WIRING.md. Add a block to parts.py only for a new kind of component.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import parts as p  # noqa: E402

REPO = Path(__file__).resolve().parents[4]

# Encoder wiring is the same for every joint: TCA9548A RST on D8, I2C on SDA/SCL.
ENC_PINS = dict(rst="D8", sda="SDA", scl="SCL")

PARTS = {
    "base": dict(
        title="bringup/base wiring: joint_1 (NEMA17 + TMC2209 + AS5600) test",
        motor=p.Stepper(joint=1, step="D2", dir="D4", en="D7"),
        encoder_ch=0,
        notes=("Set TMC2209 VREF with the motor unplugged (see WIRING.md).",
               "Upload over USB-C with 12 V off, open picocom, then switch 12 V on.",
               "Turn the knob to the middle (0°): the base then follows it."),
    ),
    "joint_2": dict(
        title="bringup/joint_2 wiring: joint_2 (DS51150 servo + AS5600) test",
        motor=p.Servo(joint=2, model="DS51150", pin="D3", travel=270, cap="1000 µF ≥ 25 V"),
        encoder_ch=1,
        notes=("Upload over USB-C with 12 V off, open picocom, then switch 12 V on.",
               "Until calibrated, the servo jumps to 0° at power-up: keep clear.",
               "Turn the knob to the angle the sketch prints: the joint then follows it."),
    ),
}


def draw(name, out):
    e = PARTS[name]
    m = e["motor"]
    p.begin(p.W, p.H)
    p.header(e["title"])
    p.daplink()
    p.pot()
    p.uno_q(m.uno_pins() + p.encoder_uno_pins(**ENC_PINS))
    m.draw()
    p.encoder(m.joint, e["encoder_ch"])
    p.legend(m.legend_cable, e["notes"], with_5v=isinstance(m, p.Servo))
    p.save(out)


if __name__ == "__main__":
    if len(sys.argv) < 2 or sys.argv[1] not in PARTS:
        sys.exit(f"usage: diagram.py <{'|'.join(PARTS)}> [out.svg]")
    name = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else str(REPO / "bringup" / name / "wiring.svg")
    draw(name, out)
