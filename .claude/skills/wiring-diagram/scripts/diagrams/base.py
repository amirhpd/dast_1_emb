#!/usr/bin/env python3
"""Wiring diagram of bringup/base (joint_1: NEMA17 + TMC2209 + AS5600, potentiometer on A2).

Usage: python3 base.py [out.svg]      default: <repo>/bringup/base/wiring.svg
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from svgkit import *  # noqa: E402,F401,F403

REPO = Path(__file__).resolve().parents[5]
OUT = sys.argv[1] if len(sys.argv) > 1 else str(REPO / "bringup" / "base" / "wiring.svg")
W, H = 1500, 980

begin(W, H)
text(40, 44, "bringup/base wiring: joint_1 (NEMA17 + TMC2209 + AS5600) test", size=22,
     weight="bold")
text(40, 68, "Wire with 12 V off. Pin positions are schematic, not physical: match pins by name.",
     size=14, color=MUTED)

# ------------------------------------------------------------------ DAPLink
box(60, 140, 200, 160, "DAPLink", "USB serial to the PC")
pin(260, 190, "TX", "right")
pin(260, 230, "RX", "right")
pin(260, 270, "GND", "right")
text(160, 293, "3.3 V / 5 V pin: unconnected", size=11, anchor="middle", color=MUTED,
     style="italic")
line([(260, 190), (480, 190)], SIG)
line([(260, 230), (480, 230)], SIG)
gnd(260, 270, +1)

# ------------------------------------------------------------------ Potentiometer
box(60, 400, 200, 170, "Potentiometer", "10 kΩ linear")
pin(260, 460, "Leg 1", "right")
pin(260, 500, "Wiper", "right")
pin(260, 540, "Leg 3", "right")
v33(260, 460, +1)
gnd(260, 540, +1)
line([(260, 500), (480, 500)], SIG)

# ------------------------------------------------------------------ UNO Q
box(480, 120, 240, 610, "Arduino UNO Q", "MCU side", fill="#ecfeff")
text(600, 108, "USB-C → PC: only for upload", size=12, anchor="middle", color=MUTED)
# VIN from the 12 V supply (7-24 V input; diode-OR'd with USB-C VBUS on the board)
pin(720, 165, "VIN", "right")
for y, lbl in ((190, "D0 (RX)"), (230, "D1 (TX)"), (500, "A2"), (620, "3.3V"), (670, "GND")):
    pin(480, y, lbl, "left")
for y, lbl in ((190, "D2"), (230, "D4"), (270, "D7"), (600, "D8"), (640, "SDA"), (680, "SCL")):
    pin(720, y, lbl, "right")
v33(480, 620, -1)
gnd(480, 670, -1)
text(440, 598, "source of every 3V3 flag", size=11, anchor="end", color=P33, style="italic")
text(440, 698, "joins every ground", size=11, anchor="end", color=GND, style="italic")

# ------------------------------------------------------------------ TMC2209
TX0, TX1 = 920, 1160
box(TX0, 140, TX1 - TX0, 370, "TMC2209", "stepper driver")
left_tmc = ((190, "STEP"), (230, "DIR"), (270, "EN"), (305, "MS1"), (335, "MS2"),
            (365, "PDN"), (395, "UART"), (425, "CLK"), (455, "VIO"), (485, "GND"))
for y, lbl in left_tmc:
    pin(TX0, y, lbl, "left")
for y, lbl in ((190, "VM"), (230, "GND"), (312, "1A"), (345, "1B"), (400, "2A"), (440, "2B")):
    pin(TX1, y, lbl, "right")
line([(720, 190), (TX0, 190)], SIG)
line([(720, 230), (TX0, 230)], SIG)
line([(720, 270), (TX0, 270)], SIG)
# EN pull-up: 10 kOhm from the EN wire to 3V3
dot(790, 270, SIG)
line([(790, 270), (790, 288)], SIG)
resistor_v(790, 288, 330, P33)
line([(790, 330), (790, 352)], P33)
add(f'<rect x="773" y="352" width="34" height="20" rx="4" fill="{P33}"/>')
text(790, 366.5, "3V3", size=12, anchor="middle", color="#fff", weight="bold")
text(778, 306, "10 kΩ", size=12, anchor="end", color=TEXT, weight="bold")
text(778, 321, "pull-up", size=11, anchor="end", color=MUTED)
v33(TX0, 305, -1)
v33(TX0, 335, -1)
gnd(TX0, 365, -1)
gnd(TX0, 395, -1)
gnd(TX0, 425, -1)  # CLK to GND = internal clock
v33(TX0, 455, -1)
gnd(TX0, 485, -1)
text(1150, 500, "MS1 + MS2 high = 1/16 step", size=11, anchor="end", color=MUTED,
     style="italic")

# ------------------------------------------------------------------ 12 V supply
box(1170, 18, 230, 62, "12 V supply", None, fill="#fef2f2")
add(f'<rect x="1222" y="75" width="16" height="10" fill="#fff" stroke="{BOX_STROKE}"/>')
add(f'<rect x="1322" y="75" width="16" height="10" fill="#fff" stroke="{BOX_STROKE}"/>')
text(1230, 70, "+", size=16, anchor="middle", color=P12, weight="bold")
text(1330, 70, "−", size=16, anchor="middle", color=GND, weight="bold")
line([(TX1, 190), (1230, 190), (1230, 85)], P12, width=3.5)
line([(720, 165), (880, 165), (880, 95), (1230, 95)], P12, width=3.5)
dot(1230, 95, P12)
text(1050, 88, "12 V also powers the UNO Q (VIN 7–24 V)", size=11, anchor="middle", color=P12,
     style="italic")
line([(TX1, 230), (1330, 230), (1330, 85)], GND, width=3.5)
# 100 uF capacitor across VM and GND
dot(1195, 190, P12)
dot(1195, 230, GND)
line([(1195, 190), (1195, 204)], P12)
line([(1195, 216), (1195, 230)], GND)
add(f'<line x1="1183" y1="204" x2="1207" y2="204" stroke="{P12}" stroke-width="3"/>')
add(f'<path d="M1183,219 Q1195,212 1207,219" fill="none" stroke="{GND}" stroke-width="3"/>')
text(1176, 202, "+", size=12, anchor="end", color=P12, weight="bold")
for i, t in enumerate(("100 µF ≥ 25 V", "close to driver", "(− to GND)")):
    text(1280, 128 + i * 14, t, size=11, anchor="middle", color=MUTED, style="italic")

# ------------------------------------------------------------------ NEMA17
MX = 1280
box(MX, 250, 170, 230, "NEMA17", "joint_1 motor", fill="#f0fdf4")
# motor leads in their real insulation colours
motor_wires = ((312, "green", "#16a34a"), (345, "black", "#111827"),
               (400, "blue", "#2563eb"), (440, "red", "#dc2626"))
for y, lbl, c in motor_wires:
    pin(MX, y, lbl, "left")
    cable([(TX1, y), (MX, y)], c)
text(1405, 333, "coil A", size=13, anchor="middle", color=MUTED, weight="bold")
text(1405, 425, "coil B", size=13, anchor="middle", color=MUTED, weight="bold")
text(1365, 462, "(a coil pair reads a few Ω)", size=10, anchor="middle", color=MUTED)
text(1220, 372, "never plug or unplug", size=10, anchor="middle", color=P12)
text(1220, 384, "with 12 V on", size=10, anchor="middle", color=P12)

# magnet link between motor and encoder
line([(1365, 480), (1365, 545)], MUTED, width=2, dash="6 5")
text(1355, 508, "magnet on the shaft end,", size=11, anchor="end", color=MUTED, style="italic")
text(1355, 522, "0.5–3 mm above the chip", size=11, anchor="end", color=MUTED, style="italic")

# ------------------------------------------------------------------ TCA9548A
CX0, CX1 = 920, 1140
box(CX0, 530, CX1 - CX0, 250, "TCA9548A", "I2C mux, address 0x70")
for y, lbl in ((600, "RST"), (640, "SDA"), (680, "SCL"), (720, "VIN"), (750, "GND")):
    pin(CX0, y, lbl, "left")
for y, lbl in ((620, "SD0"), (650, "SC0")):
    pin(CX1, y, lbl, "right")
line([(720, 600), (CX0, 600)], SIG)
line([(720, 640), (CX0, 640)], I2C)
line([(720, 680), (CX0, 680)], I2C)
v33(CX0, 720, -1)
gnd(CX0, 750, -1)
text(1080, 700, "A0, A1, A2:", size=11, anchor="middle", color=MUTED, style="italic")
text(1080, 714, "GND or open", size=11, anchor="middle", color=MUTED, style="italic")
text(1080, 735, "SD1…SD7: unused", size=11, anchor="middle", color=MUTED, style="italic")

# ------------------------------------------------------------------ AS5600
AX = 1280
box(AX, 545, 170, 235, "AS5600", "joint_1 encoder (ch 0)", fill="#fdf4ff")
for y, lbl in ((620, "SDA"), (650, "SCL"), (690, "DIR"), (720, "VCC"), (750, "GND")):
    pin(AX, y, lbl, "left")
line([(CX1, 620), (AX, 620)], I2C)
line([(CX1, 650), (AX, 650)], I2C)
gnd(AX, 690, -1)
v33(AX, 720, -1)
gnd(AX, 750, -1)
text(1365, 772, "OUT, GPO: unconnected", size=10, anchor="middle", color=MUTED, style="italic")
text(1210, 802, "SD0/SC0 need pull-ups: if neither board has them, add 4.7 kΩ from each to 3V3",
     size=11, anchor="middle", color=MUTED, style="italic")

# ------------------------------------------------------------------ legend + notes
LY = 840
add(f'<rect x="40" y="{LY}" width="1420" height="120" rx="10" fill="#f8fafc" '
    f'stroke="#cbd5e1" stroke-width="1.5"/>')
text(60, LY + 26, "Legend", size=15, weight="bold")
items = ((SIG, "signal"), (I2C, "I2C"), (P12, "12 V"), (GND, "ground"),
         ("#64748b", "motor lead (real colour)"))
for i, (c, lbl) in enumerate(items):
    x = 60 + (i % 3) * 140
    y = LY + 52 + (i // 3) * 26
    if lbl.startswith("motor"):
        cable([(x, y), (x + 34, y)], c)
    else:
        line([(x, y), (x + 34, y)], c, width=4)
    text(x + 42, y + 4.5, lbl, size=12)
# symbols
add(f'<rect x="500" y="{LY + 42}" width="34" height="20" rx="4" fill="{P33}"/>')
text(517, LY + 56.5, "3V3", size=12, anchor="middle", color="#fff", weight="bold")
text(544, LY + 57, "= connect to the UNO Q 3.3V pin", size=12)
gx, gy = 507, LY + 82
for i, half in enumerate((10, 6.5, 3)):
    add(f'<line x1="{gx + i * 5}" y1="{gy - half}" x2="{gx + i * 5}" y2="{gy + half}" '
        f'stroke="{GND}" stroke-width="2.5" stroke-linecap="round"/>')
line([(490, gy), (507, gy)], GND)
text(544, gy + 4.5, "= connect to UNO Q GND (all grounds joined, incl. 12 V −)", size=12)

text(900, LY + 26, "Before power-up", size=15, weight="bold")
notes = ("1. Set TMC2209 VREF with the motor unplugged (see WIRING.md).",
         "2. Upload over USB-C with 12 V off, open picocom, then switch 12 V on.",
         "3. Turn the knob to the middle (0°): the base then follows it.")
for i, n in enumerate(notes):
    text(900, LY + 52 + i * 22, n, size=12)

save(OUT)
