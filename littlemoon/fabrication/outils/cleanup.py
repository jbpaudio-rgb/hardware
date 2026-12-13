# merge duplicate GND stitching vias, drop dangling stubs, set the board rules to what JLCPCB makes (4 layers)
import pcbnew, sys, math
f = sys.argv[1]
b = pcbnew.LoadBoard(f)
mm = pcbnew.FromMM
vias = [t for t in b.GetTracks() if t.GetClass() == "PCB_VIA"]
keep = []; removed = 0
for v in vias:
    p = v.GetPosition()
    twin = next((k for k in keep if k.GetNetname() == v.GetNetname() and math.hypot(k.GetPosition().x - p.x, k.GetPosition().y - p.y) < mm(0.7)), None)
    if twin is None: keep.append(v); continue
    q = twin.GetPosition()
    for t in b.GetTracks():
        if t.GetClass() != "PCB_TRACK" or t.GetNetname() != v.GetNetname(): continue
        if t.GetStart() == p: t.SetStart(q)
        if t.GetEnd() == p: t.SetEnd(q)
    b.Remove(v); removed += 1
print("duplicate vias removed", removed)
# zero-length tracks
z = 0
for t in list(b.GetTracks()):
    if t.GetClass() == "PCB_TRACK" and t.GetStart() == t.GetEnd(): b.Remove(t); z += 1
print("zero-length tracks removed", z)
ds = b.GetDesignSettings()
ds.m_MinClearance = mm(0.12); ds.m_TrackMinWidth = mm(0.12); ds.m_ViasMinSize = mm(0.45); ds.m_MinThroughDrill = mm(0.2)
ds.m_HoleToHoleMin = mm(0.25); ds.m_CopperEdgeClearance = mm(0.3)
nc = ds.m_NetSettings.m_DefaultNetClass
nc.SetClearance(mm(0.13)); nc.SetTrackWidth(mm(0.2))
pcbnew.ZONE_FILLER(b).Fill(b.Zones())
b.BuildConnectivity()
print("unconnected", b.GetConnectivity().GetUnconnectedCount(True))
b.Save(f)
pcbnew.WriteDRCReport(b, f.replace(".kicad_pcb", "-drc.rpt"), pcbnew.EDA_UNITS_MILLIMETRES, True)
