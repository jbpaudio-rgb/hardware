#!/usr/bin/env python3
"""Polycraft enclosure (the Sinecraft with a 37-key keyboard), made with the Manifold CSG library (pip install manifold3d).

Same construction as the Sinecraft case (sinecraft/box/enclosure/enclosure.cpp): black PETG/ASA, 3 mm panel, 2.5 mm walls,
the front board 7 mm under the panel, the Touch Display 2 glass flush in a pocket and pulled onto its ledge by a screwed
bridge, the Pi 5 + HAT on the floor with its jacks through the rear wall, white labels inlaid 0.6 mm.

The case is 435 x 220 mm, too wide for a printer bed, so the shell and the bottom plate are each printed in two halves:
  - the shell splits at x = 217.5 (under the middle of the glass, between steps 7 and 8);
  - the bottom plate splits at x = 205, with a 10 mm lap joint, so the two seams do not line up.
The front board (screwed to posts on both halves), the bottom plate, a bar under the panel and a plate on the rear wall
hold the halves together. A little cyanoacrylate along the seam is optional.

Coordinates: panel millimetres as in the Polycraft panel design and the front board (x to the right, y towards the
player, origin at the back left corner of the top). 3D: X = x, Y = -y, Z up (Z = 0 under the bottom plate).

Writes, in this folder:
  polycraft-capot-gauche.stl / -droite.stl            the shell halves (print panel down)
  polycraft-inscriptions-gauche.stl / -droite.stl     their white labels (second filament, same origin)
  polycraft-fond-gauche.stl / -droite.stl             the bottom plate halves
  polycraft-cadre.stl                                 the screen bridge
  polycraft-eclisse-dessus.stl, polycraft-eclisse-arriere.stl   the bars that join the shell halves
  polycraft-capuchons-pas-*.stl                       the 16 step caps (translucent filament), three leg thicknesses
  polycraft-assemblage.glb                            the whole case with the boards, for the 3D view
"""
import math, os, re, sys
import numpy as np
import manifold3d as m3
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties

M = m3.Manifold
HERE = os.path.dirname(os.path.abspath(__file__))
SEG = 48

# ---------------------------------------------------------------- parameters (mm)
W, D = 435.0, 220.0                       # outside of the case
WALL, CORNER_R = 2.5, 6.0
FLOOR, HIN, PANEL = 3.0, 39.0, 3.0
ZP = FLOOR + HIN                          # panel underside
ZTOP = ZP + PANEL
BOARD_GAP = 7.0                           # panel underside -> front board top (as on the Sinecraft)
KEY_Y = 122.0                             # front edge of the panel; the keyboard section is in front of it
KEY_X0, KEY_X1 = 60.5, 428.5              # the keys' opening (the left part holds the wheels, the right a thin wall)
Z_LEFT = 41.0                             # top of the part left of the keys: flush with the white keys (check on the keyboard)
SKIRT_Z = 30.0                            # bottom of the skirt under the panel's front edge (just in front of it: the keys)
SPLIT_X = 217.5                           # shell seam
PLATE_SPLIT = 205.0                       # bottom plate seam (lap joint 10 mm wide)
INLAY = 0.6                               # white labels: 3 layers of 0.2 mm

# Touch Display 2, 5" (Raspberry Pi product brief), landscape, as on the Sinecraft
GL, GWD, GR = 143.4, 91.46, 5.0
SCX, SCY = W / 2, 8.0 + GWD / 2           # glass centre
LENS, GCLR = 0.7, 0.2
RH_L, RH_W, RH_END = 122.74, 72.96, 12.8
SCREEN_DEPTH, PIPOST_FROM_END, SCREEN_GAP = 14.92, 33.91, 0.6
OPEN_HX = RH_L / 2 + abs(GL - RH_L - 2 * RH_END) / 2 + 1
OPEN_HY = RH_W / 2 + 1

