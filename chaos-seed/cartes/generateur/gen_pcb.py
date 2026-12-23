#!/usr/bin/env python3
"""CHAOS SEED V1 : placement de la carte principale. Coordonnees = facade vue de face, mm, origine coin haut gauche."""
import pcbnew,re,json,math,os
from pcbnew import VECTOR2I,FromMM as mm
FP='/usr/share/kicad/footprints/';OWN=os.path.abspath('chaos-seed.pretty');os.makedirs(OWN,exist_ok=True)
V=lambda x,y:VECTOR2I(mm(x),mm(y))
# --- empreintes maison
def seedfp():
    o=['(footprint "Daisy_Seed_2x20" (version 20221018) (generator chaos) (layer "F.Cu") (descr "Daisy Seed sur 2 barrettes femelles 1x20 posees SOUS la carte, vue de face, USB vers le haut") (attr through_hole)',
     '(fp_text reference "REF**" (at 7.62 -2.5) (layer "B.SilkS") (effects (font (size 1 1) (thickness 0.15)) (justify mirror)))','(fp_text value "Daisy Seed" (at 7.62 24) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))',
     '(fp_rect (start -1.38 -1.6) (end 16.62 49.6) (stroke (width 0.15) (type solid)) (fill none) (layer "B.SilkS"))','(fp_rect (start -1.6 -1.9) (end 16.84 49.9) (stroke (width 0.05) (type solid)) (fill none) (layer "B.CrtYd"))']
    # la Seed est vue par son dessous : broches 1 a 20 a droite, 21 a 40 a gauche
    for n in range(1,41):
        x,y=(15.24,(n-1)*2.54) if n<=20 else (0,(40-n)*2.54)
        o.append(f'(pad "{n}" thru_hole {"rect" if n==1 else "oval"} (at {x} {y:.2f}) (size 1.7 1.7) (drill 1) (layers "*.Cu" "*.Mask"))')
    open(OWN+'/Daisy_Seed_2x20.kicad_mod','w').write('\n'.join(o)+')')
    open(OWN+'/Pogo_D2.kicad_mod','w').write('''(footprint "Pogo_D2" (version 20221018) (generator chaos) (layer "F.Cu") (descr "Contact a ressort CMS, base 2 mm, 9,5 mm libre, 8 mm en service") (attr smd)
(fp_text reference "REF**" (at 0 -2.2) (layer "F.SilkS") (effects (font (size 0.8 0.8) (thickness 0.12))))(fp_text value "Pogo" (at 0 2.2) (layer "F.Fab") (effects (font (size 0.8 0.8) (thickness 0.12))))
(fp_circle (center 0 0) (end 1.6 0) (stroke (width 0.05) (type solid)) (fill none) (layer "F.CrtYd"))(pad "1" smd circle (at 0 0) (size 2.4 2.4) (layers "F.Cu" "F.Paste" "F.Mask")))''')
seedfp()
# --- facade A
W,H=200,119
ENC={'OSC':(40.5,14),'FM':(52.8,27),'NOISE':(64.5,13),'FEEDBACK':(42.5,45),'CRUSH':(77,23),'FOLD':(91,14),'TIME':(65.5,43),'CHAOS':(86.5,43.5),'MENU':(26.1,45.5),'VOLUME':(9.9,45.5)}
ENC={k:(x*2,y*1.19) for k,(x,y) in ENC.items()}
SCREEN=(40,25,-4);HOLES=[(4.5,5.2),(195.5,5.2),(4.5,115),(195.5,115)]
sd=7
def rj():
    global sd;sd=(sd*16807)%2147483647;return sd/2147483647
G=[]
for j in range(4):
    for i in range(4):
        a=rj()*56-28 if i%3 else rj()*14-7;b=rj()*30-15 if j%3 else rj()*10-5;G.append((i*100+a,j*46+b))
