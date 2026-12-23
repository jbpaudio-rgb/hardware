#!/usr/bin/env python3
"""CHAOS SEED V1 : facade PCB 200 x 119 mm, blanc sur noir, 12 zones tactiles sous le vernis. Meme repere que la carte principale."""
import pcbnew,json,math,re,collections
from pcbnew import FromMM as mm
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from fontTools.pens.recordingPen import DecomposingRecordingPen
from shapely.geometry import Polygon,Point,box,LineString
from shapely import affinity as af
from shapely.ops import unary_union
V=lambda x,y:pcbnew.VECTOR2I(mm(x),mm(y));D=json.load(open('facade.json'));W,H=200,119
# Police Archivo : paquet npm @fontsource-variable/archivo, fichier a copier dans ce dossier
ft=instantiateVariableFont(TTFont('archivo-latin-wdth-normal.woff2'),{'wght':900,'wdth':125});gs=ft.getGlyphSet();cm=ft.getBestCmap();U=ft['head'].unitsPerEm
def text(t,h,width=None):  # polygone centre en 0,0 ; h = hauteur de capitale en mm
    x=0;out=None
    for ch in t:
        g=cm[ord(ch)];p=DecomposingRecordingPen(gs);gs[g].draw(p);cur=[];cs=[]
        for op,a in p.value:
            if op=='moveTo': cur=[a[0]]
            elif op=='lineTo': cur.append(a[0])
            elif op=='qCurveTo':
                P=[cur[-1]]+list(a);pts=[P[0]]
                on=P[0]
                for i in range(1,len(P)-1):
                    c=P[i];e=P[i+1] if i==len(P)-2 else ((P[i][0]+P[i+1][0])/2,(P[i][1]+P[i+1][1])/2)
                    for k in range(1,7): u=k/6;cur.append(((1-u)**2*on[0]+2*u*(1-u)*c[0]+u*u*e[0],(1-u)**2*on[1]+2*u*(1-u)*c[1]+u*u*e[1]))
                    on=e
            elif op=='curveTo':
                o=cur[-1];c1,c2,e=a
                for k in range(1,9): u=k/8;cur.append(tuple((1-u)**3*o[i]+3*u*(1-u)**2*c1[i]+3*u*u*(1-u)*c2[i]+u**3*e[i] for i in(0,1)))
            elif op in('closePath','endPath') and len(cur)>2: cs.append(cur)
        G=None
        for c in cs:  # regle pair-impair
            q=Polygon(c).buffer(0);G=q if G is None else G.symmetric_difference(q)
        if G is not None: G=af.translate(G,x,0);out=G if out is None else out.union(G)
        x+=gs[g].width
    cap=ft['OS/2'].sCapHeight or 700;k=h/cap;a,b,c,d=out.bounds
    out=af.translate(out,-(a+c)/2,-cap/2);sx=width/(c-a) if width else k
    return af.scale(out,sx,-k,origin=(0,0))
at=lambda g,x,y,a=0:af.translate(af.rotate(g,a,origin=(0,0)),x,y)
silk=[];S={n:Polygon(p) for n,p in D['sh'].items()}
word={'FREEZE':(17,3.7,-6),'RANDOM':(17.5,3.5,5),'MODE':(14.5,3.7,-4)}
VB={'FREEZE':(3,70,16,25),'RANDOM':(20.5,67,15,27),'MODE':(37,71,13,24)}
for n,(w,h,a) in word.items():
    x,y,ww,hh=VB[n];silk.append(S[n].difference(at(text(n,h,w),(x+ww/2)*2-(1 if n=='RANDOM' else 0),(y+hh/2)*1.19,a)))
Dz=[S[f'DESTROY{i}'] for i in range(1,10)];mx=(52+45*158/316)*2;my=(59+37.5*78/154)*1.19
big=at(text('DESTROY',10.6,74.5),mx,my,-3);silk+=[p.difference(big) for p in Dz]
ANG={'OSC':5,'FM':-8,'NOISE':4,'FEEDBACK':-5,'CRUSH':9,'FOLD':-6,'TIME':7,'CHAOS':-3,'VOLUME':-7,'MENU':6}
R={n:13 if n=='CHAOS' else 8 if n in('VOLUME','MENU') else 10.5 for n in ANG};lab={}
for n,(x,y) in D['enc'].items():
    t=text(n,1.95);w=t.bounds[2]-t.bounds[0]+2.6;b=box(-w/2,-1.95,w/2,1.95).difference(t);g=at(b,x,y+R[n]+(4.2 if n=='VOLUME' else 2.7),-ANG[n] if 0 else ANG[n]);silk.append(g);lab[n]=g
