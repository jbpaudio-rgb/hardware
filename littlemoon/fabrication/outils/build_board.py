# ocTavio LITTLE MOON - main board : footprints, nets, outline, fixed front-panel controls, automatic placement.
# Coordinates = front-panel coordinates (mm, origin = panel top-left, y towards the front edge), offset by ORG.
import pcbnew, json, re, os, sys, math, glob
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
P = json.load(open("/home/claude/moon/out/netlist.json"))
P = [p for p in P if p.get("board", "MAIN") == "MAIN"]
CTRL = json.load(open("/home/claude/moon/panel/controls.json"))["controls"]
LIB = "/usr/share/kicad/footprints"
EUR = "/home/claude/jbpaudio-rgb/eurorack/VCO/octavio_mu.pretty"
ORG = (50.0, 50.0)                       # panel (0,0) on the KiCad sheet
mm = pcbnew.FromMM
def V(x, y): return pcbnew.VECTOR2I(mm(ORG[0] + x), mm(ORG[1] + y))

board = pcbnew.BOARD()
board.SetCopperLayerCount(4)
ds = board.GetDesignSettings()
ds.SetCopperLayerCount(4)
ds.m_TrackMinWidth = mm(0.15); ds.m_MinClearance = mm(0.15); ds.m_ViasMinSize = mm(0.5)
nc = ds.m_NetSettings.m_DefaultNetClass
nc.SetClearance(mm(0.2)); nc.SetTrackWidth(mm(0.25)); nc.SetViaDiameter(mm(0.6)); nc.SetViaDrill(mm(0.3))

NETS = {}
def net(n):
    if n not in NETS:
        ni = pcbnew.NETINFO_ITEM(board, n); board.Add(ni); NETS[n] = ni
    return NETS[n]

# ---------------------------------------------------------------- custom footprints (KiCad 8 files -> rebuilt for v7)
def pad(fp, num, x, y, shape, sx, sy, drill=None, oval=None, smd=False):
    p = pcbnew.PAD(fp)
    p.SetNumber(num)
    p.SetShape({"rect": pcbnew.PAD_SHAPE_RECT, "circle": pcbnew.PAD_SHAPE_CIRCLE, "oval": pcbnew.PAD_SHAPE_OVAL,
                "roundrect": pcbnew.PAD_SHAPE_ROUNDRECT}[shape])
    p.SetSize(pcbnew.VECTOR2I(mm(sx), mm(sy)))
    if smd:
        p.SetAttribute(pcbnew.PAD_ATTRIB_SMD); p.SetLayerSet(p.SMDMask())
    else:
        p.SetAttribute(pcbnew.PAD_ATTRIB_PTH); p.SetLayerSet(p.PTHMask())
        if oval:
            p.SetDrillShape(pcbnew.PAD_DRILL_SHAPE_OBLONG); p.SetDrillSize(pcbnew.VECTOR2I(mm(oval[0]), mm(oval[1])))
        else:
            p.SetDrillSize(pcbnew.VECTOR2I(mm(drill), mm(drill)))
    p.SetPos0(pcbnew.VECTOR2I(mm(x), mm(y))); p.SetPosition(pcbnew.VECTOR2I(mm(x), mm(y)))
    fp.Add(p)
def from_v8(name):
    s = open(f"{EUR}/{name}.kicad_mod").read()
    fp = pcbnew.FOOTPRINT(board); fp.SetFPID(pcbnew.LIB_ID("octavio_moon", name))
    for m in re.finditer(r'\(pad "([^"]*)" (\w+) (\w+) \(at ([-\d.]+) ([-\d.]+)[^)]*\) \(size ([\d.]+) ([\d.]+)\)(?: \(drill (oval )?([\d.]+)(?: ([\d.]+))?\))?', s):
        num, kind, shape, x, y, sx, sy, ov, d1, d2 = m.groups()
        smd = kind == "smd"
        pad(fp, num, float(x), float(y), shape, float(sx), float(sy), None if smd else float(d1),
            (float(d1), float(d2)) if ov else None, smd)
    return fp
def toggle_dpdt(name):
    fp = pcbnew.FOOTPRINT(board); fp.SetFPID(pcbnew.LIB_ID("octavio_moon", name))
    for i, (x, y) in enumerate([(-2.54, -2.54), (-2.54, 0), (-2.54, 2.54), (2.54, -2.54), (2.54, 0), (2.54, 2.54)]):
        pad(fp, str(i + 1), x, y, "rect" if i == 0 else "circle", 1.8, 1.8, 1.1)
    return fp
