import pcbnew, math, sys, faulthandler; faulthandler.enable()
from shapely.geometry import Polygon, box
from pcbnew import VECTOR2I as V, FromMM as mm
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
f=TTFont('/tmp/f/node_modules/@fontsource-variable/jost/files/jost-latin-wght-normal.woff2'); f.flavor=None; instancer.instantiateVariableFont(f,{'wght':450}).save('/tmp/jost.ttf'); FP=FontProperties(fname='/tmp/jost.ttf')
b=pcbnew.BOARD(); ds=b.GetDesignSettings(); ds.SetBoardThickness(mm(1.6)); ds.m_CopperEdgeClearance=mm(.4); ds.m_TrackMinWidth=mm(.15)
nc=ds.m_NetSettings.m_DefaultNetClass; nc.SetClearance(mm(.2)); nc.SetTrackWidth(mm(.25)); nc.SetViaDiameter(mm(.6)); nc.SetViaDrill(mm(.3))
NET={}
for n in ['GND']+['T%d'%i for i in range(12)]: NET[n]=pcbnew.NETINFO_ITEM(b,n); b.Add(NET[n])
W,H=300,190; F,B,E,SK=pcbnew.F_Cu,pcbnew.B_Cu,pcbnew.Edge_Cuts,pcbnew.F_SilkS
def shape(kind,ly,w): g=pcbnew.PCB_SHAPE(b); g.SetShape(kind); g.SetLayer(ly); g.SetWidth(mm(w)); return g
def seg(x1,y1,x2,y2,ly=E,w=.1): g=shape(pcbnew.SHAPE_T_SEGMENT,ly,w); g.SetStart(V(mm(x1),mm(y1))); g.SetEnd(V(mm(x2),mm(y2))); b.Add(g)
def circ(x,y,r,ly=E,w=.1): g=shape(pcbnew.SHAPE_T_CIRCLE,ly,w); g.SetCenter(V(mm(x),mm(y))); g.SetEnd(V(mm(x+r),mm(y))); b.Add(g)
def arc(cx,cy,r,a0): 
    g=shape(pcbnew.SHAPE_T_ARC,E,.1); p=[V(mm(cx+r*math.cos(math.radians(a))),mm(cy+r*math.sin(math.radians(a)))) for a in(a0,a0+45,a0+90)]; g.SetArcGeometry(*p); b.Add(g)
def rrect(x1,y1,x2,y2,r):
    seg(x1+r,y1,x2-r,y1);seg(x2,y1+r,x2,y2-r);seg(x2-r,y2,x1+r,y2);seg(x1,y2-r,x1,y1+r); arc(x1+r,y1+r,r,180);arc(x2-r,y1+r,r,270);arc(x2-r,y2-r,r,0);arc(x1+r,y2-r,r,90)
