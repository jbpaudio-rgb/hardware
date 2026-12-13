# ocTavio LITTLE MOON - front panel PCB (220 x 120 mm, black mask, white silk, ENIG gold accents).
# Same coordinates as the 3D model and the main-board controls (CTRL list, exported to controls.json).
import math, json, uuid, numpy as np, sys, os
OUT = sys.argv[1] if len(sys.argv) > 1 else "/home/claude/moon/panel"
os.makedirs(OUT, exist_ok=True)
def U(): return str(uuid.uuid4())
def q(s): return '"' + str(s).replace('"', '\\"') + '"'
def f(v):
    s = f"{v:.4f}".rstrip('0').rstrip('.')
    return "0" if s in ("-0", "") else s
W, H = 220.0, 120.0
OX, OY = 20.0, 20.0                     # panel top-left on the KiCad sheet
M = 14.0; PITCH = (W - 2 * M) / 7
cx = lambda i: M + PITCH * (i + 0.5)
ROWS = [(49, [("OSCILLATORS", 4), ("CONTROLLERS", 3)], ["RANGE 1", "RANGE 2", "DETUNE 2", "DETUNE 3", "GLIDE", "LFO RATE", "MOD AMOUNT"]),
        (77, [("MIXER", 4), ("FILTER", 3)], ["VCO 1", "VCO 2", "VCO 3 / NOISE", "FEEDBACK", "CUTOFF", "EMPHASIS", "CONTOUR"]),
        (105, [("FILTER CONTOUR", 3), ("LOUDNESS CONTOUR", 3), ("OUTPUT", 1)], ["ATTACK", "DECAY", "SUSTAIN", "ATTACK", "DECAY", "SUSTAIN", "VOLUME"])]
SW = [("WAVE 1", ["SAW", "TRI", "SQR"]), ("WAVE 2", ["SAW", "TRI", "SQR"]), ("WAVE 3", ["SAW", "TRI", "SQR"]),
      ("OSC 3", ["VCO", "NOISE"]), ("MOD TO", ["PITCH", "FILTER"]), ("DECAY", ["OFF", "ON"])]
TOG_Y = 22.0
HOLE = {"POT": 7.2, "RANGE": 9.4, "TOG": 6.2, "LED": 3.2, "SCREW": 3.2}

pcb, CTRL = [], []
def silk_text(t, x, y, size, th, just=""):
    j = f" (justify {just})" if just else ""
    pcb.append(f'  (gr_text {q(t)} (at {f(OX + x)} {f(OY + y)}) (layer "F.SilkS") (tstamp {q(U())}) (effects (font (size {f(size)} {f(size)}) (thickness {f(th)})){j}))')
def line(x1, y1, x2, y2, w, layer="F.SilkS"):
    pcb.append(f'  (gr_line (start {f(OX + x1)} {f(OY + y1)}) (end {f(OX + x2)} {f(OY + y2)}) (stroke (width {f(w)}) (type solid)) (layer {q(layer)}) (tstamp {q(U())}))')
def rect(x1, y1, x2, y2, layers):
    for L in layers:
        pcb.append(f'  (gr_rect (start {f(OX + x1)} {f(OY + y1)}) (end {f(OX + x2)} {f(OY + y2)}) (stroke (width 0) (type solid)) (fill solid) (layer {q(L)}) (tstamp {q(U())}))')
def poly(pts, layers):
    for L in layers:
        xy = " ".join(f"(xy {f(OX + x)} {f(OY + y)})" for x, y in pts)
        pcb.append(f'  (gr_poly (pts {xy}) (stroke (width 0) (type solid)) (fill solid) (layer {q(L)}) (tstamp {q(U())}))')
def hole(x, y, d):
    pcb.append(f'''  (footprint "octavio_moon:Hole" (layer "F.Cu") (at {f(OX + x)} {f(OY + y)})
    (attr exclude_from_pos_files exclude_from_bom)
    (fp_text reference "H" (at 0 0) (layer "F.Fab") hide (effects (font (size 0.5 0.5) (thickness 0.08))))
    (fp_text value "hole" (at 0 0) (layer "F.Fab") hide (effects (font (size 0.5 0.5) (thickness 0.08))))
    (pad "" np_thru_hole circle (at 0 0) (size {f(d)} {f(d)}) (drill {f(d)}) (layers "*.Cu" "*.Mask")))''')
GOLD = ["F.Cu", "F.Mask"]   # bare copper, ENIG -> gold

# --- logo ocTavio (white), T in gold
LM = np.load("/home/claude/moon/logo_mask.npy")
LW = 32.0; px = LW / LM.shape[1]; LH = LM.shape[0] * px
LX, LY = M, 11.0 - LH / 2
isT = np.zeros_like(LM)
for c in range(82, 134):
    for r in range(LM.shape[0]):
        if r < 14 or 100 <= c <= 115: isT[r, c] = LM[r, c]
for r in range(LM.shape[0]):
    for layers, mask in ((["F.SilkS"], LM & ~isT), (GOLD, isT)):
        c = 0; row = mask[r]
        while c < len(row):
            if row[c]:
                s = c
                while c < len(row) and row[c]: c += 1
                rect(LX + s * px, LY + r * px, LX + c * px, LY + (r + 1) * px, layers)
            else: c += 1

