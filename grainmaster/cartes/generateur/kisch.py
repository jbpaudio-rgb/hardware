"""Petit ecrivain de schemas KiCad 7 : vrais symboles de la bibliotheque, etiquettes, fils."""
import sys,uuid,math,copy,csv

from sexpr import parse,dump,find,first,Q
LIB='/usr/share/kicad/symbols/';_c={}
def lib(n):
    if n not in _c:_c[n]={s[1]:s for s in find(parse(open(LIB+n+'.kicad_sym').read()),'symbol')}
    return _c[n]
def sym(l,n):
    s=copy.deepcopy(lib(l)[n]);e=find(s,'extends')
    if e:
        p=e[0][1];b=copy.deepcopy(lib(l)[p])
        for u in find(b,'symbol'):u[1]=Q(u[1].replace(p,n,1))
        own={x[1]:x for x in find(s,'property')};b=[own.pop(x[1]) if isinstance(x,list) and x[0]=='property' and x[1] in own else x for x in b];s=b
    s[1]=Q(l+':'+n);return s
def custom(name,left,right,w,pitch):
    """boite sur mesure ; broches = (numero, nom, type)"""
    n=max(len(left),len(right));h=(n+1)*pitch/2;t=lambda k,v,y,i:f'(property "{k}" "{v}" (at 0 {y} 0) (effects (font (size 1.27 1.27)){" hide" if i else ""}))'
    P=''
    for side,L in((-1,left),(1,right)):
        for i,(no,nm,ty) in enumerate(L):P+=f'(pin {ty} line (at {side*(w/2+5.08)} {(n-1)*pitch/2-i*pitch} {0 if side<0 else 180}) (length 5.08) (name "{nm}" (effects (font (size 1.27 1.27)))) (number "{no}" (effects (font (size 1.27 1.27)))))\n'
    return parse(f'(symbol "GrainMaster:{name}" (in_bom yes) (on_board yes) {t("Reference","A",h+1.27,0)} {t("Value",name,-h-1.27,0)} {t("Footprint","",0,1)} {t("Datasheet","",0,1)} (symbol "{name}_0_1" (rectangle (start {-w/2} {h}) (end {w/2} {-h}) (stroke (width 0.254) (type default)) (fill (type background)))) (symbol "{name}_1_1" {P}))')