# front board (sinecraft/polycraft/cartes/facade/generateur/design.py)
COLS, ROWS = [74.0, 104.0, 331.0, 361.0], [34.7, 72.7]
ENC_C = [(x, y) for y in ROWS for x in COLS]
VOL_C, JOY_C = (395.0, 34.7), (395.0, 72.7)
PART_C = [(20.5, 40.0), (39.5, 40.0), (20.5, 66.0), (39.5, 66.0)]
PAGE_C = [(133.3, 15.7 + 19 * k) for k in range(5)] + [(W - 133.3, 25.2 + 19 * k) for k in range(4)]
PAGE_LED_DX = [-11.5] * 5 + [11.5] * 4
STEP_C = [(72 + 22 * i + 6 * (i // 4), 111.5) for i in range(16)]
BOARD_HOLES = [(8, 8), (60, 8), (375, 8), (8, 116), (58, 116), (318, 96), (404, 98)]
NOTCH = (SCX - GL / 2 - 2, SCX + GL / 2 + 2, 8.0 + GWD + 1)
BOARD_OUTLINE = [(4, 4), (NOTCH[0], 4), (NOTCH[0], NOTCH[2]), (NOTCH[1], NOTCH[2]), (NOTCH[1], 4), (431, 4), (431, 120.5),
                 (4, 120.5)]

# keycaps: the Sinecraft's raised Choc caps (17.5 x 16.5) for the pages and parts; small translucent caps for the steps
CHOC_TOP, CAP_RAISE, CAP_GAP = 8.8, 1.5, 0.25
STEP_CAP = (12.0, 14.0)                   # covers the switch's light window (LED 4.7 mm south of the centre)

# the keyboard section, left of the keys (from the Polycraft panel design; check against the iRig Keys 37)
WHEEL_C = [(21.0, 157.0), (43.0, 157.0)]
WHEEL_SLOT = (14.0, 54.0)
OCT_C = [(21.0, 204.0), (43.0, 204.0)]
OCT_CAP = (14.0, 10.0)

# Raspberry Pi 5 + HAT, turned 90 degrees as on the Sinecraft, in the back right corner
PI_XREF = W - 14.0                         # case x of HAT y = 0
PI_YREF = 23.8                             # case y of HAT x = 0
piX = lambda hy: PI_XREF - hy
piY = lambda hx: PI_YREF + hx
PI_BOSS, PI_STANDOFF = 4.0, 11.0
USB_X, USB_EARS = W - 124.0, 18.0

# ---------------------------------------------------------------- helpers (panel coordinates in, 3D out)
def box(x0, y0, x1, y1, z0, z1):
    return M.cube((x1 - x0, y1 - y0, z1 - z0)).translate((x0, -y1, z0))

def cyl(x, y, d, z0, z1, seg=SEG):
    return M.cylinder(z1 - z0, d / 2, d / 2, seg).translate((x, -y, z0))

def rbox(x0, y0, x1, y1, r, z0, z1):
    if r <= 0:
        return box(x0, y0, x1, y1, z0, z1)
    m = box(x0 + r, y0, x1 - r, y1, z0, z1) + box(x0, y0 + r, x1, y1 - r, z0, z1)
    for cx in (x0 + r, x1 - r):
        for cy in (y0 + r, y1 - r):
            m += cyl(cx, cy, 2 * r, z0, z1)
    return m

def crect(cx, cy, w, h, r, z0, z1):
    return rbox(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, r, z0, z1)

def rear_hole(x, z, d):
    return M.cylinder(20, d / 2, d / 2, SEG).rotate((-90, 0, 0)).translate((x, -6, z))

def rear_slot(x, z, w, h):
    r = h / 2
    s = M.cube((w - 2 * r, 20, h)).translate((x - w / 2 + r, -6, z - h / 2))
    for cx in (x - w / 2 + r, x + w / 2 - r):
        s += M.cylinder(20, r, r, SEG).rotate((-90, 0, 0)).translate((cx, -6, z))
    return s

def union(parts):
    parts = [p for p in parts if not p.is_empty()]
    return M.batch_boolean(parts, m3.OpType.Add) if parts else M()

# ---------------------------------------------------------------- labels (from sinecraft/box/enclosure/inscriptions.py)
FONT = FontProperties(fname="/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf")
CAP_REF = TextPath((0, 0), "H", size=1, prop=FONT).get_extents().height

def _area(p):
    return 0.5 * np.sum(p[:, 0] * np.roll(p[:, 1], -1) - np.roll(p[:, 0], -1) * p[:, 1])

def _inside(pt, poly):
    x, y = pt; c = False
    for (x1, y1), (x2, y2) in zip(poly, np.roll(poly, -1, axis=0)):
        if (y1 > y) != (y2 > y) and x < x1 + (y - y1) * (x2 - x1) / (y2 - y1):
            c = not c
    return c

def _orient(loops):
    out = []
    for i, l in enumerate(loops):
        depth = sum(_inside(l[0], m) for j, m in enumerate(loops) if j != i)
        if (depth % 2 == 0) != (_area(l) > 0):
            l = l[::-1]
        out.append(l)
    return out

def text_loops(text, cx, base_y, cap):
    """Contours of `text` centred on cx, baseline at Y = base_y (Y up), cap height `cap`."""
    tp = TextPath((0, 0), text, size=1, prop=FONT); s = cap / CAP_REF; ext = tp.get_extents()
    dx = cx - (ext.x0 + ext.width / 2) * s
    loops = []
    for l in tp.to_polygons(closed_only=True):
        l = np.array(l)
        if len(l) < 3:
            continue
        if np.allclose(l[0], l[-1]):
            l = l[:-1]
        loops.append(np.column_stack([l[:, 0] * s + dx, l[:, 1] * s + base_y]))
    return _orient(loops)

PIXEL_FONT = {
    "P": ["####.", "#...#", "#...#", "####.", "#....", "#....", "#...."],
    "O": [".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
    "L": ["#....", "#....", "#....", "#....", "#....", "#....", "#####"],
    "Y": ["#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."],
    "C": [".####", "#....", "#....", "#....", "#....", "#....", ".####"],
    "R": ["####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"],
    "A": [".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"],
    "F": ["#####", "#....", "#....", "####.", "#....", "#....", "#...."],
    "T": ["#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."],
}

def pixel_loops(text, x_left, cy, px):
    """The pixel lettering as one square per pixel (merged by the union), left edge at x_left, centre height cy (Y up)."""
    rows = [""] * 7
    for i, ch in enumerate(text):
        for r in range(7):
            rows[r] += ("." if i else "") + PIXEL_FONT[ch][r]
    sq = []
    for r, row in enumerate(rows):
        for c, ch in enumerate(row):
            if ch == "#":
                x0, y0 = x_left + c * px, cy + (3.5 - r - 1) * px
                sq.append(np.array([[x0, y0], [x0 + px, y0], [x0 + px, y0 + px], [x0, y0 + px]]))
    return sq, len(rows[0]) * px

def logo_loops(cx, cz, width):
    svg = os.path.join(HERE, "..", "..", "box", "enclosure", "logo-octavio.svg")
    d = re.search(r'\bd="([^"]+)"', open(svg).read()).group(1)
    loops = [np.array([[float(a), float(b)] for a, b in re.findall(r"[ML]\s*([-\d.]+)[ ,]([-\d.]+)", sub)])
             for sub in d.split("Z") if sub.strip()]
    allp = np.vstack(loops); lo, hi = allp.min(0), allp.max(0)
    s = width / (hi[0] - lo[0]); c = (lo + hi) / 2
    return _orient([np.column_stack([cx + (l[:, 0] - c[0]) * s, cz - (l[:, 1] - c[1]) * s]) for l in loops])

def extrude(loops, h):
    return m3.CrossSection([np.asarray(l, dtype=float) for l in loops]).extrude(h)

# ================================================================ shell
def make_shell():
    outer = rbox(0, 0, W, D, CORNER_R, FLOOR, ZTOP)
    shell = outer
    # keyboard section: no panel and no front wall over the keys; the part left of them is lowered to the keys' top
    shell -= box(KEY_X0, KEY_Y, KEY_X1, D + 5, FLOOR - 1, ZTOP + 1)
    shell -= box(-5, KEY_Y, KEY_X0, D + 5, Z_LEFT, ZTOP + 1)
    # inside
    shell -= rbox(WALL, WALL, W - WALL, KEY_Y + 0.01, CORNER_R - WALL, FLOOR - 1, ZP)   # stops at the panel's front edge
    shell -= box(KEY_X0 - 1, KEY_Y - 5, KEY_X1 + 1.5, KEY_Y + 1, FLOOR - 1, ZP)
    shell -= box(WALL, KEY_Y - 5, KEY_X0 - WALL, D - WALL, FLOOR - 1, Z_LEFT - PANEL)
    shell -= box(KEY_X1 + 1.5, KEY_Y - 5, W - WALL, D - WALL, FLOOR - 1, ZP)          # the thin right cheek, hollow

    adds, cut = [], []
    # corner posts down to the bottom plate, and posts on both sides of the seam (M3 inserts from below)
    CP = [(4, 4), (W - 4, 4), (4, D - 4), (W - 4, D - 4), (SPLIT_X - 8, 4.5), (SPLIT_X + 8, 4.5),
          (KEY_X0 - 4, D - 4), (KEY_X0 - 4, KEY_Y + 3)]
    for x, y in CP:
        top = Z_LEFT - PANEL + 0.1 if y > KEY_Y else ZP + 0.1
        if 3 < x < W - 3 and y < 121 and not (NOTCH[0] < x < NOTCH[1] and y < NOTCH[2]):
            top = ZP - BOARD_GAP - 1.6 - 3.0           # under the front board: the post stops below it (held by the walls)
        adds.append(cyl(x, y, 7, FLOOR, top))
        cut.append(cyl(x, y, 4.0, FLOOR - 1, FLOOR + 6))
    # front board posts (M3 inserts)
    for x, y in BOARD_HOLES:
        adds.append(cyl(x, y, 6.5, ZP - BOARD_GAP, ZP + 0.1))
        cut.append(cyl(x, y, 4.0, ZP - BOARD_GAP - 1, ZP - BOARD_GAP + 5))
    # screen bridge posts: two in the strip above the glass, two under the glass ledge left and right of the opening
    FZ1 = ZTOP - SCREEN_DEPTH - SCREEN_GAP
    SP = [(SCX - 43.75, 3.6), (SCX + 43.25, 3.6), (SCX - 69.3, SCY), (SCX + 69.3, SCY)]
    for x, y in SP:
        adds.append(cyl(x, y, 6, FZ1, ZP + 0.1))
        cut.append(cyl(x, y, 3.5, FZ1 - 1, FZ1 + 5))
    # seam: bosses under the panel and on the rear wall for the two joining bars (M3 inserts)
    for x in (SPLIT_X - 20, SPLIT_X - 8, SPLIT_X + 8, SPLIT_X + 20):
        adds.append(box(x - 4, WALL, x + 4, WALL + 9, ZP - 6, ZP + 0.1))
        cut.append(cyl(x, WALL + 4.5, 4.0, ZP - 7, ZP - 1))
    for x in (SPLIT_X - 15, SPLIT_X + 15):
        adds.append(box(x - 4, WALL - 0.1, x + 4, WALL + 6, FLOOR + 8, FLOOR + 30))
        cut.append(M.cylinder(5, 2.0, 2.0, SEG).rotate((-90, 0, 0)).translate((x, -(WALL + 6.5), FLOOR + 19)))
    # a skirt under the panel's front edge, over the back of the keys: hides the front board and the inside
    adds.append(box(WALL - 0.1, KEY_Y - 1.2, KEY_X1, KEY_Y, SKIRT_Z, ZP + 0.1))   # also closes the step over the wheels' part
    shell = shell + union(adds)

    # --- the panel
    z0, z1 = ZP - 1, ZTOP + 1
    cut.append(rbox(SCX - GL / 2 - GCLR, SCY - GWD / 2 - GCLR, SCX + GL / 2 + GCLR, SCY + GWD / 2 + GCLR, GR + GCLR,
                    ZTOP - LENS, z1))
    cut.append(rbox(SCX - OPEN_HX, SCY - OPEN_HY, SCX + OPEN_HX, SCY + OPEN_HY, 2, z0, ZTOP))
    for cx, cy in ENC_C:
        cut.append(cyl(cx, cy, 7.3, z0, z1))
        for k in range(12):
            a = math.radians(15 + 30 * k)
            cut.append(cyl(cx + 11 * math.cos(a), cy + 11 * math.sin(a), 2.0, z0, z1, 16))
    cut.append(cyl(*VOL_C, 7.3, z0, z1))
    jx, jy = JOY_C   # joystick: opening for its body and pots, pocket underneath for its push switch (Sinecraft)
    cut.append(rbox(jx - 8.6, jy - 9.9, jx + 9.9, jy + 7.1, 3, z0, z1))
    cut.append(box(jx - 5.0, jy + 6.0, jx + 5.0, jy + 12.1, ZP - 1, ZP + 1.5))
    for (cx, cy) in PART_C:
        cut.append(crect(cx, cy, 17.5 + 2 * CAP_GAP, 16.5 + 2 * CAP_GAP, 1.5 + CAP_GAP, z0, z1))
        cut.append(cyl(cx, cy - 10.85, 2.0, z0, z1, 16))
    for (cx, cy), dx in zip(PAGE_C, PAGE_LED_DX):
        cut.append(crect(cx, cy, 17.5 + 2 * CAP_GAP, 16.5 + 2 * CAP_GAP, 1.5 + CAP_GAP, z0, z1))
        cut.append(cyl(cx + dx, cy, 2.0, z0, z1, 16))
    for cx, cy in STEP_C:
        cut.append(crect(cx, cy, STEP_CAP[0] + 2 * CAP_GAP, STEP_CAP[1] + 2 * CAP_GAP, 1.5 + CAP_GAP, z0, z1))
    # the part left of the keys: wheel slots and the two OCT buttons
    for cx, cy in WHEEL_C:
        cut.append(crect(cx, cy, *WHEEL_SLOT, 2.5, Z_LEFT - PANEL - 1, Z_LEFT + 1))
    for cx, cy in OCT_C:
        cut.append(crect(cx, cy, OCT_CAP[0] + 2 * CAP_GAP, OCT_CAP[1] + 2 * CAP_GAP, 1.5, Z_LEFT - PANEL - 1, Z_LEFT + 1))

    # --- rear wall (as on the Sinecraft, from the HAT's jacks)
    zHat = FLOOR + PI_BOSS + 1.6 + PI_STANDOFF + 1.6
    for jy_ in (5.0, 18.0, 31.0, 48.3):                                    # MIDI IN, MIDI OUT, LINE IN, PHONES
        cut.append(rear_hole(piX(jy_ - 0.9), zHat + 2.6, 6.6))
    OUT_L, OUT_R = W - 99.0, W - 82.0
    cut.append(rear_hole(OUT_L, FLOOR + 18, 9.6))
    cut.append(rear_hole(OUT_R, FLOOR + 18, 9.6))
    cut.append(rear_slot(USB_X, FLOOR + 12, 12, 6.5))
    for ux in (USB_X - USB_EARS / 2, USB_X + USB_EARS / 2):
        cut.append(rear_hole(ux, FLOOR + 12, 3.3))
    shell = shell - union(cut)

    # --- white labels
    lab = []
    px = 0.7
    sq, w = pixel_loops("POLYCRAFT", 10.0, -9.0, px)
    lab.append(extrude(sq, INLAY).translate((0, 0, ZTOP - INLAY)))
    for text, cx, by, cap in [("VOLUME", VOL_C[0], 47.0, 2.6)] + \
            [(str(i + 1), x, y - 7.75 - 1.2, 2.0) for i, (x, y) in enumerate(STEP_C)]:
        lab.append(extrude(text_loops(text, cx, -by, cap), INLAY).translate((0, 0, ZTOP - INLAY)))
    for text, cx, by, cap in [("PITCH", WHEEL_C[0][0], 191.5, 2.2), ("MOD", WHEEL_C[1][0], 191.5, 2.2),
                              ("OCT", (OCT_C[0][0] + OCT_C[1][0]) / 2, 214.5, 2.2)]:
        lab.append(extrude(text_loops(text, cx, -by, cap), INLAY).translate((0, 0, Z_LEFT - INLAY)))
    # rear wall: logo and the connectors' names, read from behind (mirrored in x), 0.6 mm into the wall
    mirror = lambda loops, cx: [np.column_stack([2 * cx - l[:, 0], l[:, 1]])[::-1] for l in loops]
    rear = [("MIDI IN", piX(5.0 - 0.9), zHat + 9.0, 2.0), ("MIDI OUT", piX(18.0 - 0.9), zHat + 9.0, 2.0),
            ("LINE IN", piX(31.0 - 0.9), zHat + 9.0, 2.0), ("PHONES", piX(48.3 - 0.9), zHat + 9.0, 2.0),
            ("OUT L", OUT_L, FLOOR + 25.6, 2.4), ("OUT R", OUT_R, FLOOR + 25.6, 2.4), ("POWER", USB_X, FLOOR + 17.8, 2.4)]
    rl = mirror(logo_loops(110.0, 24.0, 70.0), 110.0)
    for text, cx, bz, cap in rear:
        rl += mirror(text_loops(text, cx, bz, cap), cx)
    lab.append(extrude(rl, INLAY).rotate((90, 0, 0)).translate((0, 0, 0)))
    labels = union(lab)
    shell = shell - labels
    return shell, labels, SP, FZ1, zHat

# ================================================================ bottom plate
def make_plate(SP_unused):
    plate = rbox(0, 0, W, D, CORNER_R, 0, FLOOR)
    adds, cut = [], []
    PH = [(3.5, 3.5), (61.5, 3.5), (3.5, 52.5), (61.5, 52.5)]               # Pi mounting holes (HAT coordinates)
    for hx, hy in PH:
        adds.append(cyl(piX(hy), piY(hx), 6.5, FLOOR - 0.1, FLOOR + PI_BOSS))
        cut.append(cyl(piX(hy), piY(hx), 3.5, FLOOR, FLOOR + PI_BOSS + 1))
    CP = [(4, 4), (W - 4, 4), (4, D - 4), (W - 4, D - 4), (SPLIT_X - 8, 4.5), (SPLIT_X + 8, 4.5),
          (KEY_X0 - 4, D - 4), (KEY_X0 - 4, KEY_Y + 3)]
    for x, y in CP:
        cut.append(cyl(x, y, 3.4, -1, FLOOR + 1))
        cut.append(cyl(x, y, 6.5, -1, 1.6))
    for fx in (20.0, W - 20.0):                                              # recesses for rubber feet
        for fy in (12.0, D - 12.0):
            cut.append(cyl(fx, fy, 12.5, -1, 1))
    plate = plate + union(adds) - union(cut)
    # lap joint: the left half keeps the lower 1.5 mm under x 205..215, the right half the upper 1.5 mm from x 195
    left = plate ^ (box(-1, -1, PLATE_SPLIT + 10, D + 1, -1, FLOOR / 2) + box(-1, -1, PLATE_SPLIT, D + 1, -1, FLOOR + 10))
    right = plate ^ (box(PLATE_SPLIT, -1, W + 1, D + 1, FLOOR / 2, FLOOR + 10) + box(PLATE_SPLIT + 10, -1, W + 1, D + 1, -1, FLOOR + 10))
    lap = []
    for y in (25.0, 75.0, 125.0, 175.0):                                     # M3 screws from below, inserts in the upper lap
        lap.append((PLATE_SPLIT + 5, y))
    for x, y in lap:
        left -= cyl(x, y, 3.4, -1, FLOOR) + cyl(x, y, 6.5, -1, 0.6)
        right -= cyl(x, y, 2.6, FLOOR / 2 - 0.5, FLOOR + 1)               # M3 self-tapping (or a short insert)
    return plate, left, right

# ================================================================ screen bridge
def make_bridge(SP, FZ1):
    FZ0 = FZ1 - 4
    ppx0, ppx1 = GL / 2 - PIPOST_FROM_END - 58, GL / 2 - PIPOST_FROM_END
    fr = rbox(SCX - 74.75, SCY - 48.75, SCX + 75.25, SCY + 45.75, 2, FZ0, FZ1) \
        - rbox(SCX - 65.75, SCY - 39.75, SCX + 65.75, SCY + 39.75, 2, FZ0 - 1, FZ1 + 1)
    for by in (SCY - 24.5, SCY + 24.5):
        fr += box(SCX - 74.75, by - 4.5, SCX + 75.25, by + 4.5, FZ0, FZ1)
    for x, y in SP:
        fr += cyl(x, y, 8, FZ0, FZ1)
    fr += box(SP[0][0] - 4, SP[0][1], SP[0][0] + 4, SCY - 46, FZ0, FZ1) + box(SP[1][0] - 4, SP[1][1], SP[1][0] + 4, SCY - 46, FZ0, FZ1)
    for x, y in SP:
        fr -= cyl(x, y, 2.9, FZ0 - 1, FZ1 + 1)
    for by in (SCY - 24.5, SCY + 24.5):
        for sgn in (-1, 1):
            a, b = SCX + sgn * ppx0, SCX + sgn * ppx1
            fr -= rbox(min(a, b) - 1.45, by - 1.45, max(a, b) + 1.45, by + 1.45, 1.45, FZ0 - 1, FZ1 + 1)
    return fr

# ================================================================ joining bars
def make_bars():
    top = box(SPLIT_X - 25, WALL + 0.3, SPLIT_X + 25, WALL + 8.7, ZP - 10, ZP - 6.2)
    for x in (SPLIT_X - 20, SPLIT_X - 8, SPLIT_X + 8, SPLIT_X + 20):
        top -= cyl(x, WALL + 4.5, 3.4, ZP - 11, ZP - 5)
    rear = box(SPLIT_X - 21, WALL + 6.2, SPLIT_X + 21, WALL + 10.2, FLOOR + 9, FLOOR + 29)
    for x in (SPLIT_X - 15, SPLIT_X + 15):
        rear -= M.cylinder(10, 1.7, 1.7, SEG).rotate((-90, 0, 0)).translate((x, -(WALL + 12), FLOOR + 19))
    return top, rear

# ================================================================ step caps (translucent): the Sinecraft cap's underside
def make_step_caps():
    P = CHOC_TOP - 1.3                                 # plate underside above the board
    T = (ZTOP + CAP_RAISE) - (ZP - BOARD_GAP)          # cap top above the board
    w, h = STEP_CAP
    def rb(ww, hh, r, z0, z1):
        return rbox(-ww / 2, -hh / 2, ww / 2, hh / 2, r, z0, z1)
    body = M.batch_hull([rb(w, h, 1.5, P, T - 0.6), rb(w - 1.2, h - 1.2, 0.9, T - 0.01, T)])
    body += rb(w, h, 1.5, P - 1.2, P) - rb(w - 2, h - 2, 0.5, P - 2, P)
    out = {}
    for leg in (1.25, 1.30, 1.35):
        c = body
        for lx in (-2.85, 2.85):
            c += box(lx - leg / 2, -1.5, lx + leg / 2, 1.5, P - 3.0, P + 0.01)
        one = c.rotate((180, 0, 0)).translate((0, 0, T))
        out[leg] = union([one.translate((16.0 * (i % 8), -18.0 * (i // 8), 0)) for i in range(16)])
    return out, T

# ================================================================ writing
def write_stl(m, name):
    mesh = m.to_mesh()
    v = np.asarray(mesh.vert_properties)[:, :3].astype(np.float32)
    t = np.asarray(mesh.tri_verts).astype(np.int64)
    a, b, c = v[t[:, 0]], v[t[:, 1]], v[t[:, 2]]
    n = np.cross(b - a, c - a); n /= (np.linalg.norm(n, axis=1)[:, None] + 1e-12)
    rec = np.zeros(len(t), dtype=[("n", "<f4", 3), ("a", "<f4", 3), ("b", "<f4", 3), ("c", "<f4", 3), ("x", "<u2")])
    rec["n"], rec["a"], rec["b"], rec["c"] = n, a, b, c
    with open(os.path.join(HERE, name), "wb") as f:
        f.write(b"Polycraft enclosure".ljust(80, b" "))
        f.write(np.uint32(len(t)).tobytes())
        f.write(rec.tobytes())
    ok = "ok" if m.status() == m3.Error.NoError else "ERREUR"
    print(f"{name}: {len(t)} triangles, {m.volume() / 1000:.0f} cm3, {ok}")

def board_solid():
    loops = [np.array([(x, -y) for x, y in BOARD_OUTLINE][::-1])]
    zb = ZP - BOARD_GAP
    return extrude(loops, 1.6 + 2.5).translate((0, 0, zb - 1.6 - 2.5)), extrude(loops, BOARD_GAP - 0.01).translate((0, 0, zb))

def main():
    shell, labels, SP, FZ1, zHat = make_shell()
    plate, plate_l, plate_r = make_plate(SP)
    bridge = make_bridge(SP, FZ1)
    bar_top, bar_rear = make_bars()
    caps, T = make_step_caps()

    left_cut = box(-10, -10, SPLIT_X, D + 10, -10, 100)
    right_cut = box(SPLIT_X, -10, W + 10, D + 10, -10, 100)
    write_stl(shell ^ left_cut, "polycraft-capot-gauche.stl")
    write_stl(shell ^ right_cut, "polycraft-capot-droite.stl")
    write_stl(labels ^ left_cut, "polycraft-inscriptions-gauche.stl")
    write_stl(labels ^ right_cut, "polycraft-inscriptions-droite.stl")
    write_stl(plate_l, "polycraft-fond-gauche.stl")
    write_stl(plate_r, "polycraft-fond-droite.stl")
    write_stl(bridge.translate((0, 0, -(FZ1 - 4))), "polycraft-cadre.stl")
    write_stl(bar_top, "polycraft-eclisse-dessus.stl")
    write_stl(bar_rear, "polycraft-eclisse-arriere.stl")
    for leg, m in caps.items():
        write_stl(m, f"polycraft-capuchons-pas-{leg:.2f}.stl")

    # --- checks against the parts inside
    board, above = board_solid()
    for x, y in BOARD_HOLES:
        above -= cyl(x, y, 7.2, ZP - BOARD_GAP - 1, ZP + 1)
    pi = box(piX(56.5) - 1, piY(-21), piX(0) + 1, piY(85) + 3, FLOOR + PI_BOSS, zHat + 7)
    disp_hx1 = SCX + GL / 2 - RH_END
    screen = rbox(SCX - GL / 2, SCY - GWD / 2, SCX + GL / 2, SCY + GWD / 2, GR, ZTOP - LENS, ZTOP) \
        + box(disp_hx1 - RH_L, SCY - RH_W / 2, disp_hx1, SCY + RH_W / 2, ZTOP - 8.5, ZTOP - LENS)
    v = lambda a, b: (a ^ b).volume()
    print(f"interferences (mm3): capot/carte {v(shell, board):.2f}  capot/composants {v(shell, above):.2f}  "
          f"capot/Pi {v(shell, pi):.2f}  capot/ecran {v(shell, screen):.2f}  carte/Pi {v(board, pi):.2f}  "
          f"cadre/carte {v(bridge, board):.2f}  cadre/Pi {v(bridge, pi):.2f}  cadre/ecran {v(bridge, screen):.2f}  "
          f"eclisses/carte {v(bar_top + bar_rear, board + above):.2f}")
    print(f"moities du capot: {SPLIT_X:.1f} et {W - SPLIT_X:.1f} x {D:.0f} mm ; fond: {PLATE_SPLIT + 10:.0f} et {W - PLATE_SPLIT:.0f} x {D:.0f} mm")
    print(f"capuchons des pas: {STEP_CAP[0]} x {STEP_CAP[1]} mm, {T:.1f} mm de haut au-dessus de la carte")

    # --- assembly for the 3D view (GLB)
    try:
        import trimesh
        def tm(m, color):
            mesh = m.to_mesh()
            t = trimesh.Trimesh(np.asarray(mesh.vert_properties)[:, :3], np.asarray(mesh.tri_verts), process=False)
            t.visual.face_colors = color
            return t
        sc = trimesh.Scene()
        sc.add_geometry(tm(shell ^ left_cut, [28, 28, 30, 255]), node_name="capot gauche")
        sc.add_geometry(tm(shell ^ right_cut, [34, 34, 36, 255]), node_name="capot droite")
        sc.add_geometry(tm(labels, [240, 240, 240, 255]), node_name="inscriptions")
        sc.add_geometry(tm(plate_l, [40, 40, 44, 255]), node_name="fond gauche")
        sc.add_geometry(tm(plate_r, [46, 46, 50, 255]), node_name="fond droite")
        sc.add_geometry(tm(bridge, [80, 80, 90, 255]), node_name="cadre")
        sc.add_geometry(tm(board, [25, 110, 60, 255]), node_name="carte de facade")
        sc.add_geometry(tm(screen, [10, 10, 12, 255]), node_name="ecran")
        sc.add_geometry(tm(pi, [40, 120, 40, 255]), node_name="Pi + HAT")
        sc.add_geometry(tm(bar_top + bar_rear, [200, 120, 40, 255]), node_name="eclisses")
        sc.export(os.path.join(HERE, "polycraft-assemblage.glb"))
        print("polycraft-assemblage.glb")
    except Exception as e:
        print("pas de vue 3D:", e)

if __name__ == "__main__":
    main()
