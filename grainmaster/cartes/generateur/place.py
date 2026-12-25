import json
from carte import *
F,B=K.F_SilkS,K.B_SilkS
# ================= principale : petites pieces dessus (cote facade), Daisy et fils dessous
m=Carte('grainmaster-principale','principale.net')
m.cut(0,-.4,221.1,136.6,8)
for i,p in enumerate(VIS):m.hole(f'H{i+1}',*p,3.2)
for i,p in enumerate(APP):m.hole(f'AP{i+1}',*p,3.2)
for i,(x,y) in enumerate(ENC):
    m.put(f'SW{i+1}',x,y,0,0,axe=(7.5,2.5))
    for k in range(3):m.put(f'R{21+3*i+k}',x-10.75,y+2.6-2.6*k)
m.put('RV1',*VOL,0,0,axe=(7.5,2.5))
for i,x in enumerate((14,30,46,80)):m.put(f'U{i+1}',x,34,90);m.put(f'C{13+i}',x+7.4,34,90)
f=K.FOOTPRINT(m.b);f.SetFPID(K.LIB_ID('GrainMaster','Daisy_Seed3'));f.SetPosition(V(-86,41.25))
for n in range(1,41):
    x=-7.62 if n<21 else 7.62;y=(24.13-2.54*(n-1)) if n<21 else (24.13-2.54*(40-n));p=K.PAD(f);p.SetNumber(str(n));p.SetAttribute(K.PAD_ATTRIB_PTH);p.SetShape(K.PAD_SHAPE_RECT if n==1 else K.PAD_SHAPE_CIRCLE);p.SetSize(K.VECTOR2I(mm(1.7),mm(1.7)));p.SetDrillSize(K.VECTOR2I(mm(1),mm(1)));p.SetLayerSet(p.PTHMask());p.SetPosition(V(-86+x,41.25+y));p.SetPos0(K.VECTOR2I(mm(x),mm(-y)));f.Add(p)
for a,b in(((-9,25.6),(9,25.6)),((9,25.6),(9,-25.6)),((9,-25.6),(-9,-25.6)),((-9,-25.6),(-9,25.6)),((-4.5,27.2),(4.5,27.2)),((-4.5,27.2),(-4.5,25.6)),((4.5,27.2),(4.5,25.6))):
    e=K.FP_SHAPE(f);e.SetShape(K.SHAPE_T_SEGMENT);e.SetLayer(F);e.SetWidth(mm(.15));e.SetStart(V(-86+a[0],41.25+a[1]));e.SetEnd(V(-86+b[0],41.25+b[1]));e.SetStart0(K.VECTOR2I(mm(a[0]),mm(-a[1])));e.SetEnd0(K.VECTOR2I(mm(b[0]),mm(-b[1])));f.Add(e)
m.b.Add(f);f.Flip(V(-86,41.25),True);m.add('A1',f);f.Reference().SetVisible(False)
for r,x,y in(('J1',24,60),('J2',45,60),('J3',71,60),('J4',92,60),('J5',-48,56)):m.put(r,x-1,y,0,1)
for ch,x,q in((0,29,(1,1,2,2,3,4)),(1,50,(5,3,6,4,7,8))):
    a,c,b2,c2,d,e=q
    m.put(f'R{a}',x,62.2);m.put(f'C{c}',x+3.8,62.2);m.put(f'R{b2}',x+7.6,62.2);m.put(f'C{c2}',x,58.6);m.put(f'R{d}',x+3.8,58.6);m.put(f'R{e}',x+7.6,58.6)
m.put('U5',64,60.4,0);m.put('C7',64,56.6)
for a,b2,c,y in((9,10,5,61.6),(11,12,6,58)):m.put(f'R{a}',11.8,y);m.put(f'R{b2}',15.4,y);m.put(f'C{c}',19.4,y)
m.put('R14',75.8,60);m.put('R16',96.8,60);m.put('R13',-73.5,22.2);m.put('R15',-73.5,19.7)
m.put('C12',-98.4,16.6);m.put('C8',-98.4,20)
m.put('R17',-43,58.6);m.put('R18',-43,56);m.put('C9',-43,53.4)
m.put('J6',-24,-14,0);m.put('C10',-32,-17,90);m.put('C11',-32,-22,90)
m.put('J7',22,-42,0);m.put('R19',29,-40);m.put('R20',29,-43)
# microSD : dessus, la fente au bord arriere, a cote de la Daisy. Condos et resistances juste derriere ses pattes
m.put('J8',-64,59.2,180)
_n=sorted((r for r in m.comp if r not in m.fp),key=lambda r:(r[0],int(r[1:])));print('microSD :',_n)
for k,q in enumerate([q for q in _n if q[0]=='R']):m.put(q,-70.4+3.2*k,47.2,90)
for k,q in enumerate([q for q in _n if q[0]=='C']):m.put(q,-54.2+2.6*k,48,90)
def t(b,s,x,y,h=1.2,l=F,j=0):
    e=K.PCB_TEXT(b.b);e.SetText(s);e.SetPosition(V(x,y));e.SetLayer(l);e.SetTextSize(K.VECTOR2I(mm(h),mm(h)));e.SetTextThickness(mm(h*.14));e.SetMirrored(l==B);b.b.Add(e)
t(m,'GRAINMASTER principale v0.8',-50,-55,2.2);t(m,'ocTavio 2026',-50,-59,1.4)
for n,x,y in(('IN L',24,54.6),('IN R',45,54.6),('OUT L',71,54.6),('OUT R',92,54.6),('POWER',-48,51)):t(m,n,x,y,1.4,B)
t(m,'DAISY : USB vers ce bord',-62,63,1.2,B)
for i,n in enumerate('3V3 GND DIN CLK CS DC RST'.split()):t(m,n,-26.8,-14-2.54*i,.9)
t(m,'MICRO SD',-64,43.4,1.2);t(m,'ECRAN',-20,-11,1.2);t(m,'VERS FACADE',22,-36.5,1.1)

