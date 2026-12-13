# final rules (JLCPCB capabilities), DRC, Gerbers + drill + JLCPCB BOM / CPL for one board
import pcbnew, sys, os, csv, json, re, subprocess, collections
f, outdir, nlayers = sys.argv[1], sys.argv[2], int(sys.argv[3])
os.makedirs(outdir, exist_ok=True)
b = pcbnew.LoadBoard(f)
mm = pcbnew.FromMM
ds = b.GetDesignSettings()
ds.m_MinClearance = mm(0.1); ds.m_TrackMinWidth = mm(0.12); ds.m_ViasMinSize = mm(0.45); ds.m_MinThroughDrill = mm(0.2)
ds.m_HoleToHoleMin = mm(0.2); ds.m_HoleClearance = mm(0.2); ds.m_CopperEdgeClearance = mm(0.2)
nc = ds.m_NetSettings.m_DefaultNetClass; nc.SetClearance(mm(0.1))
pcbnew.ZONE_FILLER(b).Fill(b.Zones())
b.Save(f)
rpt = f.replace(".kicad_pcb", "-drc.rpt")
pcbnew.WriteDRCReport(b, rpt, pcbnew.EDA_UNITS_MILLIMETRES, True)
t = open(rpt).read()
print(re.findall(r"\*\* Found \d+ [a-zA-Z ]+\*\*", t))
v = t[t.index("DRC violations"):t.index("unconnected pads")]
print(collections.Counter(re.findall(r"^\[(\w+)\]", v, re.M)))
layers = "F.Cu,B.Cu,F.Mask,B.Mask,F.SilkS,B.SilkS,F.Paste,B.Paste,Edge.Cuts" + (",In1.Cu,In2.Cu" if nlayers == 4 else "")
g = f"{outdir}/gerber"; os.makedirs(g, exist_ok=True)
subprocess.run(["kicad-cli", "pcb", "export", "gerbers", "--layers", layers, "--no-x2", "-o", g + "/", f], capture_output=True)
subprocess.run(["kicad-cli", "pcb", "export", "drill", "--format", "excellon", "--excellon-separate-th", "-o", g + "/", f], capture_output=True)
# BOM + CPL (JLCPCB format) from the netlist parts actually on this board
NL = {p["ref"]: p for p in json.load(open("/home/claude/moon/out/netlist.json"))}
rows = collections.OrderedDict(); cpl = []
for fp in b.GetFootprints():
    r = fp.GetReference()
    if r not in NL: continue
    p = NL[r]
    smd = any(pd.GetAttribute() == pcbnew.PAD_ATTRIB_SMD for pd in fp.Pads())
    key = (p["val"], fp.GetFPID().GetLibItemName().wx_str(), p["mpn"])
    rows.setdefault(key, []).append(r)
    pos = fp.GetPosition()
    cpl.append([r, f"{pcbnew.ToMM(pos.x):.3f}mm", f"{-pcbnew.ToMM(pos.y):.3f}mm", "Bottom" if fp.IsFlipped() else "Top", f"{fp.GetOrientationDegrees():.1f}"])
with open(f"{outdir}/BOM-JLCPCB.csv", "w", newline="") as fh:
    w = csv.writer(fh); w.writerow(["Comment", "Designator", "Footprint", "LCSC Part #", "Note"])
    for (val, fpn, mpn), refs in rows.items(): w.writerow([val, ",".join(refs), fpn, "", mpn])
with open(f"{outdir}/CPL-JLCPCB.csv", "w", newline="") as fh:
    w = csv.writer(fh); w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"]); w.writerows(cpl)
print("exported", len(cpl), "parts")