PADS={'FREEZE':('M3 22L58 2L119 14L148 6L142 58L156 84L92 76L40 92L18 70L0 74Z',156,94,3,70,16,25),'RANDOM':('M10 4L70 16L132 0L122 40L150 66L108 90L64 72L6 88L22 48L0 30Z',150,90,20.5,67,15,27),'MODE':('M0 12L44 0L70 20L124 8L112 50L128 80L74 94L52 78L8 90L18 46Z',128,94,37,71,13,24)}
SH={}
for k,(d,vw,vh,x,y,w,h) in PADS.items():
    SH[k]=[(x*2+px*w*2/vw,y*1.19+py*h*1.19/vh) for px,py in (map(float,q.split()) for q in re.split('[MLZ]',d) if q)]
DX,DY,DW,DH=52,59,45,37.5
for n in range(9):
    i,j=n%3,n//3;q=[G[b*4+a] for a,b in((i,j),(i+1,j),(i+1,j+1),(i,j+1))];c=[sum(p[k] for p in q)/4 for k in(0,1)]
    SH[f'DESTROY{n+1}']=[(DX*2+(p[0]+(c[0]-p[0])*.035+8)*DW*2/316,DY*1.19+(p[1]+(c[1]-p[1])*.035+8)*DH*1.19/154) for p in q]
cen=lambda P:(sum(p[0] for p in P)/len(P),sum(p[1] for p in P)/len(P))
# --- netlist
s=open('n.net').read();comps={}
for b in re.split(r'\(comp \(ref ',s)[1:]:
    r=re.match(r'"([^"]+)"',b)[1];comps[r]=(re.search(r'\(value "([^"]*)"',b)[1],(re.search(r'\(footprint "([^"]*)"',b) or [0,''])[1])
nets={};n2p={}
for b in re.split(r'\(net \(code',s)[1:]:
    nm=re.search(r'\(name "([^"]*)"',b)[1]
    for p in re.findall(r'\(node \(ref "([^"]+)"\) \(pin "([^"]+)"',b): nets[p]=nm;n2p.setdefault(nm,[]).append(p)
bd=pcbnew.BOARD();NI={}
for nm in n2p: ni=pcbnew.NETINFO_ITEM(bd,nm);bd.Add(ni);NI[nm]=ni
done={}
def put(ref,x,y,rot=0,back=False,center=None):
    val,fp=comps[ref]
    if ref=='A1': lib,name=OWN,'Daisy_Seed_2x20'
    elif ref[0]=='K': lib,name=OWN,'Pogo_D2'
    else: l,name=fp.split(':');lib=FP+l+'.pretty'
    f=pcbnew.FootprintLoad(lib,name);f.SetReference(ref);f.SetValue(val);bd.Add(f);f.SetPosition(V(0,0))
    if back: f.Flip(V(0,0),True)
    f.SetOrientationDegrees(rot)
    if center:
        c=pcbnew.VECTOR2I(mm(center[0]),mm(center[1]));t=pcbnew.TransformPoint(c,0) if 0 else None
        a=math.radians(rot);cx,cy=center;x-=cx*math.cos(a)+cy*math.sin(a);y-=-cx*math.sin(a)+cy*math.cos(a)
    f.SetPosition(V(x,y))
    for p in f.Pads():
        n=nets.get((ref,p.GetNumber()))
        if n: p.SetNet(NI[n])
        elif ref.startswith('SW') and p.GetNumber()=='MP' or ref=='RV1' and p.GetNumber()=='MP': p.SetNet(NI['GND'])
    done[ref]=f;return f
def lib(ref):  # passif relie a un reseau
    return ref
def on(net,pref,used=set()):
    for r,p in sorted(n2p[net],key=lambda q:int(re.sub(r'\D','',q[0]) or 0)):
        if r[0]==pref and r[1:].isdigit() and r not in done: return r
def R2(ref,x,y,rot=0): return put(ref,x,y,rot)
NAMES=['OSC','FM','NOISE','FEEDBACK','CRUSH','FOLD','TIME','CHAOS','MENU']
for i,n in enumerate(NAMES): put(f'SW{i+1}',*ENC[n],90 if n=='MENU' else 0,center=(7.25,2.5))
put('RV1',*ENC['VOLUME'],0,center=(7,2.5))
put('A1',27.86,5.0)
RC={'OSC':(74.6,26.2),'FM':(99.2,42),'NOISE':(122.6,25.2),'FEEDBACK':(78.6,63.2),'CRUSH':(147.6,37),'FOLD':(175.6,26.3),'TIME':(124.6,61),'CHAOS':(166.6,61.4),'MENU':(63,50)}
for n,(x,y) in RC.items():
    v=n=='MENU'
    for k,(sg,pr) in enumerate([('A','C'),('A','R'),('B','R'),('B','C'),('SW','R')]):
        r=on(f'/{n}_{sg}',pr);put(r,x if v else x+k*3.2,y+k*2.4 if v else y,0 if v else 90)
