"""Part blocks for the bring-up wiring diagrams, drawn in fixed slots so every diagram lines up.

Slots (x, y in px of a 1500 x 980 drawing):
  left column   DAPLink (y 140), potentiometer (y 400)
  centre        UNO Q (x 480..720); its right-side pins depend on the parts drawn
  right, top    12 V supply (x 1170..1400, y 18..80)
  right         the joint's motor module (x 920..1460, y 120..510)
  right, bottom TCA9548A (x 920..1140) and AS5600 (x 1280..1450), y 530..800
  bottom        legend and power-up notes (y 840..960)
The motor module draws its own wires from the UNO Q pins it asked for (see uno_pins()).
"""
from svgkit import *  # noqa: F401,F403

W, H = 1500, 980
UNO_X0, UNO_X1 = 480, 720
SUPPLY_PLUS_X, SUPPLY_MINUS_X = 1230, 1330
MAGNET_X = 1365  # x of the dashed magnet link from the motor module down to the AS5600


def header(title):
    text(40, 44, title, size=22, weight="bold")
    text(40, 68, "Wire with 12 V off. Pin positions are schematic, not physical: match pins by name.",
         size=14, color=MUTED)


def daplink():
    box(60, 140, 200, 160, "DAPLink", "USB serial to the PC")
    pin(260, 190, "TX", "right")
    pin(260, 230, "RX", "right")
    pin(260, 270, "GND", "right")
    text(160, 293, "3.3 V / 5 V pin: unconnected", size=11, anchor="middle", color=MUTED,
         style="italic")
    line([(260, 190), (UNO_X0, 190)], SIG)
    line([(260, 230), (UNO_X0, 230)], SIG)
    gnd(260, 270, +1)


def pot():
    box(60, 400, 200, 170, "Potentiometer", "10 kΩ linear")
    pin(260, 460, "Leg 1", "right")
    pin(260, 500, "Wiper", "right")
    pin(260, 540, "Leg 3", "right")
    v33(260, 460, +1)
    gnd(260, 540, +1)
    line([(260, 500), (UNO_X0, 500)], SIG)


def uno_q(right_pins):
    """right_pins: [(y, label)] asked for by the motor module and the encoder."""
    box(UNO_X0, 120, UNO_X1 - UNO_X0, 610, "Arduino UNO Q", "MCU side", fill="#ecfeff")
    text(600, 108, "USB-C → PC: only for upload", size=12, anchor="middle", color=MUTED)
    # VIN from the 12 V supply (7-24 V input; diode-OR'd with USB-C VBUS on the board)
    pin(UNO_X1, 165, "VIN", "right")
    for y, lbl in ((190, "D0 (RX)"), (230, "D1 (TX)"), (500, "A2"), (620, "3.3V"), (670, "GND")):
        pin(UNO_X0, y, lbl, "left")
    for y, lbl in right_pins:
        pin(UNO_X1, y, lbl, "right")
    v33(UNO_X0, 620, -1)
    gnd(UNO_X0, 670, -1)
    text(440, 598, "source of every 3V3 flag", size=11, anchor="end", color=P33, style="italic")
    text(440, 698, "joins every ground", size=11, anchor="end", color=GND, style="italic")


def supply_12v():
    """12 V supply box with its + and − terminals, and the UNO Q VIN wire to +."""
    box(1170, 18, 230, 62, "12 V supply", None, fill="#fef2f2")
    for x in (SUPPLY_PLUS_X, SUPPLY_MINUS_X):
        add(f'<rect x="{x - 8}" y="75" width="16" height="10" fill="#fff" stroke="{BOX_STROKE}"/>')
    text(SUPPLY_PLUS_X, 70, "+", size=16, anchor="middle", color=P12, weight="bold")
    text(SUPPLY_MINUS_X, 70, "−", size=16, anchor="middle", color=GND, weight="bold")
    line([(UNO_X1, 165), (880, 165), (880, 95), (SUPPLY_PLUS_X, 95)], P12, width=3.5)
    dot(SUPPLY_PLUS_X, 95, P12)
    text(1050, 88, "12 V also powers the UNO Q (VIN 7–24 V)", size=11, anchor="middle", color=P12,
         style="italic")