vx,vy=D['enc']['VOLUME']
for i in range(11): silk.append(at(box(-.25,-(11.2 if i%5==0 else 10.4),.25,-9.2),vx,vy,-135+27*i))
logo=at(text('CHAOS SEED',3.7),32.5,75.2,-2);silk.append(logo)
bd=pcbnew.BOARD();ds=bd.GetDesignSettings();ds.m_NetSettings.m_DefaultNetClass.SetClearance(mm(.2));ds.m_CopperEdgeClearance=mm(.4)
def poly(g,l):
    for q in(g.geoms if hasattr(g,'geoms') else [g]):
        if q.area<.02: continue
        # KiCad veut des contours sans trous : on coupe la forme en bandes la ou il y a des trous
        if q.interiors:
            hx=Point(q.interiors[0].centroid).x;a,b_,c,d=q.bounds;hx=min(max(hx,a+.01),c-.01)
            poly(q.intersection(box(a-1,b_-1,hx+.06,d+1)),l);poly(q.intersection(box(hx-.06,b_-1,c+1,d+1)),l);continue
        s=pcbnew.PCB_SHAPE(bd,pcbnew.SHAPE_T_POLY);v=pcbnew.VECTOR_VECTOR2I()
        for x,y in list(q.exterior.coords)[:-1]: v.append(V(x,y))
        s.SetPolyPoints(v);s.SetLayer(l);s.SetFilled(True);s.SetWidth(0);bd.Add(s)
for g in silk: poly(g,pcbnew.F_SilkS)
def seg(a,b):
    s=pcbnew.PCB_SHAPE(bd,pcbnew.SHAPE_T_SEGMENT);s.SetStart(V(*a));s.SetEnd(V(*b));s.SetLayer(pcbnew.Edge_Cuts);s.SetWidth(mm(.1));bd.Add(s)
def ring(P): [seg(a,b) for a,b in zip(P,P[1:]) if math.dist(a,b)>1e-4]
def rrect(w,h,r): return list(box(-w/2+r,-h/2+r,w/2-r,h/2-r).buffer(r,quad_segs=8).exterior.coords)
ring([(x+100,y+59.5) for x,y in rrect(200,119,3)])
sx,sy,sa=D['screen'];WIN=(57,29.5);win=at(Polygon(rrect(*WIN,1)),sx,sy,sa);ring(list(win.exterior.coords))
nets={}
def net(n):
    if n not in nets: nets[n]=pcbnew.NETINFO_ITEM(bd,n);bd.Add(nets[n])
    return nets[n]
def hole(x,y,d,ref):
    f=pcbnew.FOOTPRINT(bd);f.SetReference(ref);f.Reference().SetVisible(False);f.Value().SetVisible(False);f.SetPosition(V(x,y));f.SetAttributes(pcbnew.FP_EXCLUDE_FROM_BOM|pcbnew.FP_EXCLUDE_FROM_POS_FILES)
    p=pcbnew.PAD(f);p.SetAttribute(pcbnew.PAD_ATTRIB_NPTH);p.SetShape(pcbnew.PAD_SHAPE_CIRCLE);p.SetSize(V(d,d));p.SetDrillSize(V(d,d));p.SetLayerSet(p.UnplatedHoleMask());f.Add(p);p.SetPosition(V(x,y));bd.Add(f)
for i,(n,(x,y)) in enumerate(D['enc'].items()): hole(x,y,7.0 if n=='VOLUME' else 7.4,f'T{i+1}')
for i,(x,y) in enumerate(D['holes']): hole(x,y,3.2,f'H{i+1}')
# electrodes
m=pcbnew.LoadBoard('chaos-seed-main.kicad_pcb');names=['FREEZE','RANDOM','MODE']+[f'DESTROY{i}' for i in range(1,10)];K={}
for f in m.GetFootprints():
    r=f.GetReference()
    if r[0]=='K': K[int(r[1:])]=(f.GetPosition().x/1e6,f.GetPosition().y/1e6)
def contact(k,nm):
    x,y=K[k];f=pcbnew.FOOTPRINT(bd);f.SetReference(f'K{k}');f.Reference().SetVisible(False);f.Value().SetVisible(False);f.SetPosition(V(x,y));f.SetAttributes(pcbnew.FP_EXCLUDE_FROM_BOM|pcbnew.FP_EXCLUDE_FROM_POS_FILES)
    p=pcbnew.PAD(f);p.SetNumber('1');p.SetAttribute(pcbnew.PAD_ATTRIB_SMD);p.SetShape(pcbnew.PAD_SHAPE_CIRCLE);p.SetSize(V(4.4,4.4));ls=pcbnew.LSET();ls.AddLayer(pcbnew.B_Cu);ls.AddLayer(pcbnew.B_Mask);p.SetLayerSet(ls);f.Add(p);p.SetPosition(V(x,y));p.SetNet(net(nm));bd.Add(f)
