"""Part blocks for the bring-up wiring diagrams, drawn in fixed slots so every diagram lines up.

Slots (x, y in px of a 2000 x 1420 drawing):
  left column     DAPLink (y 220..430), potentiometer (y 560..760)
  centre          UNO Q (x 560..820); its right-side pins depend on the parts drawn
  protection      x 820..1150: zeners and series resistors on the wires leaving the UNO Q
  top right       LF33CV (x 1260..1460) next to the 12 V supply (x 1640..1900), y 30..130;
                  the 12 V bus runs at y 175 from the UNO Q VIN to the supply +
  right           the joint's motor module (x 1000..1900, y 240..740)
  right, bottom   TCA9548A (x 1150..1410) and AS5600 (x 1620..1820), y 840..1150
  bottom          legend and power-up notes (y 1230..1390)
The motor module draws its own wires from the UNO Q pins it asked for (see uno_pins()).
"""
from svgkit import *  # noqa: F401,F403

W, H = 2000, 1420
UNO_X0, UNO_X1 = 560, 820
BUS_Y = 175  # 12 V wire from the UNO Q VIN to the supply +
SUPPLY_PLUS_X, SUPPLY_MINUS_X, SUPPLY_Y = 1700, 1840, 105  # terminals (bottom edge of the box)
MAGNET_X = 1720  # x of the dashed magnet link from the motor module down to the AS5600
ENC_TOP = 880    # top of the AS5600 box
# protection column: zener tap, series resistor
ZENER_X = 870
RES_X0, RES_X1 = 930, 980


def header(title):
    text(40, 44, title, size=24, weight="bold")
    text(40, 70, "Wire with 12 V off. Pin positions are schematic, not physical: match pins by name.",
         size=15, color=MUTED)


def daplink():
    box(60, 220, 240, 210, "DAPLink", "USB serial to the PC")
    pin(300, 280, "TX", "right")
    pin(300, 350, "RX", "right")
    pin(300, 395, "GND", "right")
    text(180, 420, "3.3 V / 5 V pin: unconnected", size=11, anchor="middle", color=MUTED,
         style="italic")
    line([(300, 280), (UNO_X0, 280)], SIG)
    line([(300, 350), (UNO_X0, 350)], SIG)
    gnd(300, 395, +1)


def pot():
    box(60, 560, 240, 200, "Potentiometer", "10 kΩ linear")
    pin(300, 620, "Leg 1", "right")
    pin(300, 670, "Wiper", "right")
    pin(300, 720, "Leg 3", "right")
    v33(300, 620, +1)
    gnd(300, 720, +1)
    line([(300, 670), (400, 670)], SIG)
    resistor_h(400, 450, 670, SIG, "1 kΩ")
    line([(450, 670), (UNO_X0, 670)], SIG)


def uno_q(right_pins):
    """right_pins: [(y, label)] asked for by the motor module and the encoder."""
    box(UNO_X0, 190, UNO_X1 - UNO_X0, 970, "Arduino UNO Q", "MCU side", fill="#ecfeff")
    text(690, 178, "USB-C → PC: only for upload", size=12, anchor="middle", color=MUTED)
    # VIN from the 12 V supply (7-24 V input; diode-OR'd with USB-C VBUS on the board)
    pin(UNO_X1, 215, "VIN", "right")
    for y, lbl in ((280, "D0 (RX)"), (350, "D1 (TX)"), (670, "A2"), (920, "3.3V"), (1000, "GND")):
        pin(UNO_X0, y, lbl, "left")
    for y, lbl in right_pins:
        pin(UNO_X1, y, lbl, "right")
    v33(UNO_X0, 920, -1)
    gnd(UNO_X0, 1000, -1)
    text(520, 896, "3V3 flags: knob only", size=11, anchor="end", color=P33, style="italic")
    text(520, 1030, "joins every ground", size=11, anchor="end", color=GND, style="italic")