CUSTOM = {"octavio_mu:Pot_Alpha_9mm_Vertical": lambda: from_v8("Pot_Alpha_9mm_Vertical"),
          "octavio_mu:Rotary_SR16_1P8T": lambda: from_v8("Rotary_SR16_1P8T"),
          "octavio_mu:Toggle_SPDT_Dailywell_2MS1": lambda: from_v8("Toggle_SPDT_Dailywell_2MS1"),
          "octavio_mu:Trim_SMD_Bourns_3314J": lambda: from_v8("Trim_SMD_Bourns_3314J"),
          "octavio_mu:Toggle_DPDT_Dailywell_2MD1": lambda: toggle_dpdt("Toggle_DPDT_Dailywell_2MD1"),
          "octavio_mu:Toggle_DPDT_ONONON": lambda: toggle_dpdt("Toggle_DPDT_ONONON")}
ALIAS = {"Package_TO_SOT_SMD:SOT-457": "Package_TO_SOT_SMD:SOT-23-6",
         "Potentiometer_THT:Potentiometer_Bourns_3362P_Vertical": "octavio_mu:Trim_SMD_Bourns_3314J"}
def load_fp(fpid):
    fpid = ALIAS.get(fpid, fpid)
    if fpid in CUSTOM: return CUSTOM[fpid]()
    lib, name = fpid.split(":")
    return pcbnew.FootprintLoad(f"{LIB}/{lib}.pretty", name)

# logical pins -> pads for parts whose symbol pins differ from the footprint
def pinmap(p):
    pins = dict(p["pins"])
    if p["kind"] == "TOG3":                     # DPDT ON-ON-ON wired as SP3T : C = pad 2, UP = 1, MID = 4, DOWN = 6, bridge 3-5
        br = p["ref"] + "_BR"
        return {"2": pins["C"], "1": pins["1"], "4": pins["2"], "6": pins["3"], "3": br, "5": br}
    if p["kind"] == "TRIM" and "3362" in p["fp"]:
        return pins
    return pins

# ---------------------------------------------------------------- outline : panel area minus corner screw bosses
X0, Y0, X1, Y1, NOTCH = 2.0, 2.5, 218.0, 117.5, 10.0
pts = [(X0 + NOTCH, Y0), (X1 - NOTCH, Y0), (X1 - NOTCH, Y0 + NOTCH), (X1, Y0 + NOTCH), (X1, Y1 - NOTCH), (X1 - NOTCH, Y1 - NOTCH),
       (X1 - NOTCH, Y1), (X0 + NOTCH, Y1), (X0 + NOTCH, Y1 - NOTCH), (X0, Y1 - NOTCH), (X0, Y0 + NOTCH), (X0 + NOTCH, Y0 + NOTCH)]
for a, b in zip(pts, pts[1:] + pts[:1]):
    s = pcbnew.PCB_SHAPE(board); s.SetShape(pcbnew.SHAPE_T_SEGMENT); s.SetStart(V(*a)); s.SetEnd(V(*b))
    s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(mm(0.1)); board.Add(s)
def inside(x, y, m=0.6):
    if not (X0 + m <= x <= X1 - m and Y0 + m <= y <= Y1 - m): return False
    for cx_, cy_ in ((X0, Y0), (X1, Y0), (X0, Y1), (X1, Y1)):
        if abs(x - cx_) < NOTCH + m and abs(y - cy_) < NOTCH + m: return False
    return True

# ---------------------------------------------------------------- create all footprints
FPS = {}
for p in P:
    fp = load_fp(p["fp"])
    fp.SetReference(p["ref"]); fp.SetValue(p["val"])
    pm = pinmap(p)
    for pd in fp.Pads():
        n = pm.get(pd.GetNumber())
        if n: pd.SetNet(net(n))
    board.Add(fp); FPS[p["ref"]] = (fp, p)

# ---------------------------------------------------------------- fixed parts (top side, under the panel holes)
by_name = {}
for c in CTRL: by_name.setdefault((c["kind"], c["name"]), []).append(c)
used = set()
def ctrl(kind, name):
    for c in by_name.get((kind, name), []):
        k = (kind, name, c["x"], c["y"])
        if k not in used: used.add(k); return c
    raise KeyError((kind, name))
FIXED = {}
order_env = {"FILTER CONTOUR": 0, "LOUDNESS CONTOUR": 1}
for ref, (fp, p) in FPS.items():
    lab = p.get("panel")
    if not lab: continue
    if p["kind"] == "RANGE": c = ctrl("RANGE", lab)
    elif p["kind"] in ("POT",):
        # ATTACK / DECAY / SUSTAIN exist twice : pick by contour (filter = left, loudness = right)
        cands = sorted(by_name[("POT", lab)], key=lambda c: c["x"])
        if len(cands) > 1:
            c = cands[0] if p["sec"].startswith("FILTER CONTOUR") else cands[1]
        else: c = cands[0]
    elif p["kind"] in ("TOG3", "SPDT", "DPDT"): c = ctrl("TOG", lab)
    elif lab == "MIDI LED": c = ctrl("LED", "MIDI")
    else: raise ValueError(lab)
    FIXED[ref] = (c["x"], c["y"])
    fp.SetPosition(V(c["x"], c["y"]))
