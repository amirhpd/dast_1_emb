"""Drawing helpers for the bring-up wiring diagrams (plain SVG, no dependencies).

A diagram script imports everything from here, calls begin(W, H), draws boxes, pins and wires
with absolute coordinates, then calls save(path). See diagrams/base.py for a full example.
"""
SIG = "#2563eb"     # signal wires
I2C = "#0891b2"     # I2C wires
P12 = "#dc2626"     # 12 V
GND = "#111827"     # ground
P33 = "#ea580c"     # 3.3 V
COIL_A = "#16a34a"
COIL_B = "#9333ea"
BOX_FILL = "#f8fafc"
BOX_STROKE = "#334155"
TEXT = "#0f172a"
MUTED = "#475569"

out = []
_size = (0, 0)


def add(s):
    out.append(s)


def text(x, y, s, size=13, anchor="start", color=TEXT, weight="normal", style="normal"):
    s = s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
    add(f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" fill="{color}" '
        f'font-weight="{weight}" font-style="{style}">{s}</text>')


def line(points, color, width=2.5, dash=None):
    pts = " ".join(f"{x},{y}" for x, y in points)
    d = f' stroke-dasharray="{dash}"' if dash else ""
    add(f'<polyline points="{pts}" fill="none" stroke="{color}" stroke-width="{width}" '
        f'stroke-linejoin="round" stroke-linecap="round"{d}/>')


def cable(points, color):
    """A wire drawn in its real insulation colour (e.g. motor leads): thick, with a white core
    line, so it is not mistaken for the colour-coded signal/power wires."""
    line(points, color, width=6)
    line(points, "#ffffff", width=1.5)


def dot(x, y, color):
    add(f'<circle cx="{x}" cy="{y}" r="4.5" fill="{color}"/>')


def box(x, y, w, h, title, subtitle=None, fill=BOX_FILL):
    add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10" fill="{fill}" '
        f'stroke="{BOX_STROKE}" stroke-width="2"/>')
    text(x + w / 2, y + 26, title, size=17, anchor="middle", weight="bold")
    if subtitle:
        text(x + w / 2, y + 44, subtitle, size=12, anchor="middle", color=MUTED)


def pin(x, y, label, side):
    """Pin marker on a box edge; label drawn inside the box."""
    add(f'<rect x="{x - 5}" y="{y - 5}" width="10" height="10" fill="#fff" '
        f'stroke="{BOX_STROKE}" stroke-width="1.5"/>')
    if side == "left":
        text(x + 12, y + 4.5, label, size=13, weight="bold")
    elif side == "right":
        text(x - 12, y + 4.5, label, size=13, anchor="end", weight="bold")
    elif side == "bottom":  # pin on the bottom edge, label above it
        text(x, y - 12, label, size=13, anchor="middle", weight="bold")
    elif side == "top":  # pin on the top edge, label below it
        text(x, y + 22, label, size=13, anchor="middle", weight="bold")


def v33(x, y, direction):
    """3.3 V flag at the end of a short stub from pin (x, y). direction: -1 left, +1 right."""
    x2 = x + direction * 28
    line([(x, y), (x2, y)], P33)
    tx = x2 + direction * 4
    add(f'<rect x="{tx - (34 if direction < 0 else 0)}" y="{y - 10}" width="34" height="20" rx="4" '
        f'fill="{P33}"/>')
    text(tx - 17 if direction < 0 else tx + 17, y + 4.5, "3V3", size=12, anchor="middle",
         color="#fff", weight="bold")


def gnd(x, y, direction):
    """Ground symbol at the end of a short stub from pin (x, y)."""
    x2 = x + direction * 28
    line([(x, y), (x2, y)], GND)
    gx = x2 + direction * 2
    # vertical bar then three shrinking lines, pointing away from the pin
    for i, half in enumerate((10, 6.5, 3)):
        xx = gx + direction * i * 5
        add(f'<line x1="{xx}" y1="{y - half}" x2="{xx}" y2="{y + half}" stroke="{GND}" '
            f'stroke-width="2.5" stroke-linecap="round"/>')


def resistor_v(x, y1, y2, color):
    """Vertical resistor body between y1 and y2."""
    h = y2 - y1
    add(f'<rect x="{x - 7}" y="{y1}" width="14" height="{h}" rx="2" fill="#fff" '
        f'stroke="{color}" stroke-width="2.5"/>')



def begin(w, h):
    """Starts a new drawing of w x h pixels with a white background."""
    global _size
    out.clear()
    _size = (w, h)
    add(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" '
        f'font-family="DejaVu Sans, Helvetica, Arial, sans-serif">')
    add(f'<rect width="{w}" height="{h}" fill="#ffffff"/>')


def save(path):
    """Closes the drawing and writes it to path."""
    add("</svg>")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")