def supply_12v():
    """12 V supply, the 12 V bus from the UNO Q VIN to +, and the LF33CV beside the supply."""
    box(1640, 30, 260, 75, "12 V supply", None, fill="#fef2f2")
    for x in (SUPPLY_PLUS_X, SUPPLY_MINUS_X):
        add(f'<rect x="{x - 8}" y="{SUPPLY_Y - 5}" width="16" height="10" fill="#fff" '
            f'stroke="{BOX_STROKE}"/>')
    text(SUPPLY_PLUS_X, 92, "+", size=16, anchor="middle", color=P12, weight="bold")
    text(SUPPLY_MINUS_X, 92, "−", size=16, anchor="middle", color=GND, weight="bold")
    line([(UNO_X1, 215), (845, 215), (845, BUS_Y), (SUPPLY_PLUS_X, BUS_Y),
          (SUPPLY_PLUS_X, SUPPLY_Y + 5)], P12, width=3.5)
    text(1000, BUS_Y - 8, "12 V also powers the UNO Q (VIN 7–24 V)", size=11, anchor="middle",
         color=P12, style="italic")
    _lf33_regulator()


def _lf33_regulator():
    """LF33CV fed from the 12 V bus; its output is the LF33 rail for every 3.3 V module."""
    LX0, LX1, LY0, LY1 = 1260, 1460, 30, 132
    box(LX0, LY0, LX1 - LX0, LY1 - LY0, "", None, fill="#fffbeb")
    text(1360, 78, "LF33CV", size=17, anchor="middle", weight="bold")
    text(1360, 96, "3.3 V regulator", size=11, anchor="middle", color=MUTED)
    pin(LX1, 60, "IN", "right")
    pin(LX0, 60, "OUT", "left")
    pin(1360, LY1, "GND", "bottom")
    gnd_down(1360, LY1, stub=10)
    # input: from the 12 V bus, 100 nF to GND
    line([(LX1, 60), (1580, 60), (1580, BUS_Y)], P12, width=3.5)
    dot(1580, BUS_Y, P12)
    cap_v(1500, 60, False, P12, ("100 nF",))
    # output: 4.7-10 uF electrolytic to GND, then the LF33 rail
    line([(LX0, 60), (1180, 60)], PLF)
    cap_v(1215, 60, True, PLF, ())
    text(1197, 112, "4.7–10 µF", size=12, anchor="end", weight="bold")
    text(1197, 126, "electrolytic", size=11, anchor="end", color=MUTED, style="italic")
    flag(1180, 60, -1, "LF33", PLF)


def _zener_label(x, y):
    text(x + 12, y + 22, "BZX55C4V7", size=10, color=MUTED, weight="bold")