if not(len(sys.argv)>1 and sys.argv[1]=='f'):m.save()

if len(sys.argv)>1 and sys.argv[1]=='m':sys.exit()
# ================= facade : cuivre tactile devant, puces derriere
f=Carte('grainmaster-facade','facade.net');f.cut(0,0,223,140,8.5);f.cut(-56,13.5,57,29.5,1)
for i,p in enumerate(VIS):f.hole(f'H{i+1}',*p,3.2)
for i,p in enumerate(ENC):f.hole(f'E{i+1}',*p,7.4)
f.hole('E10',*VOL,7)
con=json.load(open('contacts.json'))   # centre de chaque touche
bl=blades();BLO=[(19,2),(54.5,2),(90,2),(19,-11.5),(54.5,-11.5),(90,-11.5),(90,-28)];PAD=[(-95+27.143*i,-54) for i in range(8)]
G=[(b,con[i]) for i,b in enumerate(bl)]+[(Point(p).buffer(11,48),p) for p in PAD]+[(pill(*p,33,10.5),p) for p in BLO]
assert all(g.contains(Point(c)) for g,c in G)
for i,(g,c) in enumerate(G):
    r=f'TP{i+1}';h=K.FOOTPRINT(f.b);h.SetFPID(K.LIB_ID('GrainMaster',f.comp[r][0].split(':')[1]));h.SetPosition(V(*c));h.SetAttributes(K.FP_EXCLUDE_FROM_BOM|K.FP_EXCLUDE_FROM_POS_FILES)
    p=K.PAD(h);p.SetNumber('1');p.SetAttribute(K.PAD_ATTRIB_SMD);p.SetShape(K.PAD_SHAPE_CUSTOM);p.SetAnchorPadShape(K.PAD_SHAPE_CIRCLE);p.SetSize(K.VECTOR2I(mm(1),mm(1)));L=K.LSET();L.AddLayer(K.F_Cu);p.SetLayerSet(L);p.SetPosition(V(*c))
    q=K.VECTOR_VECTOR2I()
    for x,y in list(g.simplify(.02).exterior.coords)[:-1]:q.append(K.VECTOR2I(mm(x-c[0]),mm(c[1]-y)))
    p.AddPrimitivePoly(q,0,True);h.Add(p)
    w=K.PAD(h);w.SetNumber('1');w.SetAttribute(K.PAD_ATTRIB_PTH);w.SetShape(K.PAD_SHAPE_CIRCLE);w.SetSize(K.VECTOR2I(mm(.7),mm(.7)));w.SetDrillSize(K.VECTOR2I(mm(.3),mm(.3)));L=K.LSET();L.AddLayer(K.F_Cu);L.AddLayer(K.B_Cu);w.SetLayerSet(L);w.SetPosition(V(*c));h.Add(w)
    f.add(r,h);h.Reference().SetVisible(False);h.Value().SetVisible(False)
def groupe(u,x,y,r0,n,cr,dx=10,pas=1.6):
    # resistances en colonne, dans l'ordre des pattes de la puce : aucun croisement
    f.put(u,x,y,0,1)
    for k in range(n):f.put(f'R{r0+k}',x+dx,y+(5.5-k)*pas,0,1)
    a,b2,c=cr;f.put(a,x-6.5,y+2.6,0,1);f.put(b2,x-6.5,y,0,1);f.put(c,x-6.5,y-2.6,0,1)
groupe('U11',-73,-19.4,102,12,('C101','R101','C102'));groupe('U12',0,-36,115,8,('C103','R114','C104'));groupe('U13',54.5,-25,124,7,('C105','R123','C106'))
f.put('J11',22,-26,0,1);f.put('C107',29,-26,0,1)
# serigraphie blanche
for g,c in zip(bl,range(12)):
    s=g.buffer(-.15)
    for l,x,y in(('A',-58.05,55.75),('B',-10.55,12.35),('C',-53.95,-35.15),('D',-101.45,8.25)):s=s.difference(txt(l,4.6,x,y-.2))
    f.poly(s,F)
for p,n in zip(PAD,'REC PLAY FREEZE STUTTER SCATTER MUTATE SNAP UNDO'.split()):f.poly(Point(p).buffer(10.85,64).difference(txt(n,2.5,p[0],p[1]-1.25)),F)
for i,(p,n) in enumerate(zip(BLO,'TAPE GRAIN RESON BREAK SPACE MOD MORPH'.split())):
    T=txt(n,2.6,p[0],p[1]-1.3);o=pill(*p,32.7,10.2);f.poly(o.difference(T) if i>4 else unary_union([o.difference(pill(*p,31.3,8.8)),T]),F)
for n,h,x,y,a in(('GrainMaster',7.6,3,-30.5,'l'),('MENU',2.1,98.5,34,'c'),('VOLUME',2.1,98.5,8.8,'c'),('USB',2,-86,64.8,'c'),('IN L',2,24,64.8,'c'),('IN R',2,45,64.8,'c'),('OUT L',2,71,64.8,'c'),('OUT R',2,92,64.8,'c')):f.poly(txt(n,h,x,y,a),F)
t(f,'GRAINMASTER facade v0.3   ocTavio 2026',-56,-62.5,1.4,B);t(f,'VERS CARTE PRINCIPALE',22,-31,1.1,B)
f.save()
