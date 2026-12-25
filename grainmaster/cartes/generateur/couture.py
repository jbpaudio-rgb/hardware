"""Vias de masse la ou les deux faces sont libres : relie les ilots GND."""
import pcbnew as K,sys
p,pas=sys.argv[1],float(sys.argv[2]);b=K.LoadBoard(p+'.kicad_pcb');K.ZONE_FILLER(b).Fill(b.Zones());mm=K.FromMM
Z=[z for z in b.Zones() if z.GetNetname()=='GND'];net=Z[0].GetNet();ok=[]
F={l:[z.GetFilledPolysList(l) for z in Z if z.IsOnLayer(l)] for l in(K.F_Cu,K.B_Cu)}
bb=b.GetBoardEdgesBoundingBox();R=mm(.55)
import math
def dans(l,x,y):return any(q.Contains(K.VECTOR2I(x,y)) and all(q.Contains(K.VECTOR2I(int(x+R*math.cos(a*.785)),int(y+R*math.sin(a*.785)))) for a in range(8)) for q in F[l])
y=bb.GetTop()
while y<bb.GetBottom():
    x=bb.GetLeft()
    while x<bb.GetRight():
        if dans(K.F_Cu,x,y) and dans(K.B_Cu,x,y):ok.append((x,y))
        x+=mm(pas)
    y+=mm(pas)
for x,y in ok:
    v=K.PCB_VIA(b);v.SetPosition(K.VECTOR2I(x,y));v.SetDrill(mm(.3));v.SetWidth(mm(.6));v.SetNet(net);b.Add(v)
K.ZONE_FILLER(b).Fill(b.Zones());b.BuildConnectivity();K.SaveBoard(p+'.kicad_pcb',b);print(p,'vias de masse',len(ok),'restant',b.GetConnectivity().GetUnconnectedCount(True))