# ---------------------------------------------------------------- motor modules
class Stepper:
    """joint_1: TMC2209 (standalone) + NEMA17, EN pull-up, 100 µF on VM, real motor lead colours."""

    def __init__(self, joint, step, dir, en):
        self.joint, self.step, self.dir, self.en = joint, step, dir, en
        self.legend_cable = True

    def uno_pins(self):
        return [(280, self.step), (350, self.dir), (420, self.en)]

    def draw(self):
        TX0, TX1 = 1150, 1410
        box(TX0, 240, TX1 - TX0, 500, "TMC2209", "stepper driver")
        left_tmc = ((280, "STEP"), (350, "DIR"), (420, "EN"), (480, "MS1"), (520, "MS2"),
                    (560, "PDN"), (600, "UART"), (640, "CLK"), (680, "VIO"), (720, "GND"))
        for y, lbl in left_tmc:
            pin(TX0, y, lbl, "left")
        for y, lbl in ((280, "VM"), (330, "GND"), (450, "1A"), (490, "1B"), (580, "2A"),
                       (620, "2B")):
            pin(TX1, y, lbl, "right")
        # each line: 4.7 V zener at the MCU side, then 1 kOhm in series
        for y in (280, 350, 420):
            line([(UNO_X1, y), (RES_X0, y)], SIG)
            zener_to_gnd(ZENER_X, y)
            _zener_label(ZENER_X, y)
            resistor_h(RES_X0, RES_X1, y, SIG, "1 kΩ")
            line([(RES_X1, y), (TX0, y)], SIG)
        for i, t in enumerate(("zeners 4.7 V:", "stripe (cathode)", "to the wire")):
            text(ZENER_X - 8, 500 + i * 15, t, size=11, color=MUTED, style="italic")
        # EN pull-up: 10 kOhm from the EN wire (driver side) to the LF33 rail
        PX = 1040
        dot(PX, 420, SIG)
        line([(PX, 420), (PX, 440)], SIG)
        resistor_v(PX, 440, 490, PLF)
        line([(PX, 490), (PX, 512)], PLF)
        flag_box(PX, 512, "LF33", PLF)
        text(PX - 14, 462, "10 kΩ", size=12, anchor="end", weight="bold")
        text(PX - 14, 477, "pull-up", size=11, anchor="end", color=MUTED)
        lf33(TX0, 480, -1)
        lf33(TX0, 520, -1)
        gnd(TX0, 560, -1)
        gnd(TX0, 600, -1)
        gnd(TX0, 640, -1)  # CLK to GND = internal clock
        lf33(TX0, 680, -1)
        gnd(TX0, 720, -1)
        text(1400, 732, "MS1 + MS2 high = 1/16 step", size=11, anchor="end", color=MUTED,
             style="italic")

        supply_12v()
        line([(TX1, 280), (SUPPLY_PLUS_X, 280), (SUPPLY_PLUS_X, BUS_Y)], P12, width=3.5)
        dot(SUPPLY_PLUS_X, BUS_Y, P12)
        line([(TX1, 330), (SUPPLY_MINUS_X, 330), (SUPPLY_MINUS_X, SUPPLY_Y + 5)], GND, width=3.5)
        # 100 uF capacitor across VM and GND, close to the driver
        CX = 1450
        dot(CX, 280, P12)
        dot(CX, 330, GND)
        line([(CX, 280), (CX, 298)], P12)
        line([(CX, 310), (CX, 330)], GND)
        add(f'<line x1="{CX - 12}" y1="298" x2="{CX + 12}" y2="298" stroke="{P12}" '
            f'stroke-width="3"/>')
        add(f'<path d="M{CX - 12},313 Q{CX},306 {CX + 12},313" fill="none" stroke="{GND}" '
            f'stroke-width="3"/>')
        text(CX - 15, 296, "+", size=12, anchor="end", color=P12, weight="bold")
        text(CX + 20, 303, "100 µF ≥ 25 V", size=12, weight="bold")
        text(CX + 20, 318, "close to the driver", size=11, color=MUTED, style="italic")

        MX = 1600
        box(MX, 390, 200, 280, "NEMA17", f"joint_{self.joint} motor", fill="#f0fdf4")
        # motor leads in their real insulation colours
        for y, lbl, c in ((450, "green", "#16a34a"), (490, "black", "#111827"),
                          (580, "blue", "#2563eb"), (620, "red", "#dc2626")):
            pin(MX, y, lbl, "left")
            cable([(TX1, y), (MX, y)], c)
        text(1745, 475, "coil A", size=13, anchor="middle", color=MUTED, weight="bold")
        text(1745, 605, "coil B", size=13, anchor="middle", color=MUTED, weight="bold")
        text(1700, 652, "(a coil pair reads a few Ω)", size=10, anchor="middle", color=MUTED)
        text(1505, 530, "never plug or unplug", size=11, anchor="middle", color=P12)
        text(1505, 544, "with 12 V on", size=11, anchor="middle", color=P12)
        _magnet_link(670, "magnet on the shaft end,")


