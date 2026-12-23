import pcbnew,re,sys,collections,math
from pcbnew import FromMM as mm
from sexpr import parse
F=lambda t,n:[x for x in t if isinstance(x,list) and x and str(x[0])==n]
b=pcbnew.LoadBoard('route.kicad_pcb');t=parse(open(sys.argv[1] if len(sys.argv)>1 else 'main.ses').read());ro=F(t,'routes')[0];sc=1000*float(F(ro,'resolution')[0][2])
L={'F.Cu':pcbnew.F_Cu,'B.Cu':pcbnew.B_Cu};V=lambda x,y:pcbnew.VECTOR2I(mm(x),mm(y));ns=nv=0;KEEP=[]
for net in F(F(ro,'network_out')[0],'net'):
    N=b.FindNet(str(net[1]))
    assert N,net[1]
    for w in F(net,'wire'):
        p=F(w,'path')[0];c=[float(v)/sc for v in p[3:] if not isinstance(v,list)];P=[(c[i],-c[i+1]) for i in range(0,len(c)-1,2)]
        for a,z in zip(P,P[1:]):
            q=pcbnew.PCB_TRACK(b);q.SetStart(V(*a));q.SetEnd(V(*z));q.SetWidth(mm(float(p[2])/sc));q.SetLayer(L[str(p[1])]);q.SetNet(N);b.Add(q);KEEP.append(q);ns+=1
    for v in F(net,'via'):
        if any(isinstance(o,pcbnew.PCB_VIA) and abs(o.GetPosition().x/1e6-float(v[2])/sc)<.01 and abs(o.GetPosition().y/1e6+float(v[3])/sc)<.01 for o in b.GetTracks()): continue
        q=pcbnew.PCB_VIA(b);q.SetPosition(V(float(v[2])/sc,-float(v[3])/sc));q.SetWidth(mm(.6));q.SetDrill(mm(.3));q.SetNet(N);b.Add(q);KEEP.append(q);nv+=1
g=b.FindNet('GND');COL=__import__('json').load(open('facade.json'))['col']
def zones(b):
    for l in(pcbnew.F_Cu,pcbnew.B_Cu):
        z=pcbnew.ZONE(b);z.SetLayer(l);z.SetNetCode(b.FindNet('GND').GetNetCode());z.SetLocalClearance(mm(.25));z.SetMinThickness(mm(.2));z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL);z.SetThermalReliefGap(mm(.25));z.SetThermalReliefSpokeWidth(mm(.4));z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
        o=z.Outline();o.NewOutline()
        for x,y in((1.5,2.3),(198.5,2.3),(198.5,117.5),(1.5,117.5)): o.Append(mm(x),mm(y))
        b.Add(z);KEEP.append(z)
    pcbnew.ZONE_FILLER(b).Fill(b.Zones())
# reperes et sérigraphie
own=set()
for f in b.GetFootprints():
    r=f.GetReference();small=r[0] in 'RC' and r!='RV1' or r[0]=='K'
    f.Value().SetVisible(False)
    if small: f.Reference().SetVisible(False)
    elif r[:2]=='SW' or r=='RV1' or r[0]=='H': f.Reference().SetVisible(False)
    else: f.Reference().SetTextSize(V(.9,.9));f.Reference().SetTextThickness(mm(.14))
def text(t,x,y,back=False,z=1.4,a=0):
    q=pcbnew.PCB_TEXT(b);q.SetText(t);q.SetLayer(pcbnew.B_SilkS if back else pcbnew.F_SilkS);q.SetMirrored(back);q.SetPosition(V(x,y));q.SetTextSize(V(z,z));q.SetTextThickness(mm(z*.15));q.SetTextAngleDegrees(a);b.Add(q);KEEP.append(q)
