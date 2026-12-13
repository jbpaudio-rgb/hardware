# give every copper pour the exact board outline (the earlier import dropped one corner), refill, report
import pcbnew, sys
f = sys.argv[1]
b = pcbnew.LoadBoard(f)
ps = pcbnew.SHAPE_POLY_SET()
b.GetBoardPolygonOutlines(ps)
ol = ps.Outline(0)
pts = [ol.CPoint(i) for i in range(ol.PointCount())]
print("outline points", len(pts))
for z in b.Zones():
    o = z.Outline(); o.RemoveAllContours(); o.NewOutline()
    for p in pts: o.Append(p.x, p.y)
pcbnew.ZONE_FILLER(b).Fill(b.Zones())
b.BuildConnectivity()
print("unconnected", b.GetConnectivity().GetUnconnectedCount(True))
b.Save(f)