class Servo:
    """joint_2..6: an RC servo on a 12 V rail behind a PC817C optocoupler, with a bulk capacitor
    across its supply."""

    def __init__(self, joint, model, pin, travel, cap):
        self.joint, self.model, self.pin, self.travel, self.cap = joint, model, pin, travel, cap
        self.legend_cable = False

    def uno_pins(self):
        return [(280, "5V"), (420, self.pin)]

    def draw(self):
        SX0, SX1, SY0, SY1 = 1620, 1900, 280, 560
        box(SX0, SY0, SX1 - SX0, SY1 - SY0, "", None, fill="#f0fdf4")
        text(1760, 360, self.model, size=17, anchor="middle", weight="bold")
        text(1760, 378, f"joint_{self.joint} servo ({self.travel}°)", size=12, anchor="middle",
             color=MUTED)
        pin(SUPPLY_PLUS_X, SY0, "V+", "top")
        pin(SUPPLY_MINUS_X, SY0, "GND", "top")
        pin(SX0, 420, "Signal", "left")
        text(1760, 530, "lead colours: see WIRING.md", size=11, anchor="middle", color=MUTED,
             style="italic")

        # PC817C optocoupler: the MCU pin only lights its LED; the servo wire sees its transistor
        OX0, OX1 = 1040, 1250
        box(OX0, 320, OX1 - OX0, 190, "PC817C", "optocoupler", fill="#f5f3ff")
        pin(OX0, 420, "A (1)", "left")
        pin(OX0, 470, "K (2)", "left")
        pin(OX1, 380, "C (4)", "right")
        pin(OX1, 420, "E (3)", "right")
        line([(UNO_X1, 420), (RES_X0, 420)], SIG)
        resistor_h(RES_X0, RES_X1, 420, SIG, "390 Ω")
        line([(RES_X1, 420), (OX0, 420)], SIG)
        gnd(OX0, 470, -1)
        line([(UNO_X1, 280), (1300, 280), (1300, 380), (OX1, 380)], P5)
        # emitter follower: 1 kOhm pull-down, 470 Ohm in series to the servo
        NX = 1320
        line([(OX1, 420), (1420, 420)], SIG)
        dot(NX, 420, SIG)
        line([(NX, 420), (NX, 435)], SIG)
        resistor_v(NX, 435, 485, SIG)
        line([(NX, 485), (NX, 495)], SIG)
        gnd_down(NX, 495)
        text(NX + 14, 465, "1 kΩ", size=12, weight="bold")
        resistor_h(1420, 1480, 420, SIG, "470 Ω")
        line([(1480, 420), (SX0, 420)], SIG)
        text(1145, 535, "non-inverting: E (3) is the output", size=11, anchor="middle",
             color=MUTED, style="italic")

        supply_12v()
        line([(SUPPLY_PLUS_X, BUS_Y), (SUPPLY_PLUS_X, SY0)], P12, width=3.5)
        dot(SUPPLY_PLUS_X, BUS_Y, P12)
        line([(SUPPLY_MINUS_X, SUPPLY_Y + 5), (SUPPLY_MINUS_X, SY0)], GND, width=3.5)
        # bulk capacitor across the servo supply
        CY = 230
        mid = (SUPPLY_PLUS_X + SUPPLY_MINUS_X) / 2
        dot(SUPPLY_PLUS_X, CY, P12)
        dot(SUPPLY_MINUS_X, CY, GND)
        line([(SUPPLY_PLUS_X, CY), (mid - 7, CY)], P12)
        line([(mid + 7, CY), (SUPPLY_MINUS_X, CY)], GND)
        add(f'<line x1="{mid - 7}" y1="{CY - 12}" x2="{mid - 7}" y2="{CY + 12}" stroke="{P12}" '
            f'stroke-width="3"/>')
        add(f'<path d="M{mid + 7},{CY - 12} Q{mid},{CY} {mid + 7},{CY + 12}" fill="none" '
            f'stroke="{GND}" stroke-width="3"/>')
        text(mid - 12, CY - 9, "+", size=12, anchor="end", color=P12, weight="bold")
        text(1855, CY - 4, self.cap, size=12, weight="bold")
        text(1855, CY + 11, "close to the servo", size=11, color=MUTED, style="italic")
        text(1580, 240, "thick wires: stall current", size=11, anchor="middle", color=P12,
             style="italic")
        text(1580, 254, "up to about 8 A", size=11, anchor="middle", color=P12, style="italic")
        _magnet_link(SY1, "magnet on the joint axis,")


def _magnet_link(y_top, first_line):
    line([(MAGNET_X, y_top), (MAGNET_X, ENC_TOP)], MUTED, width=2, dash="6 5")
    ym = (y_top + ENC_TOP) // 2
    text(MAGNET_X - 12, ym - 4, first_line, size=11, anchor="end", color=MUTED, style="italic")
    text(MAGNET_X - 12, ym + 10, "0.5–3 mm above the chip", size=11, anchor="end", color=MUTED,
         style="italic")


# ---------------------------------------------------------------- encoder
def encoder_uno_pins(rst, sda, scl):
    return [(900, rst), (970, sda), (1040, scl)]