# --- LITTLE MOON + gold crescent
NAME_X = W - M - 36.5
silk_text("LITTLE MOON", NAME_X, 11.0, 4.0, 0.7, "left")
mc = (NAME_X - 5.0, 11.0); r1, r2, off = 2.6, 2.4, (1.2, -0.8)
from shapely.geometry import Point
cres = Point(mc).buffer(r1, 128).difference(Point(mc[0] + off[0], mc[1] + off[1]).buffer(r2, 128))
poly(list(cres.exterior.coords)[:-1], GOLD)

# --- switches row
for i, (name, opts) in enumerate(SW):
    x = cx(i)
    hole(x, TOG_Y, HOLE["TOG"]); CTRL.append(dict(kind="TOG", name=name, x=x, y=TOG_Y))
    silk_text(name, x, 30.2, 1.9, 0.33)
    ys = [17.0, 22.0, 27.0] if len(opts) == 3 else [18.5, 25.5]
    for t, y in zip(opts, ys): silk_text(t, x + 5.0, y, 1.45, 0.26, "left")
# rev 0.2 : the KiCad LED_D3.0mm origin is pad 1; the LED body centre is 1.27 mm to the right
LED_DX = 1.27
hole(cx(6) + LED_DX, TOG_Y, HOLE["LED"]); CTRL.append(dict(kind="LED", name="MIDI", x=cx(6), y=TOG_Y, hole_dx=LED_DX))
silk_text("MIDI", cx(6) + LED_DX, 30.2, 1.9, 0.33)

# --- knob rows
for (ry, secs, labels) in ROWS:
    c = 0
    for (t, n) in secs:
        x0, x1, y = M + PITCH * c + 0.6, M + PITCH * (c + n) - 0.6, ry - (14.0 if ry == 49 else 12.5)
        silk_text(t, (x0 + x1) / 2, y, 2.2, 0.4)
        tw = len(t) * 2.2 * 0.95 / 2 + 2.5
        rect(x0, y - 0.35, (x0 + x1) / 2 - tw, y + 0.35, GOLD)
        rect((x0 + x1) / 2 + tw, y - 0.35, x1, y + 0.35, GOLD)
        c += n
    for i, t in enumerate(labels):
        x = cx(i); rng = t.startswith("RANGE")
        hole(x, ry, HOLE["RANGE" if rng else "POT"])
        CTRL.append(dict(kind="RANGE" if rng else "POT", name=t, x=x, y=ry))
        silk_text(t, x, ry + 10.6, 1.8, 0.32)
        n = 6 if rng else 11
        for j in range(n):
            a = math.radians(-135 + 270 * j / (n - 1))
            r_in, r_out = (8.7, 9.9) if rng else (8.7, 9.8)
            line(x + r_in * math.sin(a), ry - r_in * math.cos(a), x + r_out * math.sin(a), ry - r_out * math.cos(a), 0.35)
        if rng:
            for j, lab in enumerate(["LO", "32'", "16'", "8'", "4'", "2'"]):
                a = math.radians(-135 + 270 * j / 5)
                silk_text(lab, x + 11.3 * math.sin(a), ry - 11.3 * math.cos(a), 1.3, 0.24)

# --- corner screws M3
for (x, y) in ((5, 5), (W - 5, 5), (5, H - 5), (W - 5, H - 5)):
    hole(x, y, HOLE["SCREW"]); CTRL.append(dict(kind="SCREW", name="M3", x=x, y=y))
pcb.append(f'  (gr_rect (start {f(OX)} {f(OY)}) (end {f(OX + W)} {f(OY + H)}) (stroke (width 0.1) (type solid)) (fill none) (layer "Edge.Cuts") (tstamp {q(U())}))')
pcb.append(f'  (gr_text "ocTavio LITTLE MOON - facade rev 0.2 - FR-4 1,6 mm, vernis noir, serigraphie blanche, ENIG" (at {f(OX + W/2)} {f(OY + 60)}) (layer "B.SilkS") (tstamp {q(U())}) (effects (font (size 2 2) (thickness 0.3)) (justify mirror)))')

head = '''(kicad_pcb (version 20221018) (generator pcbnew)
  (general (thickness 1.6))
  (paper "A3")
  (title_block (title "ocTavio LITTLE MOON - facade") (company "ocTavio / Sinecraft") (rev "0.2"))
  (layers
    (0 "F.Cu" signal) (31 "B.Cu" signal)
    (34 "B.Paste" user) (35 "F.Paste" user)
    (36 "B.SilkS" user "B.Silkscreen") (37 "F.SilkS" user "F.Silkscreen")
    (38 "B.Mask" user) (39 "F.Mask" user)
    (40 "Dwgs.User" user "User.Drawings") (41 "Cmts.User" user "User.Comments")
    (44 "Edge.Cuts" user) (45 "Margin" user)
    (46 "B.CrtYd" user "B.Courtyard") (47 "F.CrtYd" user "F.Courtyard")
    (48 "B.Fab" user) (49 "F.Fab" user)
  )
  (setup (pad_to_mask_clearance 0))
  (net 0 "")
'''
open(f"{OUT}/octavio-little-moon-facade.kicad_pcb", "w").write(head + "\n".join(pcb) + "\n)\n")
open(f"{OUT}/octavio-little-moon-facade.kicad_pro", "w").write(json.dumps({"meta": {"filename": "octavio-little-moon-facade.kicad_pro", "version": 1}}))
json.dump(dict(W=W, H=H, controls=CTRL), open(f"{OUT}/controls.json", "w"), indent=1)
print(len(CTRL), "controls/holes")