for u,x,y,r in(('U1',90,33,0),('U2',131,34.5,90),('U3',152,50.5,90),('U4',74,71,90)): put(u,x,y,r)
IMG=2.8;_t=math.radians(SCREEN[2])  # l'image est 2,8 mm au-dessus du centre du module (plan Waveshare)
MOD=lambda a,b:(SCREEN[0]+a*math.cos(_t)-b*math.sin(_t),SCREEN[1]+a*math.sin(_t)+b*math.cos(_t))
COL=[MOD(sx*28.1,sy) for sx in(-1,1) for sy in(-16.55,16.3)]  # quatre colonnes filetees au dos du module
json.dump({'enc':ENC,'sh':SH,'screen':(*MOD(0,-IMG),SCREEN[2]),'module':SCREEN,'holes':HOLES,'col':COL},open('facade.json','w'))
P=lambda t:[put(a,float(x),float(y),float(r or 0),bk=='B') for a,x,y,r,bk in (re.match(r'(\w+) ([\d.]+) ([\d.]+) ?(-?\d+)?(B)?',l.strip()).groups() for l in t.strip().splitlines())]
P(open('place.txt').read())
for k,t in enumerate(['FREEZE','RANDOM','MODE']+[f'DESTROY{i}' for i in range(1,10)]): put(f'K{k+1}',*cen(SH[t]))
# audio : les passifs prennent les cases qui raccourcissent le plus les liaisons (recuit simule)
import random;random.seed(5)
AU=[f'R{i}' for i in(1,2,3,4,5,7,8,9,10,11,12,13,14)]+[f'C{i}' for i in(7,8,9,10,13,14,15,16)]
SL=[(x,y) for x in(112.6,) for y in (3.6+2.15*k for k in range(10))]+[(116.6,y) for y in(8.2,10.35,12.5,14.65,16.8)]+[(92.6+3.9*k,22.6) for k in range(5)]+[(101.6+3.9*k,19.6) for k in range(2)]
L0=[(r,p) for r in done for p in done[r].Pads()];FX={}
for r in done:
    for p in done[r].Pads(): FX.setdefault(p.GetNetname(),[]).append((p.GetPosition().x/1e6,p.GetPosition().y/1e6))
NT={}
for r in AU:
    for q in '12': NT.setdefault(nets[(r,q)],[]).append((r,q))
NT={k:v for k,v in NT.items() if k not in('GND','+3.3VA')}
def cost(A):
    t=0
    for n,v in NT.items():
        P_=[(A[r][0][0]+(-.95 if (q=='1')!=A[r][1] else .95),A[r][0][1]) for r,q in v]+(FX.get(n,[]))
        I=[P_.pop()]
        while P_:
            d_,k=min((min(math.dist(p,q) for q in I),i) for i,p in enumerate(P_));t+=d_;I.append(P_.pop(k))
    return t
assert len(SL)>=len(AU),(len(SL),len(AU))
ks=AU+[None]*(len(SL)-len(AU));mk=lambda ks,fl:{r:(SL[i],fl[r]) for i,r in enumerate(ks) if r}
fl={r:False for r in AU};c0=cost(mk(ks,fl));T=20
for it in range(14000):
    T*=.9995;k2=ks[:];f2=dict(fl)
    if rnd_:=random.random()<.25: r=random.choice(AU);f2[r]^=True
    else: i,j=random.sample(range(len(ks)),2);k2[i],k2[j]=k2[j],k2[i]
    c=cost(mk(k2,f2))
    if c<c0 or random.random()<math.exp((c0-c)/max(T,.01)): ks,fl,c0=k2,f2,c
