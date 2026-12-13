# Import a Freerouting .ses into the board (tracks + vias), pour GND on all 4 layers, stitch, fill, report.
import pcbnew, re, sys, math
src, ses, out = sys.argv[1], sys.argv[2], sys.argv[3]
b = pcbnew.LoadBoard(src)
s = open(ses).read()
w = s[s.index("(network_out"):]
LAY = {"F.Cu": pcbnew.F_Cu, "In1.Cu": pcbnew.In1_Cu, "In2.Cu": pcbnew.In2_Cu, "B.Cu": pcbnew.B_Cu}
def P(x, y): return pcbnew.VECTOR2I(int(int(x) * 100), int(-int(y) * 100))   # 0.1 um -> nm, y flipped
ntr = nvia = 0
for blk in re.split(r'\n\s*\(net ', w)[1:]:
    netn = blk.split()[0].strip('"')
    ni = b.FindNet(netn)
    for m in re.finditer(r'\(path (\S+) (\d+)\s+([-\d\s]+)\)', blk):
        lay, wid, coords = m.groups()
        c = [int(v) for v in coords.split()]
        for i in range(0, len(c) - 2, 2):
            t = pcbnew.PCB_TRACK(b); t.SetStart(P(c[i], c[i + 1])); t.SetEnd(P(c[i + 2], c[i + 3]))
            t.SetWidth(int(int(wid) * 100)); t.SetLayer(LAY[lay]); t.SetNet(ni); b.Add(t); ntr += 1
    for m in re.finditer(r'\(via "?Via\[\d-\d\]_(\d+):(\d+)_um"? (-?\d+) (-?\d+)', blk):
        d, dr, x, y = m.groups()
        v = pcbnew.PCB_VIA(b); v.SetPosition(P(x, y)); v.SetWidth(pcbnew.FromMM(int(d) / 1000)); v.SetDrill(pcbnew.FromMM(int(dr) / 1000))
        v.SetNet(ni); b.Add(v); nvia += 1
print("tracks", ntr, "vias", nvia)

# GND pour on every layer
for z in list(b.Zones()): b.Remove(z)
edge = [s_ for s_ in b.GetDrawings() if s_.GetLayer() == pcbnew.Edge_Cuts]
pts = []
seg = [(s_.GetStart(), s_.GetEnd()) for s_ in edge]
cur = seg[0][0]; pts.append(cur); used = {0}
while len(used) < len(seg):
    for i, (a, e) in enumerate(seg):
        if i in used: continue
        if a == cur: cur = e; used.add(i); pts.append(cur); break
        if e == cur: cur = a; used.add(i); pts.append(cur); break
    else: break
gnd = b.FindNet("GND")
for L in [l for l in (pcbnew.F_Cu, pcbnew.In1_Cu, pcbnew.In2_Cu, pcbnew.B_Cu) if b.IsLayerEnabled(l)]:
    z = pcbnew.ZONE(b); z.SetLayer(L); z.SetNet(gnd)
    ol = z.Outline(); ol.NewOutline()
    for p_ in (pts[:-1] if pts[-1] == pts[0] else pts): ol.Append(p_.x, p_.y)
    z.SetMinThickness(pcbnew.FromMM(0.25)); z.SetLocalClearance(pcbnew.FromMM(0.3))
    z.SetThermalReliefGap(pcbnew.FromMM(0.4)); z.SetThermalReliefSpokeWidth(pcbnew.FromMM(0.4))
    z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    b.Add(z)
b.Save(out)
print("saved")
