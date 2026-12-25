import re,uuid,subprocess
from board import P,N,ENC
D='/usr/share/kicad/symbols/'
def block(lib,name):
    t=open(D+lib+'.kicad_sym').read(); i=t.index('(symbol "%s"'%name); d=0;j=i
    while 1:
        if t[j]=='"':
            j+=1
            while t[j]!='"': j+=2 if t[j]=='\\' else 1
        elif t[j]=='(':d+=1
        elif t[j]==')':
            d-=1
            if d==0:break
        j+=1
    return t[i:j+1]
def sym(ref,val):
    k=ref.rstrip('0123456789')
    if 'tantale' in val: return ('Device','C_Polarized')
    if ref=='U6': return ('Regulator_Linear','AP1117-15')
    if k=='TP': return ('Connector','TestPoint')
    if ref in('U1','U2','U3','U4','U5'): return {'U1':('MCU_Module','Electrosmith_Daisy_Seed_Rev4'),'U2':('Sensor_Touch','MPR121QR2'),'U3':('Interface_Expansion','MCP23017_SO'),'U4':('Amplifier_Operational','LM2904'),'U5':('Isolator','H11L1')}[ref]
    if k=='J': return ('Connector_Generic','Conn_01x%02d'%len(N[ref]))
    if k=='SW': return ('Switch','SW_Push') if ref in('SW8','SW9') else ('Device','RotaryEncoder_Switch')
    return ('Device',{'R':'R','C':'C','D':'D','RV':'R_Potentiometer'}[k])
U=lambda:str(uuid.uuid4()); ROOT=U()
libs={};out=[]
def pins(b):
    r=[]
    for u in re.finditer(r'\(symbol "[^"]*_(\d+)_(\d+)"',b):
        s=block_at(b,u.start())
        for m in re.finditer(r'\(pin \w+ \w+\s*\(at ([-\d.]+) ([-\d.]+) (\d+)\).*?\(number "([^"]*)"',s,re.S): r.append((int(u.group(1)),float(m[1]),float(m[2]),int(m[3]),m[4]))
    return r
def block_at(t,i):
    d=0;j=i
    while 1:
        if t[j]=='"':
            j+=1
            while t[j]!='"': j+=2 if t[j]=='\\' else 1
        elif t[j]=='(':d+=1
        elif t[j]==')':
            d-=1
            if d==0:return t[i:j+1]
        j+=1
pos={'U1':(100,95),'U2':(240,75),'U3':(240,165),'U4':(100,215),'U5':(100,290)}
xy={}
grid=lambda refs,x0,y0,dx,dy,n:[xy.__setitem__(r,(x0+i%n*dx,y0+i//n*dy)) for i,r in enumerate(refs)]
grid(['SW%d'%i for i in range(1,8)]+['SW8','SW9'],330,40,65,32,4)
grid(['R%d'%i for i in range(1,13)],310,150,22,38,6); grid(['R13','C1','C2','C3','R14','R15','R16','C11','C13','C14','R27','C15'],455,150,22,38,4)
grid(['C4','C5','R17','R18','R19','R20','C6','C12'],190,240,22,38,4); grid(['R21','R22','R23','R24','R28'],290,240,22,38,4)
grid(['R25','R26','C7','D1'],160,320,24,38,4); grid(['RV1','C8','C9','C10'],290,300,24,38,4)
grid(['J1','J2','J3','J4','J5','J6','J7','J8'],400,250,45,60,3)
grid(['U6','C16','C17','R29','R30'],190,355,40,38,5); grid(['TP%d'%i for i in range(1,11)],400,375,20,20,5)
xy.update(pos); g=lambda v:round(round(v/1.27)*1.27,2)
def prop(k,v,x,y,h=''): return f'(property "{k}" "{v}" (at {x} {y} 0) (effects (font (size 1.27 1.27)){h}))'
for ref,lib,fp,val,*_,lcsc in P:
    l,n=sym(ref,val); b=libs.setdefault((l,n),block(l,n)); ps=pins(b); us=sorted({p[0] for p in ps}-{0}) or [1]
    for ui,u in enumerate(us):
        x,y=xy[ref]; x,y=g(x),g(y+ui*28 if len(us)>1 else y); mine=[p for p in ps if p[0] in(0,u)]
        top=max(p[2] for p in mine); hide=' hide'
        out.append(f'(symbol (lib_id "{l}:{n}") (at {x} {y} 0) (unit {u}) (in_bom yes) (on_board yes) (dnp no) (uuid {U()}) '+prop('Reference',ref,g(x+5),g(y-top-(6 if len(mine)>5 else 1)))+prop('Value',val,g(x+5),g(y-top-(6 if len(mine)>5 else 1)+2.54))+prop('Footprint',lib+':'+fp,x,y,hide)+(prop('LCSC',lcsc,x,y,hide) if lcsc else '')+''.join(f'(pin "{p[4]}" (uuid {U()}))' for p in mine)+f'(instances (project "Nocturne carte v0.6" (path "/{ROOT}" (reference "{ref}") (unit {u})))))')
        for _,px,py,a,num in mine:
            sx,sy=round(x+px,2),round(y-py,2); net=N[ref].get(num)
            if net:
                la={0:180,180:0,90:270,270:90}[a]; j='right' if la in(180,270) else 'left'
                out.append(f'(global_label "{net}" (shape passive) (at {sx} {sy} {la}) (effects (font (size 1.1 1.1)) (justify {j})) (uuid {U()}))')
            else: out.append(f'(no_connect (at {sx} {sy}) (uuid {U()}))')
L=''.join(b.replace(f'(symbol "{n}"',f'(symbol "{l}:{n}"',1) for (l,n),b in libs.items())
f='Nocturne carte v0.6.kicad_sch'
open(f,'w').write(f'(kicad_sch (version 20230121) (generator eeschema) (uuid {ROOT}) (paper "A2") (title_block (title "NOCTURNE, carte principale") (rev "0.6") (date "2026-12-25")) (lib_symbols {L}) '+'\n'.join(out)+' (sheet_instances (path "/" (page "1"))))')
subprocess.run(['kicad-cli','sch','export','netlist','-o','n.net',f],check=True,capture_output=True)
t=open('n.net').read(); A={}
for m in re.finditer(r'\(net \(code "\d+"\) \(name "([^"]*)"\)(.*?)(?=\(net \(code|\Z)',t,re.S):
    for r,p in re.findall(r'\(ref "([^"]+)"\) \(pin "([^"]+)"',m[2]): A[(r,p)]=m[1]
import pcbnew
b=pcbnew.LoadBoard('Nocturne carte v0.6.kicad_pcb'); B={(p.GetParent().GetReference(),p.GetNumber()):p.GetNetname() for p in b.GetPads() if p.GetNetname()}
A={k:v for k,v in A.items() if not v.startswith('unconnected')}
print('schema',len(A),'carte',len(B),'differences',[(k,A.get(k),B.get(k)) for k in set(A)|set(B) if A.get(k)!=B.get(k)][:10])