text('CHAOS SEED V1 - carte principale rev F',150,115.4,z=1.6)
for t_,x in(('IN',143),('OUT L',152),('OUT R',161)): text(t_,x,12.2,True)
text('POWER',57,11.2,True)
text('DAISY SEED',35.5,28,True,2);text('USB vers ce bord',35.5,9,True,1.2);text('ECRAN',56,33.8,True,1.1)
for k_,t_ in enumerate(('VCC','GND','DIN','CLK','CS','DC','RST')): text(t_,48+2.54*k_,41,True,.85,a=90)
for n_,(x,y) in __import__('json').load(open('facade.json'))['enc'].items(): text(n_,x,y,z=1.5)
for f in b.GetFootprints():
    r=f.GetReference()
    if r[0]=='H' and int(r[1:])>4: continue
    if r[0]=='H': f.SetFPID(pcbnew.LIB_ID('MountingHole','MountingHole_3.2mm_M3'))
    elif r=='A1': f.SetFPID(pcbnew.LIB_ID('chaos-seed','Daisy_Seed_2x20'))
    elif r[0]=='K': f.SetFPID(pcbnew.LIB_ID('chaos-seed','Pogo_D2'))
    else:
        m_=re.search(r'\(comp \(ref "'+r+r'"\).*?\(footprint "([^:]*):([^"]*)"',open('n.net').read(),re.S);f.SetFPID(pcbnew.LIB_ID(m_[1],m_[2]))
# vias de couture entre les deux plans de masse
zones(b);Z=list(b.Zones());ob=[]
for q in b.GetTracks(): ob.append(q)
pads=[p for f in b.GetFootprints() for p in f.Pads()];gc=g.GetNetCode();nst=0;new=[]
F_=[z for z in Z if not z.GetIsRuleArea()]
def free(x,y):
    c=V(x,y);sh=pcbnew.SHAPE_CIRCLE(c,mm(.3))
    for q in ob:
        need=mm(.25) if q.GetNetCode()!=gc else mm(.05)
        for l in(pcbnew.F_Cu,pcbnew.B_Cu):
            if q.IsOnLayer(l) and q.GetEffectiveShape(l).Collide(sh,need): return False
    for p in pads:
        for l in(pcbnew.F_Cu,pcbnew.B_Cu):
            if p.IsOnLayer(l) and p.GetEffectiveShape(l).Collide(sh,mm(.35)): return False
        if p.GetDrillSize().x and math.hypot(p.GetPosition().x-c.x,p.GetPosition().y-c.y)<p.GetDrillSize().x/2+mm(.8): return False
    return all(z.HitTestFilledArea(z.GetLayer(),V(x+dx,y+dy),0) for z in F_ for dx,dy in((0,0),(.45,0),(-.45,0),(0,.45),(0,-.45)))
for i in range(20):
    for j in range(12):
        for dx,dy in((0,0),(2,0),(0,2),(-2,0),(0,-2),(3,3),(-3,-3)):
            x,y=6+i*9.9+dx,7+j*9.5+dy
            if 2.5<x<197.5 and 3.5<y<116.5 and not(x<20 and 15.5<y<38) and all(math.hypot(x-a,y-c)>4.2 for a,c in COL) and free(x,y): new.append((x,y));break
for x,y in new:
    q=pcbnew.PCB_VIA(b);q.SetPosition(V(x,y));q.SetWidth(mm(.6));q.SetDrill(mm(.3));q.SetNet(g);b.Add(q);KEEP.append(q)
print('vias de couture',len(new));pcbnew.ZONE_FILLER(b).Fill(b.Zones());b.BuildConnectivity();pcbnew.SaveBoard('routed.kicad_pcb',b)
pcbnew.WriteDRCReport(b,'drc.rpt',pcbnew.EDA_UNITS_MILLIMETRES,True);t=open('drc.rpt').read()
print('segments',ns,'vias',nv,collections.Counter(re.findall(r'^\[(\w+)\]',t,re.M)))
for m in list(re.finditer(r'^\[(?!lib_foot|silk)(\w+)\].*?(?=^\[|^\*\*)',t,re.M|re.S))[:14]: print(m[1],'|',' | '.join(x[1]+' @'+x[0] for x in re.findall(r'@\(([^)]*)\): (.*)',m[0])))
