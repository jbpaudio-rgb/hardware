# Give every GND pad that is not yet tied to the ground pours its own via (+ a short track on the pad layer).
import pcbnew, sys, math, re
f = sys.argv[1]
ONLY = None
if len(sys.argv) > 2:
    t = open(sys.argv[2]).read(); ONLY = set(re.findall(r"Pad (\S+) \[GND\] of (\S+)", t))
b = pcbnew.LoadBoard(f)
pcbnew.ZONE_FILLER(b).Fill(b.Zones())
b.BuildConnectivity()
mm = pcbnew.FromMM
gnd = b.FindNet("GND"); GC = gnd.GetNetCode()
import os
_c = [float(v) for v in os.environ.get("ST", "0.22,0.3,0.3,0.3").split(",")]
CL = mm(_c[0]); VR = mm(_c[1]); VD = mm(_c[2]); TW = mm(_c[3])
LAYERS = [pcbnew.F_Cu, pcbnew.In1_Cu, pcbnew.In2_Cu, pcbnew.B_Cu]
items = []   # (bbox, item) of non-GND copper
for t in b.GetTracks():
    if t.GetNetCode() != GC: items.append(t)
for fp in b.GetFootprints():
    for p in fp.Pads():
        if p.GetNetCode() != GC: items.append(p)
def near(pos, r):
    out = []
    for it in items:
        bb = it.GetBoundingBox()
        if bb.GetLeft() - r < pos.x < bb.GetRight() + r and bb.GetTop() - r < pos.y < bb.GetBottom() + r: out.append(it)
    return out
edge = b.GetBoardEdgesBoundingBox()
def ok_via(pos, pad, nl):
    if not (edge.GetLeft() + mm(1) < pos.x < edge.GetRight() - mm(1) and edge.GetTop() + mm(1) < pos.y < edge.GetBottom() - mm(1)): return False
    circ = pcbnew.SHAPE_CIRCLE(pos, VR)
    seg = pcbnew.SHAPE_SEGMENT(pad.GetPosition(), pos, TW)
    play = pcbnew.B_Cu if pad.IsOnLayer(pcbnew.B_Cu) else pcbnew.F_Cu
    for it in nl:
        for L in LAYERS:
            if not it.IsOnLayer(L): continue
            sh = it.GetEffectiveShape(L)
            if sh.Collide(circ, CL): return False
            if L == play and sh.Collide(seg, CL): return False
    # keep clear of other pads' holes / existing GND vias too
    for v in added:
        if (v.x - pos.x) ** 2 + (v.y - pos.y) ** 2 < mm(0.9) ** 2: return False
    # stay inside the board outline polygon (notches)
    return b.GetBoardEdgesBoundingBox().Contains(pos)
conn = b.GetConnectivity()
added = []
# pads of GND that sit in a cluster with no zone
todo = []
for fp in b.GetFootprints():
    for p in fp.Pads():
        if p.GetNetCode() != GC or p.GetAttribute() in (pcbnew.PAD_ATTRIB_NPTH,): continue
        if p.GetAttribute() == pcbnew.PAD_ATTRIB_PTH: continue          # through-hole pads touch the inner pours already
        if ONLY is not None and (p.GetNumber(), fp.GetReference()) not in ONLY: continue
        todo.append(p)
nadd = 0
for p in todo:
    c = p.GetPosition()
    nl = near(c, mm(6))
    done = False
    for r10 in (range(9, 32, 2) if ONLY is None else range(9, 70, 2)):
        r = mm(r10 / 10)
        NK = 16 if ONLY is None else 32
        for k in range(NK):
            a = 2 * math.pi * k / NK
            pos = pcbnew.VECTOR2I(int(c.x + r * math.cos(a)), int(c.y + r * math.sin(a)))
            if ok_via(pos, p, nl):
                v = pcbnew.PCB_VIA(b); v.SetPosition(pos); v.SetWidth(2 * VR); v.SetDrill(VD); v.SetNet(gnd); b.Add(v)
                t = pcbnew.PCB_TRACK(b); t.SetStart(c); t.SetEnd(pos); t.SetWidth(TW); t.SetNet(gnd)
                t.SetLayer(pcbnew.B_Cu if p.IsOnLayer(pcbnew.B_Cu) else pcbnew.F_Cu); b.Add(t)
                items_v = v; added.append(pos); nadd += 1; done = True; break
        if done: break
print("GND vias added", nadd, "of", len(todo))
pcbnew.ZONE_FILLER(b).Fill(b.Zones())
b.BuildConnectivity()
print("unconnected", b.GetConnectivity().GetUnconnectedCount(True))
b.Save(f)
