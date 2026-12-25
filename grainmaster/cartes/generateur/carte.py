import sys,re,math,json,os

from sexpr import parse,find,first
import pcbnew as K
from shapely.geometry import Polygon,Point,box
from shapely.ops import unary_union
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
FP=FontProperties(fname='gabarito.ttf');LIB='/usr/share/kicad/footprints/'
mm=lambda v:K.FromMM(float(v));V=lambda x,y:K.VECTOR2I(mm(150+x),mm(120-y))   # repere du boitier 3D : centre, y vers l'arriere
def arc3(a,b,c):
    ax,ay=a;bx,by=b;cx,cy=c;d=2*(ax*(by-cy)+bx*(cy-ay)+cx*(ay-by));A,B,C=ax*ax+ay*ay,bx*bx+by*by,cx*cx+cy*cy
    o=((A*(by-cy)+B*(cy-ay)+C*(ay-by))/d,(A*(cx-bx)+B*(ax-cx)+C*(bx-ax))/d);r=math.dist(o,a);t=[math.atan2(p[1]-o[1],p[0]-o[0]) for p in(a,b,c)]
    s=(t[2]-t[0])%math.tau
    if not (t[1]-t[0])%math.tau<s:s-=math.tau
    return [(o[0]+r*math.cos(t[0]+s*i/16),o[1]+r*math.sin(t[0]+s*i/16)) for i in range(1,17)]
def blades():
    out=[]
    for ln in open('../../boitier/source/touches.part.txt'):
        if not re.match(r'\s*blade\d+ = path',ln):continue
        P=lambda s:tuple(map(float,s.split(',')));t=re.findall(r"arc\(\[([^\]]+)\], (through|center): \[([^\]]+)\](?:, way: (\w+))?\)",ln);p=[P(re.search(r'path\(\[([^\]]+)\]',ln)[1])]
        for e,k,q,w in t:
            e,q=P(e),P(q);a=p[-1]
            if k=='center':
                r=math.dist(a,q);t0=math.atan2(a[1]-q[1],a[0]-q[0]);t1=math.atan2(e[1]-q[1],e[0]-q[0]);s=(t1-t0)%math.tau
                if w=='cw':s-=math.tau
                p+=[(q[0]+r*math.cos(t0+s*i/24),q[1]+r*math.sin(t0+s*i/24)) for i in range(1,25)]
            else:p+=arc3(a,q,e)
        out.append(Polygon(p).buffer(0))
    return out
def txt(s,h,x,y,al='c'):
    t=TextPath((0,0),s,size=h/.7,prop=FP);L=[Polygon(p).buffer(0) for p in t.to_polygons() if len(p)>3]
    vide=[p for p in L if any(q is not p and q.area>p.area and q.buffer(.01).contains(p) for q in L)];plein=[p for p in L if not any(p is v for v in vide)]
    g=unary_union(plein).difference(unary_union(vide)) if vide else unary_union(plein)
    b=g.bounds;from shapely.affinity import translate
    return translate(g,x-((b[0]+b[2])/2 if al=='c' else b[0]),y)