def encoder(joint, ch):
    """TCA9548A + the AS5600 of joint on mux channel ch."""
    CX0, CX1 = 1150, 1410
    box(CX0, 840, CX1 - CX0, 310, "TCA9548A", "I2C mux, address 0x70")
    for y, lbl in ((900, "RST"), (970, "SDA"), (1040, "SCL"), (1080, "VIN"), (1120, "GND")):
        pin(CX0, y, lbl, "left")
    for y, lbl in ((940, f"SD{ch}"), (990, f"SC{ch}")):
        pin(CX1, y, lbl, "right")
    for y, c, lbl in ((900, SIG, "1 kΩ"), (970, I2C, "100 Ω"), (1040, I2C, "100 Ω")):
        line([(UNO_X1, y), (RES_X0, y)], c)
        resistor_h(RES_X0, RES_X1, y, c, lbl)
        line([(RES_X1, y), (CX0, y)], c)
    lf33(CX0, 1080, -1)
    gnd(CX0, 1120, -1)
    text(1340, 1050, "A0, A1, A2:", size=11, anchor="middle", color=MUTED, style="italic")
    text(1340, 1064, "GND or open", size=11, anchor="middle", color=MUTED, style="italic")
    text(1340, 1090, "other SD/SC: unused" if ch else "SD1…SD7: unused", size=11,
         anchor="middle", color=MUTED, style="italic")

    AX0, AX1 = 1620, 1820
    box(AX0, ENC_TOP, AX1 - AX0, 270, "AS5600", f"joint_{joint} encoder (ch {ch})",
        fill="#fdf4ff")
    for y, lbl in ((940, "SDA"), (990, "SCL"), (1040, "DIR"), (1080, "VCC"), (1120, "GND")):
        pin(AX0, y, lbl, "left")
    line([(CX1, 940), (AX0, 940)], I2C)
    line([(CX1, 990), (AX0, 990)], I2C)
    gnd(AX0, 1040, -1)
    lf33(AX0, 1080, -1)
    gnd(AX0, 1120, -1)
    text(1720, 1140, "OUT, GPO: unconnected", size=10, anchor="middle", color=MUTED,
         style="italic")
    text(1485, 1180, f"SD{ch}/SC{ch} need pull-ups: if neither board has them, add 4.7 kΩ from "
         "each to LF33", size=11, anchor="middle", color=MUTED, style="italic")


# ---------------------------------------------------------------- legend
def legend(with_cable, notes, with_5v=False):
    LY = 1230
    add(f'<rect x="40" y="{LY}" width="1920" height="160" rx="10" fill="#f8fafc" '
        f'stroke="#cbd5e1" stroke-width="1.5"/>')
    text(60, LY + 30, "Legend", size=16, weight="bold")
    items = [(SIG, "signal"), (I2C, "I2C"), (P12, "12 V"), (GND, "ground")]
    if with_5v:
        items.append((P5, "5 V (UNO Q 5V pin)"))
    if with_cable:
        items.append(("#64748b", "motor lead (real colour)"))
    for i, (c, lbl) in enumerate(items):
        x = 60 + (i % 3) * 170
        y = LY + 62 + (i // 3) * 30
        if lbl.startswith("motor"):
            cable([(x, y), (x + 34, y)], c)
        else:
            line([(x, y), (x + 34, y)], c, width=4)
        text(x + 42, y + 4.5, lbl, size=13)
    add(f'<rect x="620" y="{LY + 46}" width="34" height="20" rx="4" fill="{P33}"/>')
    text(637, LY + 60.5, "3V3", size=12, anchor="middle", color="#fff", weight="bold")
    text(666, LY + 61, "= UNO Q 3.3V pin (knob only)", size=13)
    flag_box(637, LY + 78, "LF33", PLF)
    text(666, LY + 93, "= LF33CV output (sensors, TMC2209 logic)", size=13)
    gx, gy = 627, LY + 124
    for i, half in enumerate((10, 6.5, 3)):
        add(f'<line x1="{gx + i * 5}" y1="{gy - half}" x2="{gx + i * 5}" y2="{gy + half}" '
            f'stroke="{GND}" stroke-width="2.5" stroke-linecap="round"/>')
    line([(610, gy), (627, gy)], GND)
    text(666, gy + 4.5, "= connect to UNO Q GND (all grounds joined, incl. 12 V −)", size=13)

    text(1180, LY + 30, "Before power-up", size=16, weight="bold")
    for i, n in enumerate(notes):
        text(1180, LY + 62 + i * 26, f"{i + 1}. {n}", size=13)