def _cap_h(x1, x2, y, color_plus, label_lines, label_x, label_y):
    """Electrolytic capacitor across two vertical wires at x1 (+) and x2 (−), at height y."""
    mid = (x1 + x2) / 2
    dot(x1, y, color_plus)
    dot(x2, y, GND)
    line([(x1, y), (mid - 7, y)], color_plus)
    line([(mid + 7, y), (x2, y)], GND)
    add(f'<line x1="{mid - 7}" y1="{y - 12}" x2="{mid - 7}" y2="{y + 12}" stroke="{color_plus}" '
        f'stroke-width="3"/>')
    add(f'<path d="M{mid + 7},{y - 12} Q{mid},{y} {mid + 7},{y + 12}" fill="none" stroke="{GND}" '
        f'stroke-width="3"/>')
    text(mid - 12, y - 8, "+", size=12, anchor="end", color=color_plus, weight="bold")
    for i, t in enumerate(label_lines):
        text(label_x, label_y + i * 14, t, size=11, anchor="middle", color=MUTED, style="italic")


# ---------------------------------------------------------------- motor modules
class Stepper:
    """joint_1: TMC2209 (standalone) + NEMA17, EN pull-up, 100 µF on VM, real motor lead colours."""

    def __init__(self, joint, step, dir, en):
        self.joint, self.step, self.dir, self.en = joint, step, dir, en
        self.legend_cable = True

    def uno_pins(self):
        return [(190, self.step), (230, self.dir), (270, self.en)]

    def draw(self):
        TX0, TX1 = 920, 1160
        box(TX0, 140, TX1 - TX0, 370, "TMC2209", "stepper driver")
        left_tmc = ((190, "STEP"), (230, "DIR"), (270, "EN"), (305, "MS1"), (335, "MS2"),
                    (365, "PDN"), (395, "UART"), (425, "CLK"), (455, "VIO"), (485, "GND"))
        for y, lbl in left_tmc:
            pin(TX0, y, lbl, "left")
        for y, lbl in ((190, "VM"), (230, "GND"), (312, "1A"), (345, "1B"), (400, "2A"),
                       (440, "2B")):
            pin(TX1, y, lbl, "right")
        line([(UNO_X1, 190), (TX0, 190)], SIG)
        line([(UNO_X1, 230), (TX0, 230)], SIG)
        line([(UNO_X1, 270), (TX0, 270)], SIG)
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

        supply_12v()
        line([(TX1, 190), (SUPPLY_PLUS_X, 190), (SUPPLY_PLUS_X, 85)], P12, width=3.5)
        line([(TX1, 230), (SUPPLY_MINUS_X, 230), (SUPPLY_MINUS_X, 85)], GND, width=3.5)
        # 100 uF capacitor across VM and GND (vertical, close to the driver)
        dot(1195, 190, P12)
        dot(1195, 230, GND)
        line([(1195, 190), (1195, 204)], P12)
        line([(1195, 216), (1195, 230)], GND)
        add(f'<line x1="1183" y1="204" x2="1207" y2="204" stroke="{P12}" stroke-width="3"/>')
        add(f'<path d="M1183,219 Q1195,212 1207,219" fill="none" stroke="{GND}" stroke-width="3"/>')
        text(1176, 202, "+", size=12, anchor="end", color=P12, weight="bold")
        for i, t in enumerate(("100 µF ≥ 25 V", "close to driver", "(− to GND)")):
            text(1280, 128 + i * 14, t, size=11, anchor="middle", color=MUTED, style="italic")

        MX = 1280
        box(MX, 250, 170, 230, "NEMA17", f"joint_{self.joint} motor", fill="#f0fdf4")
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
        _magnet_link(480, "magnet on the shaft end,")


class Servo:
    """joint_2..6: an RC servo on a 12 V rail, with a bulk capacitor across its supply."""

    def __init__(self, joint, model, pin, travel, cap):
        self.joint, self.model, self.pin, self.travel, self.cap = joint, model, pin, travel, cap
        self.legend_cable = False

    def uno_pins(self):
        return [(300, self.pin)]

    def draw(self):
        SX0, SX1, SY0, SY1 = 1180, 1420, 200, 400
        box(SX0, SY0, SX1 - SX0, SY1 - SY0, "", None, fill="#f0fdf4")
        text(1300, 270, self.model, size=17, anchor="middle", weight="bold")
        text(1300, 288, f"joint_{self.joint} servo ({self.travel}°)", size=12, anchor="middle",
             color=MUTED)
        pin(SUPPLY_PLUS_X, SY0, "V+", "top")
        pin(SUPPLY_MINUS_X, SY0, "GND", "top")
        pin(SX0, 300, "Signal", "left")
        text(1300, 372, "lead colours: see WIRING.md", size=11, anchor="middle", color=MUTED,
             style="italic")
        line([(UNO_X1, 300), (SX0, 300)], SIG)
        text(950, 292, "3.3 V logic is enough for most servos", size=11, anchor="middle",
             color=MUTED, style="italic")

        supply_12v()
        line([(SUPPLY_PLUS_X, 85), (SUPPLY_PLUS_X, SY0)], P12, width=3.5)
        line([(SUPPLY_MINUS_X, 85), (SUPPLY_MINUS_X, SY0)], GND, width=3.5)
        _cap_h(SUPPLY_PLUS_X, SUPPLY_MINUS_X, 140, P12, (self.cap, "close to the servo"),
               1395, 136)
        text(1100, 150, "thick wires: stall current", size=11, anchor="middle", color=P12,
             style="italic")
        text(1100, 164, "up to about 8 A", size=11, anchor="middle", color=P12, style="italic")
        _magnet_link(SY1, "magnet on the joint axis,")