pill=lambda x,y,w,h:box(x-w/2+h/2,y-1e-3,x+w/2-h/2,y+1e-3).buffer(h/2,32)
rr=lambda x,y,w,h,r:box(x-w/2+r,y-h/2+r,x+w/2-r,y+h/2-r).buffer(r,24)
class Carte:
    def __init__(s,proj,net):
        s.p=proj;s.b=K.BOARD();s.nets={};s.fp={};t=parse(open(net).read());s.pn={}
        for n in find(first(t,'nets'),'net'):
            nm=first(n,'name')[1];i=K.NETINFO_ITEM(s.b,nm);s.b.Add(i);s.nets[nm.lstrip('/')]=i
            for q in find(n,'node'):s.pn[(first(q,'ref')[1],first(q,'pin')[1])]=i
        s.comp={first(c,'ref')[1]:(first(c,'footprint')[1],first(c,'value')[1]) for c in find(first(t,'components'),'comp')}
        d=s.b.GetDesignSettings();d.m_TrackMinWidth=mm(.14);d.m_MinClearance=mm(.13);d.m_ViasMinSize=mm(.5);d.m_MinThroughDrill=mm(.3);d.m_CopperEdgeClearance=mm(.3)
        n=d.m_NetSettings.m_DefaultNetClass;fin=proj.endswith('facade');n.SetClearance(mm(.15 if fin else .17));n.SetTrackWidth(mm(.15 if fin else .22));n.SetViaDiameter(mm(.6));n.SetViaDrill(mm(.3))
    def add(s,ref,f):
        f.SetReference(ref);f.SetValue(s.comp[ref][1]);
        if f.GetParent() is None:s.b.Add(f)
        s.fp[ref]=f
        for p in f.Pads():
            i=s.pn.get((ref,p.GetNumber()))
            if i:p.SetNet(i)
    def put(s,ref,x,y,rot=0,back=0,axe=None):
        l,n=s.comp[ref][0].split(':');f=K.FootprintLoad(LIB+l+'.pretty',n);f.SetFPID(K.LIB_ID(l,n));s.b.Add(f);f.SetPosition(V(x,y))
        if back:f.Flip(V(x,y),True)
        f.SetOrientationDegrees(rot)
        if axe:f.Move(V(x,y)-f.GetPosition()-(s._rot(axe,rot)))
        s.add(ref,f);f.Reference().SetTextSize(K.VECTOR2I(mm(.8),mm(.8)));f.Reference().SetTextThickness(mm(.12))
        return f
    def _rot(s,a,r):
        t=math.radians(r);c,q=math.cos(t),math.sin(t);return K.VECTOR2I(mm(a[0]*c+a[1]*q),mm(-a[0]*q+a[1]*c))
    def poly(s,g,layer,w=0):
        # polygones pleins ; les trous (lettres) passent par une coupe
        for q in(g.geoms if hasattr(g,'geoms') else [g]):
            if q.is_empty or q.area<.01:continue
            if q.interiors:
                x0,y0,x1,y1=q.bounds;h=q.interiors[0];cx=Polygon(h).centroid.x;s.poly(q.intersection(box(x0-1,y0-1,cx+.06,y1+1)),layer,w);s.poly(q.intersection(box(cx-.06,y0-1,x1+1,y1+1)),layer,w);continue
            e=K.PCB_SHAPE(s.b);e.SetShape(K.SHAPE_T_POLY);e.SetFilled(True);e.SetLayer(layer);e.SetWidth(mm(w));c=K.SHAPE_LINE_CHAIN()
            for x,y in list(q.exterior.coords)[:-1]:c.Append(V(x,y))
            c.SetClosed(True);ps=K.SHAPE_POLY_SET();ps.AddOutline(c);e.SetPolyShape(ps);s.b.Add(e)
    def cut(s,x,y,w,h,r):
        L=K.Edge_Cuts
        def seg(a,b):e=K.PCB_SHAPE(s.b);e.SetShape(K.SHAPE_T_SEGMENT);e.SetStart(V(*a));e.SetEnd(V(*b));e.SetLayer(L);e.SetWidth(mm(.1));s.b.Add(e)
        x0,x1,y0,y1=x-w/2,x+w/2,y-h/2,y+h/2;seg((x0+r,y0),(x1-r,y0));seg((x0+r,y1),(x1-r,y1));seg((x0,y0+r),(x0,y1-r));seg((x1,y0+r),(x1,y1-r))
        for cx,cy,a in((x1-r,y1-r,0),(x0+r,y1-r,90),(x0+r,y0+r,180),(x1-r,y0+r,270)):
            q=lambda t:(cx+r*math.cos(math.radians(t)),cy+r*math.sin(math.radians(t)));e=K.PCB_SHAPE(s.b);e.SetShape(K.SHAPE_T_ARC);e.SetArcGeometry(V(*q(a)),V(*q(a+45)),V(*q(a+90)));e.SetLayer(L);e.SetWidth(mm(.1));s.b.Add(e)
    def hole(s,n,x,y,d):
        f=K.FOOTPRINT(s.b);f.SetReference(n);f.SetValue(f'trou {d}');f.SetPosition(V(x,y));f.Reference().SetVisible(False);f.Value().SetVisible(False);f.SetAttributes(K.FP_EXCLUDE_FROM_BOM|K.FP_EXCLUDE_FROM_POS_FILES|K.FP_BOARD_ONLY);p=K.PAD(f);p.SetAttribute(K.PAD_ATTRIB_NPTH);p.SetShape(K.PAD_SHAPE_CIRCLE);p.SetSize(K.VECTOR2I(mm(d),mm(d)));p.SetDrillSize(K.VECTOR2I(mm(d),mm(d)));p.SetLayerSet(p.UnplatedHoleMask());p.SetPosition(V(x,y));f.Add(p);s.b.Add(f)
    def zone(s,net,layer,w,h,r,cy=0,hatch=0,cl=.25):
        z=K.ZONE(s.b);z.SetLayer(layer);z.SetNet(s.nets[net]);o=z.Outline();o.NewOutline()
        for x,y in rr(0,cy,w,h,r).exterior.coords:o.Append(V(x,y))
        z.SetLocalClearance(mm(cl));z.SetMinThickness(mm(.2));z.SetPadConnection(K.ZONE_CONNECTION_THERMAL);z.SetThermalReliefGap(mm(.25));z.SetThermalReliefSpokeWidth(mm(.35));z.SetIslandRemovalMode(K.ISLAND_REMOVAL_MODE_ALWAYS)
        if hatch:z.SetFillMode(K.ZONE_FILL_MODE_HATCH_PATTERN);z.SetHatchThickness(mm(.25));z.SetHatchGap(mm(1.2));z.SetHatchOrientation(K.EDA_ANGLE(45,K.DEGREES_T))
        s.b.Add(z)
    def save(s):s.b.BuildConnectivity();K.SaveBoard(s.p+'.kicad_pcb',s.b)
VIS=[(-106.5,64),(106.5,64),(-106.5,-65),(106.5,-65)]
APP=[(-54.3,-65.5),(0,-65.5),(54.3,-65.5),(-56,-16),(-.5,-11),(-.5,29),(36.75,-4.75),(64.75,34),(6,64.5),(-107,-16),(-107,43),(107,34),(107,-19.75)]
ENC=[(11,47),(32.5,47),(54,47),(75.5,47),(11,21),(32.5,21),(54,21),(75.5,21),(98.5,47)];VOL=(98.5,21)