def zone(P,l,nm,cl=.3,keep=False):
    z=pcbnew.ZONE(bd);z.SetLayer(l)
    if keep: z.SetIsRuleArea(True);z.SetDoNotAllowCopperPour(True);z.SetDoNotAllowTracks(False);z.SetDoNotAllowVias(False);z.SetDoNotAllowPads(False);z.SetDoNotAllowFootprints(False)
    else: z.SetNet(net(nm));z.SetLocalClearance(mm(cl));z.SetMinThickness(mm(.25));z.SetPadConnection(pcbnew.ZONE_CONNECTION_FULL)
    o=z.Outline();o.NewOutline()
    for x,y in P: o.Append(mm(x),mm(y))
    bd.Add(z);return z
for i,n in enumerate(names):
    contact(i+1,n);zone(list(S[n].buffer(-.4).exterior.coords)[:-1],pcbnew.F_Cu,n)
    x,y=K[i+1];sg=1 if S[n].buffer(-1).contains(Point(x+3.2,y)) else -1
    q=pcbnew.PCB_TRACK(bd);q.SetStart(V(x,y));q.SetEnd(V(x+3.2*sg,y));q.SetWidth(mm(.4));q.SetLayer(pcbnew.B_Cu);q.SetNet(net(n));bd.Add(q)
    q=pcbnew.PCB_VIA(bd);q.SetPosition(V(x+3.2*sg,y));q.SetWidth(mm(.6));q.SetDrill(mm(.3));q.SetNet(net(n));bd.Add(q)
    zone(list(S[n].buffer(.5).exterior.coords)[:-1],pcbnew.B_Cu,None,keep=True)
for k in(13,14): contact(k,'GND')
zone([(.8,.8),(199.2,.8),(199.2,118.2),(.8,118.2)],pcbnew.B_Cu,'GND',.4)
mx_,my_,ma_=D['module']  # contour du module d'ecran, imprime au dos pour le coller droit
MP=list(at(box(-30.75,-19.75,30.75,19.75),mx_,my_,ma_).exterior.coords)
for a_,b_ in zip(MP,MP[1:]):
    s_=pcbnew.PCB_SHAPE(bd,pcbnew.SHAPE_T_SEGMENT);s_.SetStart(V(*a_));s_.SetEnd(V(*b_));s_.SetLayer(pcbnew.B_SilkS);s_.SetWidth(mm(.2));bd.Add(s_)
t=pcbnew.PCB_TEXT(bd);t.SetText('CHAOS SEED V1 - facade rev F');t.SetLayer(pcbnew.B_SilkS);t.SetMirrored(True);t.SetPosition(V(100,66));t.SetTextSize(V(1.6,1.6));t.SetTextThickness(mm(.24));bd.Add(t)
pcbnew.SaveBoard('chaos-seed-facade.kicad_pcb',bd);bd=pcbnew.LoadBoard('chaos-seed-facade.kicad_pcb');pcbnew.ZONE_FILLER(bd).Fill(bd.Zones());bd.BuildConnectivity();pcbnew.SaveBoard('chaos-seed-facade.kicad_pcb',bd)
pcbnew.WriteDRCReport(bd,'drc-facade.rpt',pcbnew.EDA_UNITS_MILLIMETRES,True);T=open('drc-facade.rpt').read()
print(collections.Counter(re.findall(r'^\[(\w+)\]',T,re.M)))
for m_ in list(re.finditer(r'^\[(?!lib_foot)(\w+)\].*?(?=^\[|^\*\*)',T,re.M|re.S))[:8]: print(m_[1],'|',' | '.join(x[1]+' @'+x[0] for x in re.findall(r'@\(([^)]*)\): (.*)',m_[0])))
# controle geometrique de la serigraphie
A=unary_union(silk);H_=[(n,Point(x,y).buffer(R[n])) for n,(x,y) in D['enc'].items()]
for n,l in lab.items():
    for o,c in H_:
        if l.intersects(c) and l.intersection(c).area>.05: print('etiquette',n,'sous le capuchon',o,round(l.intersection(c).area,1))
    for o,q in S.items():
        if l.distance(q)<.6: print('etiquette',n,'touche',o)
for i,(x,y) in enumerate(D['holes']):
    if A.distance(Point(x,y))<3: print('vis',i,'sur serigraphie',round(A.distance(Point(x,y)),2))
print('ecran a',round(min(win.distance(c) for _,c in H_),1),'mm du capuchon le plus proche')

bb=A.bounds;print('serigraphie x',round(bb[0],1),'a',round(bb[2],1),' y',round(bb[1],1),'a',round(bb[3],1))
for a,b_ in((logo,'logo'),): print('logo : distance etiquettes',round(min(a.distance(l) for l in lab.values()),1),' eclats',round(min(a.distance(q) for q in S.values()),1))