u=lambda:str(uuid.uuid4());g=lambda v:round(round(v/1.27)*1.27,2);esc=lambda s:str(s).replace('"','\\"')
class Sch:
    def __init__(s,proj,title,paper):s.p=proj;s.t=title;s.paper=paper;s.id=u();s.libs={};s.o=[];s.exp={};s.bom=[];s.n=0;s.J=[];s.W=[];s.F=[]
    def pins(s,sy,unit):
        r={}
        for k in find(sy,'symbol'):
            a=k[1].rsplit('_',2)
            if int(a[1]) in(0,unit) and int(a[2])<2:
                for p in find(k,'pin'):x,y,an=map(float,first(p,'at')[1:4]);r[first(p,'number')[1]]=(x,y,an)
        return r
    def text(s,t,x,y,z=2.5,b=0):s.o.append(f'(text "{esc(t)}" (at {x} {y} 0) (effects (font (size {z} {z}){" bold" if b else ""}) (justify left bottom)) (uuid {u()}))')
    def frame(s,t,x,y,w,h):
        s.F.append([t,x,y,w,h])
        s.o.append(f'(rectangle (start {x} {y}) (end {x+w} {y+h}) (stroke (width 0.3) (type dash) (color 120 120 120 1)) (fill (type none)) (uuid {u()}))');s.text(t,x+3,y+7,3.5,1)
    def wire(s,*P):s.W=getattr(s,'W',[])+[((g(a[0]),g(a[1])),(g(b[0]),g(b[1]))) for a,b in zip(P,P[1:])]
    def flush(s):
        # un fil est coupe a chaque jonction, comme KiCad le fait
        for a,b in s.W:
            K=sorted([q for q in s.J if (q[1]==a[1]==b[1] and min(a[0],b[0])<q[0]<max(a[0],b[0])) or (q[0]==a[0]==b[0] and min(a[1],b[1])<q[1]<max(a[1],b[1]))],key=lambda q:abs(q[0]-a[0])+abs(q[1]-a[1]));P=[a,*K,b]
            for a_,b_ in zip(P,P[1:]):s.seg(a_,b_)
    def seg(s,*P):
        for a,b in zip(P,P[1:]):s.o.append(f'(wire (pts (xy {g(a[0])} {g(a[1])}) (xy {g(b[0])} {g(b[1])})) (stroke (width 0) (type default)) (uuid {u()}))')
    def dot(s,x,y):s.J.append((g(x),g(y)));s.o.append(f'(junction (at {g(x)} {g(y)}) (diameter 0) (color 0 0 0 0) (uuid {u()}))')
    def label(s,n,x,y,d):
        a={(-1,0):180,(1,0):0,(0,-1):90,(0,1):270}[d];s.o.append(f'(label "{esc(n)}" (at {g(x)} {g(y)} {a}) (effects (font (size 1.27 1.27)) (justify {"right" if a in(180,270) else "left"} bottom)) (uuid {u()}))')
    def power(s,n,x,y):
        s.n+=1;l={'GND':'GND','+3V3':'+3V3','+3V3A':'+3.3VA','FLAG':'PWR_FLAG'}[n];s._inst('power',l,f'#{"FLG" if n=="FLAG" else "PWR"}{s.n:03d}',l,x,y,0,1,'',{},hide=1,tv=(0,3.9 if n=='GND' else -3.9))
    def _inst(s,l,n,ref,val,x,y,rot,unit,fp,extra,hide=0,tv=None,tr=None,j='',bom=1):
        k=l+':'+n
        if k not in s.libs:s.libs[k]=extra.pop('_sym',None) or sym(l,n)
        extra.pop('_sym',None);sy=s.libs[k];P=s.pins(sy,unit);J=f' (justify {j})' if j else '';tr=tr or(0,-3);tv=tv or(0,3)
        pr=lambda a,b,o,h:f'(property "{a}" "{esc(b)}" (at {round(x+o[0],2)} {round(y+o[1],2)} {(360-rot)%180 if rot%180 else 0}) (effects (font (size 1.27 1.27)){J}{" hide" if h else ""}))'
        s.o.append(f'(symbol (lib_id "{k}") (at {x} {y} {rot}) (unit {unit}) (in_bom {"yes" if bom else "no"}) (on_board yes) (dnp no) (uuid {u()}) '+pr('Reference',ref,tr,hide)+pr('Value',val,tv,0 if n!='PWR_FLAG' else 1)+pr('Footprint',fp,(0,0),1)+pr('Datasheet','',(0,0),1)+''.join(pr(a,b,(0,0),1) for a,b in extra.items())+''.join(f'(pin "{p}" (uuid {u()}))' for p in P)+f'(instances (project "{s.p}" (path "/{s.id}" (reference "{ref}") (unit {unit})))))');return P
    def place(s,l,n,ref,val,x,y,nets,rot=0,unit=1,fp='',lcsc='',stub=2.54,tr=None,tv=None,j='',symb=None,desc='',bom=1,wired={}):
        x,y=g(x),g(y);ex={'LCSC':lcsc} if lcsc else {}
        if symb:ex['_sym']=symb
        P=s._inst(l,n,ref,val,x,y,rot,unit,fp,ex,tr=tr,tv=tv,j=j,bom=bom);pos={}
        if unit==1 or not any(b['ref']==ref for b in s.bom):
            if bom:s.bom.append(dict(ref=ref,val=val,fp=fp.split(':')[-1],lcsc=lcsc,desc=desc))
        for p,(px,py,an) in P.items():
            t=math.radians(rot);c,q=round(math.cos(t)),round(math.sin(t));X,Y=g(x+px*c-py*q),g(y-(px*q+py*c));o=math.radians(an+180+rot);d=(round(math.cos(o)),-round(math.sin(o)));pos[p]=(X,Y)
            if p in wired:s.exp[(ref,p)]=wired[p];continue
            net=nets.get(p,'?')
            assert net!='?',(ref,p,'sans net')
            if net is None:s.o.append(f'(no_connect (at {X} {Y}) (uuid {u()}))');continue
            hg=any(v in('GND','+3V3','+3V3A') and abs(math.cos(math.radians(P[q][2]+rot)))>.5 for q,v in nets.items() if q in P)
            s.exp[(ref,p)]=net;L=stub+(10.16 if hg and d[0] and len(P)>2 and net not in('GND','+3V3','+3V3A') and ref[0]!='A' else 0);E=(g(X+d[0]*L),g(Y+d[1]*L))
            if net in('GND','+3V3','+3V3A'):
                if d[1]==(1 if net=='GND' else -1):E=(X,Y)
                else:
                    s.wire((X,Y),E);a=180 if d[0]<0 else 0
                    s.o.append(f'(global_label "{"+3.3VA" if net=="+3V3A" else net}" (shape passive) (at {E[0]} {E[1]} {a}) (effects (font (size 1.27 1.27)) (justify {"right" if a else "left"})) (uuid {u()}))');continue
                s.power(net,*E)
            else:s.wire((X,Y),E);s.label(net,*E,d)
        return pos
    def save(s,rev):
        s.flush()
        open(f'{s.p}.kicad_sch','w').write(f'(kicad_sch (version 20230121) (generator eeschema)\n(uuid {s.id})\n(paper "{s.paper}")\n(title_block (title "{s.t}") (date "2026-12-23") (rev "{rev}") (company "ocTavio"))\n(lib_symbols\n'+'\n'.join(dump(v) for v in s.libs.values())+'\n)\n'+'\n'.join(s.o)+'\n(sheet_instances (path "/" (page "1")))\n)\n')
        open(f'{s.p}.kicad_pro','w').write('{"meta":{"filename":"%s.kicad_pro","version":1}}'%s.p)