rrect(0,0,W,H,3)
ENC=[('MASS','Sub',34,76),('TENSION','Note',76,48),('DEPTH','Clarté',125,30),('MOTION','Événements',175,30),('DARKNESS','Abysse',224,48),('DISSOLVE','Grains',266,76)]
HOLES=[(x,y,7.2) for _,_,x,y in ENC]+[(150,118,7.2),(274,21,7.2),(118,120,4.2),(182,120,4.2),(7,7,3.2),(293,7,3.2),(7,183,3.2),(293,183,3.2)]
JOY=30.0; WIN=(58,30.5)      # a confirmer avec les pieces choisies
for x,y,d in HOLES+[(36,125,JOY)]: circ(x,y,d/2)
rrect(150-WIN[0]/2,80-WIN[1]/2,150+WIN[0]/2,80+WIN[1]/2,.8)
def text(s,x,y,size,al='c'):
    tp=TextPath((0,0),s,size=size,prop=FP); bb=tp.get_extents(); dx=x-(bb.x0+bb.x1)/2 if al=='c' else x-bb.x0
    acc=Polygon(); qs=[Polygon([(px+dx,y-py) for px,py in q]) for q in tp.to_polygons(closed_only=True) if len(q)>3]
    sg=max(qs,key=lambda p:p.area).exterior.is_ccw      # meme sens que le plus grand contour : plein, sinon : trou
    for q in qs:
        if q.exterior.is_ccw==sg: acc=acc.union(q.buffer(0))
    for q in qs:
        if q.exterior.is_ccw!=sg: acc=acc.difference(q.buffer(0))
    def out(p):      # sans trou : on tranche la lettre au milieu de chaque trou
        if p.is_empty: return
        if hasattr(p,'geoms'): [out(k) for k in p.geoms]; return
        if p.geom_type!='Polygon' or p.area<1e-4: return
        if p.interiors:
            c=p.interiors[0].centroid.x; a=p.bounds; out(p.intersection(box(a[0]-1,a[1]-1,c,a[3]+1))); out(p.intersection(box(c,a[1]-1,a[2]+1,a[3]+1))); return
        g=shape(pcbnew.SHAPE_T_POLY,SK,0); v=pcbnew.VECTOR_VECTOR2I(); [v.append(V(mm(float(px)),mm(float(py)))) for px,py in p.exterior.coords[:-1]]; g.SetPolyPoints(v); g.SetFilled(True); b.Add(g)
    out(acc)
text('NOCTURNE',17,21,8.2,'l'); text('Volume',274,35.5,4)
for n,s2,x,y in ENC: text(n,x,y+18.6,4.2); text(s2,x,y+23,3.3)
text('SAVE',118,132.6,4); text('MEMORY',182,132.6,4)
for i,(n,j) in enumerate(zip(['Dormant','Drift','Unease','Collapse'],['Aube','Brise','Rivière','Plein soleil'])): text(n,60,141.2-i*10,3.7,'l'); text(j,79,141.2-i*10,3.7,'l')
ENG=[('FOUNDATION',229,113),('RESONATOR',269,113),('PARTICLES',229,136),('ABYSS',269,136)]
for n,x,y in ENG: circ(x,y,6.9,SK,.3); text(n,x,y+11.2,3.7)
# ---- electrodes
def zone(ly,net,pts,clr=.3,prio=1):
    z=pcbnew.ZONE(b); z.SetLayer(ly); z.SetNet(NET[net]); o=z.Outline(); o.NewOutline(); [o.Append(mm(x),mm(y)) for x,y in pts]; z.SetLocalClearance(mm(clr)); z.SetMinThickness(mm(.25)); z.SetAssignedPriority(prio); z.SetPadConnection(pcbnew.ZONE_CONNECTION_FULL); b.Add(z); return z
X0,X1,Y0,Y1,P=18,282,152,184,33
edge=lambda x,off,flat:[(x+off+(0 if flat else (6 if k%2 else -6)),Y0+k*4) for k in range(9)]
for i in range(8): zone(F,'T%d'%i,edge(X0+i*P,.4,i==0)+edge(X0+(i+1)*P,-.4,i==7)[::-1])
for i,(n,x,y) in enumerate(ENG): zone(F,'T%d'%(8+i),[(x+6.3*math.cos(a*math.pi/36),y+6.3*math.sin(a*math.pi/36)) for a in range(72)])
for x1,y1,x2,y2 in[(X0-1.2,Y0-1.2,X1+1.2,Y0-1.2),(X1+1.2,Y0-1.2,X1+1.2,Y1+1.2),(X1+1.2,Y1+1.2,X0-1.2,Y1+1.2),(X0-1.2,Y1+1.2,X0-1.2,Y0-1.2)]: seg(x1,y1,x2,y2,SK,.25)
# ---- 14 plages a souder au dos (nappe vers J3)
fp=pcbnew.FOOTPRINT(b); fp.SetReference('J1'); fp.SetValue('Nappe vers J3'); fp.SetPosition(V(mm(150),mm(146.5))); fp.SetAttributes(pcbnew.FP_SMD|pcbnew.FP_EXCLUDE_FROM_BOM|pcbnew.FP_EXCLUDE_FROM_POS_FILES); b.Add(fp)
px=lambda k:133.75+2.5*k; ls=pcbnew.LSET(); ls.AddLayer(B); ls.AddLayer(pcbnew.B_Mask)
for k in range(14):
    p=pcbnew.PAD(fp); p.SetNumber(str(k+1)); p.SetAttribute(pcbnew.PAD_ATTRIB_SMD); p.SetShape(pcbnew.PAD_SHAPE_ROUNDRECT); p.SetRoundRectRadiusRatio(.2); p.SetSize(V(mm(1.7),mm(3.6))); p.SetLayerSet(ls); p.SetNet(NET['T%d'%k if k<12 else 'GND']); fp.Add(p); p.SetPosition(V(mm(px(k)),mm(146.5))); p.SetPos0(V(mm(px(k)-150),0)) if hasattr(p,'SetPos0') else p.SetLocalCoord()