FIXED_EXTRA = {}
for ref, (fp, p) in FPS.items():
    if p["kind"] == "IDC16":
        fp.SetOrientationDegrees(90); fp.SetPosition(V(104.0, 9.0)); FIXED[ref] = (104.0, 9.0)
    if p["kind"] == "CONN3":
        fp.SetPosition(V(212.0, 30.0)); FIXED[ref] = (212.0, 30.0)
    if p["val"] == "LED MIDI":
        pass
print("fixed", len(FIXED))

# ---------------------------------------------------------------- occupancy grid (bottom side SMD placement)
RES = 0.25
GW, GH = int(222 / RES), int(122 / RES)
occ = np.zeros((GH, GW), bool)
def mark(x0, y0, x1, y1):
    occ[max(0, int(y0 / RES)):int(math.ceil(y1 / RES)), max(0, int(x0 / RES)):int(math.ceil(x1 / RES))] = True
def free(x0, y0, x1, y1):
    if x0 < 0 or y0 < 0: return False
    return not occ[int(y0 / RES):int(math.ceil(y1 / RES)), int(x0 / RES):int(math.ceil(x1 / RES))].any()
def bbox(fp, margin):
    bb = fp.GetBoundingBox(False, False)
    return (pcbnew.ToMM(bb.GetX()) - ORG[0] - margin, pcbnew.ToMM(bb.GetY()) - ORG[1] - margin,
            pcbnew.ToMM(bb.GetRight()) - ORG[0] + margin, pcbnew.ToMM(bb.GetBottom()) - ORG[1] + margin)
for ref in FIXED:   # through-hole pads block the bottom too
    fp = FPS[ref][0]
    for pd in fp.Pads():
        b = pd.GetBoundingBox(); m = 0.5
        mark(pcbnew.ToMM(b.GetX()) - ORG[0] - m, pcbnew.ToMM(b.GetY()) - ORG[1] - m, pcbnew.ToMM(b.GetRight()) - ORG[0] + m, pcbnew.ToMM(b.GetBottom()) - ORG[1] + m)
# keep the outline margin and the notches
for gy in range(GH):
    for gx in range(0, GW, 1):
        pass
yy, xx = np.mgrid[0:GH, 0:GW] * RES
bad = (xx < X0 + 1) | (xx > X1 - 1) | (yy < Y0 + 1) | (yy > Y1 - 1)
for cx_, cy_ in ((X0, Y0), (X1, Y0), (X0, Y1), (X1, Y1)):
    bad |= (abs(xx - cx_) < NOTCH + 1) & (abs(yy - cy_) < NOTCH + 1)
occ |= bad

REG = [("VCO 1", (2, 33, 74, 63)), ("VCO 2", (74, 33, 146, 63)), ("VCO 3", (146, 33, 218, 63)),
       ("NOISE", (60, 2, 120, 34)), ("WAVE", (60, 2, 120, 34)),
       ("MIXER", (2, 62, 70, 92)), ("VCF", (70, 62, 218, 92)),
       ("FILTER CONTOUR", (2, 90, 78, 118)), ("LOUDNESS CONTOUR", (76, 90, 150, 118)), ("DECAY", (76, 90, 150, 118)),
       ("VCA", (148, 90, 218, 118)), ("OUTPUT", (148, 90, 218, 118)),
       ("RP2040", (118, 2, 218, 34)), ("USB", (118, 2, 218, 34)), ("MIDI", (118, 2, 218, 34)), ("DAC", (118, 2, 218, 34)),
       ("GATE", (118, 2, 218, 34)), ("NAPPE", (90, 2, 130, 34)), ("ALIMENTATION", (2, 2, 62, 34))]
def region(sec):
    for k, r in REG:
        if sec.startswith(k): return r
    return (2, 2, 218, 118)

netpos = {}
movable = [r for r in FPS if r not in FIXED]
for ref in movable:
    fp = FPS[ref][0]
    fp.SetPosition(V(0, 0)); fp.Flip(V(0, 0), False)   # bottom side
# RP2040 first, at a fixed spot, with a 3 mm free corridor all around its 0.4 mm pads (escape room)
MCU = next(r for r in movable if FPS[r][1]["val"] == "RP2040")
fpm = FPS[MCU][0]; fpm.SetOrientationDegrees(0); fpm.SetPosition(V(132.0, 14.0))
bm = bbox(fpm, 3.2); mark(*bm)
for pd in fpm.Pads():
    if pd.GetNetname(): netpos.setdefault(pd.GetNetname(), []).append((132.0, 14.0))
