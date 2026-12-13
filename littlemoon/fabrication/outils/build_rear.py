# ocTavio LITTLE MOON - rear board (2 layers, 110 x 30 mm, lies flat at the bottom of the case, connectors through the back wall)
import pcbnew, json, math, sys
P = [p for p in json.load(open("/home/claude/moon/out/netlist.json")) if p.get("board") == "REAR"]
LIB = "/usr/share/kicad/footprints"
mm = pcbnew.FromMM; ORG = (50.0, 50.0)
def V(x, y): return pcbnew.VECTOR2I(mm(ORG[0] + x), mm(ORG[1] + y))
W, H = 104.0, 42.0
XOFF = 10.0   # board x = 3D-model x (from the live model : jacks grouped right of centre, logo on the left) (centre of the synth = 0, + = right seen from the front) + XOFF
b = pcbnew.BOARD(); b.SetCopperLayerCount(2)
nc = b.GetDesignSettings().m_NetSettings.m_DefaultNetClass
nc.SetClearance(mm(0.2)); nc.SetTrackWidth(mm(0.3)); nc.SetViaDiameter(mm(0.6)); nc.SetViaDrill(mm(0.3))
NETS = {}
def net(n):
    if n not in NETS:
        ni = pcbnew.NETINFO_ITEM(b, n); b.Add(ni); NETS[n] = ni
    return NETS[n]
FPS = {"USBC": ("Connector_USB", "USB_C_Receptacle_HRO_TYPE-C-31-M-12", (0.0, 3.65)),
       "MIDI IN": ("Connector_Audio", "Jack_3.5mm_PJ320D_Horizontal", (-8.2, 0.0)),
       "LINE OUT": ("Connector_Audio", "Jack_6.35mm_Neutrik_NMJ6HCD2_Horizontal", (-6.8, 8.1)),
       "PHONES": ("Connector_Audio", "Jack_6.35mm_Neutrik_NMJ6HCD2_Horizontal", (-6.8, 8.1)),
       "LEARN": ("Button_Switch_THT", "SW_Tactile_SPST_Angled_PTS645Vx39-2LFS", (2.25, -5.85)),
       "IDC": ("Connector_IDC", "IDC-Header_2x08_P2.54mm_Vertical", None)}
for k, (lib, name, pt) in list(FPS.items()):
    if pt: pass
SPOT = {k: XOFF + v for k, v in {"LEARN": 0.0, "MIDI IN": 20.0, "USBC": 45.0, "LINE OUT": 80.0}.items()}
DIR = {}
def opening_toward_back(fp, pt, x):
    """rotate so that the opening point ends up at the smallest y, then put it 1 mm past the rear edge (y = 0)"""
    best = None
    for ang in (0, 90, 180, 270):
        a = math.radians(ang)
        rot = lambda q: (q[0] * math.cos(a) + q[1] * math.sin(a), -q[0] * math.sin(a) + q[1] * math.cos(a))   # KiCad 7 rotation
        d = rot(DIR[id(pt)]); v = rot(pt)
        if best is None or d[1] < best[2] - 1e-6: best = (ang, v, d[1])
    fp.SetOrientationDegrees(best[0])
    fp.SetPosition(pcbnew.VECTOR2I(mm(ORG[0] + x - best[1][0]), mm(ORG[1] - 1.0 - best[1][1])))
for p in P:
    key = "USBC" if p["kind"] == "USBC" else ("IDC" if p["kind"] == "IDC16" else ("LEARN" if p["kind"] == "TACT" else p["val"]))
    if key in FPS:
        lib, name, pt = FPS[key]
        fp = pcbnew.FootprintLoad(f"{LIB}/{lib}.pretty", name)
    else:
        lib, name = p["fp"].split(":"); fp = pcbnew.FootprintLoad(f"{LIB}/{lib}.pretty", name); pt = None
    fp.SetReference(p["ref"]); fp.SetValue(p["val"])
    pins = dict(p["pins"])
    if key == "MIDI IN": pins = {"T": pins["T"], "R1": pins["R"]}
    if key == "LINE OUT": pins = {"T": pins["T"], "R": pins["R"], "S": pins["S"]}
    if key == "LEARN": pins = {"1": "LEARN", "2": "GND"}
    for pd in fp.Pads():
        n = pins.get(pd.GetNumber())
        if n: pd.SetNet(net(n))
    b.Add(fp)
    if key in SPOT:
        DIR[id(pt)] = {"USBC": (0, 1), "LEARN": (0, -1)}.get(key, (-1, 0))
        opening_toward_back(fp, pt, SPOT[key])
        if key == "LEARN":   # C&K PTS645VK392 : body front on the rear edge, 3.85 mm stem goes through the wall
            fp.SetOrientationDegrees(0); fp.SetPosition(V(SPOT[key] - 2.25, 2.59))
    elif key == "IDC": fp.SetOrientationDegrees(90); fp.SetPosition(V(20.0, 36.5))
    p["_fp"] = fp
# small parts : bottom side, near the USB-C
smalls = [p for p in P if "_fp" in p and p["kind"] in ("R", "C", "ESD")]
for i, p in enumerate(smalls):
    fp = p["_fp"]; fp.SetPosition(V(0, 0)); fp.Flip(V(0, 0), False)
    fp.SetOrientationDegrees(90); fp.SetPosition(V(SPOT['USBC'] - 6.0 + 4.0 * i, 16.5))
# outline + GND pours
pts = [(0, 0), (W, 0), (W, H), (0, H)]
for a, c in zip(pts, pts[1:] + pts[:1]):
    s = pcbnew.PCB_SHAPE(b); s.SetShape(pcbnew.SHAPE_T_SEGMENT); s.SetStart(V(*a)); s.SetEnd(V(*c)); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(mm(0.1)); b.Add(s)
for k, (x, y) in enumerate(((4, 38), (W - 4, 38), (55, 38))):  # M3 standoffs : board top ~16 mm above the case floor
    h = pcbnew.FootprintLoad(f"{LIB}/MountingHole.pretty", "MountingHole_3.2mm_M3"); h.SetPosition(V(x, y)); h.SetReference(f"H{k + 1}"); b.Add(h)
b.Save(sys.argv[1])
print("rear saved", len(P))