for r,(p_,b_) in mk(ks,fl).items(): put(r,*p_,180 if b_ else 0)
print('liaisons audio mm',round(c0))
put('K13',72.5,99);put('K14',101.6,99)
miss=[r for r in comps if r not in done and r[0]!='#'];print('non places',miss)
# --- contour, trous, fente du cable
def seg(a,b,l=pcbnew.Edge_Cuts,w=.1):
    q=pcbnew.PCB_SHAPE(bd,pcbnew.SHAPE_T_SEGMENT);q.SetStart(V(*a));q.SetEnd(V(*b));q.SetLayer(l);q.SetWidth(mm(w));bd.Add(q)
def poly(P,l,w): [seg(a,b,l,w) for a,b in zip(P,P[1:]+P[:1])]
X0,Y0,X1,Y1=1,1.8,199,118;NX,NA,NB=18.6,17,36.5;poly([(X0,Y0),(X1,Y0),(X1,Y1),(X0,Y1),(X0,NB),(NX,NB),(NX,NA),(X0,NA)],pcbnew.Edge_Cuts,.1)  # echancrure : connecteur et cable de l'ecran
for i,(x,y) in enumerate(HOLES):
    f=pcbnew.FootprintLoad(FP+'MountingHole.pretty','MountingHole_3.2mm_M3');f.SetReference(f'H{i+1}');bd.Add(f);f.SetPosition(V(x,y))
for i,(x,y) in enumerate(COL):
    f=pcbnew.FOOTPRINT(bd);f.SetReference(f'H{i+5}');f.Reference().SetVisible(False);f.Value().SetVisible(False);f.SetAttributes(pcbnew.FP_EXCLUDE_FROM_BOM|pcbnew.FP_EXCLUDE_FROM_POS_FILES)
    p=pcbnew.PAD(f);p.SetAttribute(pcbnew.PAD_ATTRIB_NPTH);p.SetShape(pcbnew.PAD_SHAPE_CIRCLE);p.SetSize(V(6,6));p.SetDrillSize(V(6,6));p.SetLayerSet(p.UnplatedHoleMask());f.Add(p);bd.Add(f);f.SetPosition(V(x,y))
    print('colonne',i,round(x,1),round(y,1))
for P_ in SH.values(): poly(P_,pcbnew.Dwgs_User,.25)
x,y,t=SCREEN;t=math.radians(t);poly([(x+a*math.cos(t)-b*math.sin(t),y+a*math.sin(t)+b*math.cos(t)) for a,b in((-30.75,-19.75),(30.75,-19.75),(30.75,19.75),(-30.75,19.75))],pcbnew.Dwgs_User,.25)
bd.BuildConnectivity();pcbnew.SaveBoard('chaos-seed-main.kicad_pcb',bd)
pcbnew.WriteDRCReport(bd,'drc.rpt',pcbnew.EDA_UNITS_MILLIMETRES,True)
t=open('drc.rpt').read();import collections
print(collections.Counter(re.findall(r'^\[(\w+)\]',t,re.M)))
for m in re.finditer(r'^\[(courtyards_overlap|shorting_items|clearance|copper_edge_clearance|hole_clearance|hole_near_hole|pth_inside_courtyard|npth_inside_courtyard|solder_mask_bridge)\].*?(?=^\[|^\*\*)',t,re.M|re.S):
    print(m[1],' | '.join(re.findall(r'@\(([^)]*)\): (.*)',m[0])[k][1] for k in range(len(re.findall(r'@\(([^)]*)\): (.*)',m[0])))))
print('connexions a tracer',bd.GetConnectivity().GetUnconnectedCount(False),'longueur mm',end=' ')
tot=0
for nm,ps in n2p.items():
    if nm in('GND','+3.3V','+3.3VA') or len(ps)<2: continue
    pts=[(q.GetPosition().x/1e6,q.GetPosition().y/1e6) for r,p in ps for q in done[r].Pads() if q.GetNumber()==p];I=[pts.pop()]
    while pts:
        d_,k=min((min(math.dist(p,q) for q in I),i) for i,p in enumerate(pts));tot+=d_;I.append(pts.pop(k))
print(round(tot))