def _magnet_link(y_top, first_line):
    line([(MAGNET_X, y_top), (MAGNET_X, 545)], MUTED, width=2, dash="6 5")
    ym = (y_top + 545) // 2
    text(MAGNET_X - 10, ym - 4, first_line, size=11, anchor="end", color=MUTED, style="italic")
    text(MAGNET_X - 10, ym + 10, "0.5–3 mm above the chip", size=11, anchor="end", color=MUTED,
         style="italic")


# ---------------------------------------------------------------- encoder
def encoder_uno_pins(rst, sda, scl):
    return [(600, rst), (640, sda), (680, scl)]


def encoder(joint, ch):
    """TCA9548A + the AS5600 of joint on mux channel ch."""
    CX0, CX1 = 920, 1140
    box(CX0, 530, CX1 - CX0, 250, "TCA9548A", "I2C mux, address 0x70")
    for y, lbl in ((600, "RST"), (640, "SDA"), (680, "SCL"), (720, "VIN"), (750, "GND")):
        pin(CX0, y, lbl, "left")
    for y, lbl in ((620, f"SD{ch}"), (650, f"SC{ch}")):
        pin(CX1, y, lbl, "right")
    line([(UNO_X1, 600), (CX0, 600)], SIG)
    line([(UNO_X1, 640), (CX0, 640)], I2C)
    line([(UNO_X1, 680), (CX0, 680)], I2C)
    v33(CX0, 720, -1)
    gnd(CX0, 750, -1)
    text(1080, 700, "A0, A1, A2:", size=11, anchor="middle", color=MUTED, style="italic")
    text(1080, 714, "GND or open", size=11, anchor="middle", color=MUTED, style="italic")
    text(1080, 735, "other SD/SC: unused" if ch else "SD1…SD7: unused", size=11, anchor="middle",
         color=MUTED, style="italic")

    AX = 1280
    box(AX, 545, 170, 235, "AS5600", f"joint_{joint} encoder (ch {ch})", fill="#fdf4ff")
    for y, lbl in ((620, "SDA"), (650, "SCL"), (690, "DIR"), (720, "VCC"), (750, "GND")):
        pin(AX, y, lbl, "left")
    line([(CX1, 620), (AX, 620)], I2C)
    line([(CX1, 650), (AX, 650)], I2C)
    gnd(AX, 690, -1)
    v33(AX, 720, -1)
    gnd(AX, 750, -1)
    text(1365, 772, "OUT, GPO: unconnected", size=10, anchor="middle", color=MUTED, style="italic")
    text(1210, 802, f"SD{ch}/SC{ch} need pull-ups: if neither board has them, add 4.7 kΩ from "
         "each to 3V3", size=11, anchor="middle", color=MUTED, style="italic")


# ---------------------------------------------------------------- legend
def legend(with_cable, notes):
    LY = 840
    add(f'<rect x="40" y="{LY}" width="1420" height="120" rx="10" fill="#f8fafc" '
        f'stroke="#cbd5e1" stroke-width="1.5"/>')
    text(60, LY + 26, "Legend", size=15, weight="bold")
    items = [(SIG, "signal"), (I2C, "I2C"), (P12, "12 V"), (GND, "ground")]
    if with_cable:
        items.append(("#64748b", "motor lead (real colour)"))
    for i, (c, lbl) in enumerate(items):
        x = 60 + (i % 3) * 140
        y = LY + 52 + (i // 3) * 26
        if lbl.startswith("motor"):
            cable([(x, y), (x + 34, y)], c)
        else:
            line([(x, y), (x + 34, y)], c, width=4)
        text(x + 42, y + 4.5, lbl, size=12)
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
    for i, n in enumerate(notes):
        text(900, LY + 52 + i * 22, f"{i + 1}. {n}", size=12)
