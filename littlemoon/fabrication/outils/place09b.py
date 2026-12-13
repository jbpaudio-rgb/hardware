import pcbnew, json, math, sys
mm=pcbnew.FromMM; tomm=pcbnew.ToMM
NL={p['ref']:p for p in json.load(open('/home/claude/moon/out/netlist.json'))}
b=pcbnew.LoadBoard(sys.argv[1])
FP=list(b.GetFootprints()); TR=list(b.GetTracks())
def net(n):
    ni=b.FindNet(n)
    if not ni:
        ni=pcbnew.NETINFO_ITEM(b,n); b.Add(ni)
    return ni
# 3) obstacles on the bottom side
obst=[]
def addbox(bb,m=0.25): obst.append((tomm(bb.GetLeft())-m,tomm(bb.GetTop())-m,tomm(bb.GetRight())+m,tomm(bb.GetBottom())+m))
for f in FP:
    if f.GetLayer()==pcbnew.B_Cu:
        cy=f.GetCourtyard(pcbnew.B_CrtYd)
        bb=cy.BBox() if cy.OutlineCount() else f.GetBoundingBox(False,False)
        addbox(bb,0.15)
    for pd in f.Pads():
        if pd.GetAttribute()==pcbnew.PAD_ATTRIB_PTH or pd.IsOnLayer(pcbnew.B_Cu): addbox(pd.GetBoundingBox(),0.3)
for t in TR:
    if t.GetClass()=='PCB_VIA' or t.GetLayer()==pcbnew.B_Cu: addbox(t.GetBoundingBox(),0.25)
def free(x0,y0,x1,y1):
    for (a,c,d,e) in obst:
        if x0<d and x1>a and y0<e and y1>c: return False
    return True
edge=b.GetBoardEdgesBoundingBox()
def find(cx,cy,w,h,rmax=30):
    best=None
    for r in [i*0.25 for i in range(0,int(rmax/0.25))]:
        for k in range(max(1,int(2*math.pi*r/0.5))):
            a=2*math.pi*k/max(1,int(2*math.pi*r/0.5))
            x=round((cx+r*math.cos(a))*4)/4; y=round((cy+r*math.sin(a))*4)/4
            for (ww,hh,rot) in ((w,h,0),(h,w,90)):
                bx=(x-ww/2,y-hh/2,x+ww/2,y+hh/2)
                if bx[0]<tomm(edge.GetLeft())+2 or bx[2]>tomm(edge.GetRight())-2 or bx[1]<tomm(edge.GetTop())+2 or bx[3]>tomm(edge.GetBottom())-2: continue
                if free(*bx): return x,y,rot,bx
    return None
LIB='/usr/share/kicad/footprints'
have={f.GetReference() for f in FP}
newparts=[r for r,p in NL.items() if p['board']=='MAIN' and r not in have]
print('new',newparts)
def anchor(p):
    # place near the pad of the existing part that shares the most specific net
    pts=[]
    for n in p['pins'].values():
        if n in ('GND','+12V','-12V'): continue
        for f in FP:
            for pd in f.Pads():
                if pd.GetNetname()==n: pts.append((tomm(pd.GetPosition().x),tomm(pd.GetPosition().y)))
    xs=[a for a,_ in pts]; ys=[c for _,c in pts]
    return sum(xs)/len(xs), sum(ys)/len(ys)
for r in sorted(newparts, key=lambda r:(r[0],int(r[1:]))):
    p=NL[r]
    lib,name=('Resistor_SMD','R_0603_1608Metric') if p['kind']=='R' else ('Capacitor_SMD','C_0603_1608Metric')
    f=pcbnew.FootprintLoad(f'{LIB}/{lib}.pretty',name)
    f.SetReference(r); f.SetValue(p['val']); b.Add(f)
    cx,cy=anchor(p)
    w,h=1.6+0.9,0.8+0.7   # 0603 courtyard approx
    res=find(cx,cy,w,h)
    if not res: print('NO SPOT',r); continue
    x,y,rot,bx=res
    f.SetPosition(pcbnew.VECTOR2I(mm(x),mm(y)))
    f.Flip(f.GetPosition(),False)
    f.SetOrientationDegrees(rot)
    for pd in f.Pads(): pd.SetNet(net(p['pins'][pd.GetNumber()]))
    obst.append((bx[0]-0.1,bx[1]-0.1,bx[2]+0.1,bx[3]+0.1))
    print('placed',r,p['val'],(round(x,2),round(y,2)),rot,'anchor',(round(cx,1),round(cy,1)))
b.Save(sys.argv[2])