fp.Reference().SetVisible(False); fp.Value().SetVisible(False)
def path(net,pts):
    for a,c in zip(pts,pts[1:]):
        t=pcbnew.PCB_TRACK(b); t.SetStart(V(mm(a[0]),mm(a[1]))); t.SetEnd(V(mm(c[0]),mm(c[1]))); t.SetLayer(B); t.SetWidth(mm(.25)); t.SetNet(NET[net]); b.Add(t)
    v=pcbnew.PCB_VIA(b); v.SetPosition(V(mm(pts[0][0]),mm(pts[0][1]))); v.SetWidth(mm(.6)); v.SetDrill(mm(.3)); v.SetNet(NET[net]); b.Add(v)
for i in range(8):
    xc=X0+P*(i+.5); ln=149.4+.55*(i if i<4 else 7-i); path('T%d'%i,[(xc,154),(xc,ln),(px(i),ln),(px(i),146.5)])
path('T8',[(229,113),(214,113),(214,141.0),(px(8),141.0),(px(8),146.5)])
path('T9',[(269,113),(269,124.5),(216,124.5),(216,141.8),(px(9),141.8),(px(9),146.5)])
path('T10',[(229,136),(218,136),(218,142.6),(px(10),142.6),(px(10),146.5)])
path('T11',[(269,136),(269,143.5),(px(11),143.5),(px(11),146.5)])
z=zone(B,'GND',[(1,1),(W-1,1),(W-1,H-1),(1,H-1)],.5,0); z.SetFillMode(pcbnew.ZONE_FILL_MODE_HATCH_PATTERN); z.SetHatchThickness(mm(.3)); z.SetHatchGap(mm(2)); z.SetHatchOrientation(pcbnew.EDA_ANGLE(45,pcbnew.DEGREES_T))
def btxt(s,x,y,sz=1.4):
    t=pcbnew.PCB_TEXT(b); t.SetText(s); t.SetPosition(V(mm(x),mm(y))); t.SetLayer(pcbnew.B_SilkS); t.SetMirrored(True); t.SetTextSize(V(mm(sz),mm(sz))); t.SetTextThickness(mm(.18)); b.Add(t)
btxt('NOCTURNE  facade v0.1',60,165,2); btxt('J1 vers J3 : 1',125,146.5); btxt('13-14 GND',174.5,146.5)
n='Nocturne facade v0.1.kicad_pcb'; b.Save(n); b2=pcbnew.LoadBoard(n); pcbnew.ZONE_FILLER(b2).Fill(b2.Zones()); b2.Save(n)
# capacite estimee (a vide) : electrode contre masse quadrillee
A=P*32; print('capacité estimée d une grande zone : %.0f pF plus la nappe'%(8.854e-3*4.4*A*(1-(2/2.3)**2)/1.6*1.5))