movable.remove(MCU)
ICS = [r for r in movable if re.match(r"U\d", r)]
size = lambda r: (lambda b: (b[2] - b[0]) * (b[3] - b[1]))(bbox(FPS[r][0], 0))

# IC anchors : spread the ICs of each region on a grid
by_reg = {}
for r in ICS: by_reg.setdefault(region(FPS[r][1]["sec"]), []).append(r)
anchor = {}
for reg, refs in by_reg.items():
    x0, y0, x1, y1 = reg
    n = len(refs); cols = max(1, round(math.sqrt(n * (x1 - x0) / max(1, (y1 - y0)))))
    rows = math.ceil(n / cols)
    for i, r in enumerate(refs):
        cx_ = x0 + (x1 - x0) * ((i % cols) + 0.5) / cols
        cy_ = y0 + (y1 - y0) * ((i // cols) + 0.5) / rows
        anchor[r] = (cx_, cy_)

def place(ref, target, reg):
    fp = FPS[ref][0]
    best = None
    for rad10 in range(0, 900):
        rad = rad10 * 0.25
        steps = max(8, int(2 * math.pi * rad / 0.5))
        for k in range(steps):
            t = 2 * math.pi * k / steps
            x = round((target[0] + rad * math.cos(t)) * 4) / 4; y = round((target[1] + rad * math.sin(t)) * 4) / 4
            inreg = reg[0] <= x <= reg[2] and reg[1] <= y <= reg[3]
            if not inreg and rad < 60: continue
            for rot in (0, 90):
                fp.SetOrientationDegrees(rot + 180 if fp.IsFlipped() else rot) if False else fp.SetOrientationDegrees(rot)
                fp.SetPosition(V(x, y))
                b = bbox(fp, 0.25)
                if free(*b) and inside(b[0], b[1], 0.3) and inside(b[2], b[3], 0.3) and inside(b[0], b[3], 0.3) and inside(b[2], b[1], 0.3):
                    best = (x, y, rot, b); break
            if best: break
        if best: break
    if not best: raise RuntimeError("no room for " + ref)
    fp.SetOrientationDegrees(best[2]); fp.SetPosition(V(best[0], best[1]))
    mark(*best[3])
    for pd in fp.Pads():
        if pd.GetNetname(): netpos.setdefault(pd.GetNetname(), []).append((best[0], best[1]))

POWER = {"GND", "+12V", "-12V", "3V3", "3V3A", "+5V", "1V1"}
for r in sorted(ICS, key=lambda r: -size(r)):
    place(r, anchor[r], region(FPS[r][1]["sec"]))
for ref in FIXED:
    x, y = FIXED[ref]
    for pd in FPS[ref][0].Pads():
        if pd.GetNetname(): netpos.setdefault(pd.GetNetname(), []).append((x, y))
rest = sorted([r for r in movable if r not in ICS], key=lambda r: -size(r))
for r in rest:
    fp, p = FPS[r]
    nets = [n for n in p["pins"].values() if n and n not in POWER]
    pts_ = [q for n in nets for q in netpos.get(n, [])]
    reg = region(p["sec"])
    tgt = (sum(q[0] for q in pts_) / len(pts_), sum(q[1] for q in pts_) / len(pts_)) if pts_ else ((reg[0] + reg[2]) / 2, (reg[1] + reg[3]) / 2)
    place(r, tgt, reg)

# ---------------------------------------------------------------- planes : In1 = GND, In2 = GND too (signals may still cross)
def zone(netname, layer, prio=0):
    z = pcbnew.ZONE(board); z.SetLayer(layer); z.SetNet(net(netname)); z.SetAssignedPriority(prio)
    ol = z.Outline(); ol.NewOutline()
    for (x, y) in pts: ol.Append(mm(ORG[0] + x), mm(ORG[1] + y))
    z.SetMinThickness(mm(0.25)); z.SetLocalClearance(mm(0.3)); z.SetThermalReliefGap(mm(0.4)); z.SetThermalReliefSpokeWidth(mm(0.4))
    board.Add(z); return z
zone("GND", pcbnew.In1_Cu)
out = sys.argv[1] if len(sys.argv) > 1 else f"{HERE}/octavio-little-moon-main.kicad_pcb"
board.Save(out)
json.dump({r: [pcbnew.ToMM(FPS[r][0].GetPosition().x) - ORG[0], pcbnew.ToMM(FPS[r][0].GetPosition().y) - ORG[1],
               FPS[r][0].GetOrientationDegrees(), "B" if FPS[r][0].IsFlipped() else "F"] for r in FPS}, open(f"{HERE}/placement.json", "w"))
print("saved", out, len(FPS), "footprints", len(NETS), "nets")
