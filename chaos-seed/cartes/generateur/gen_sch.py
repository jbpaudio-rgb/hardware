#!/usr/bin/env python3
"""CHAOS SEED V1 : genere le schema KiCad 7 de la carte principale (python3 gen_sch.py)."""
import re, uuid, math
LIB='/usr/share/kicad/symbols/'; PRJ='chaos-seed-main'
NS=uuid.UUID('63686165-6f73-7365-6564-000000000001'); uid=lambda *k:str(uuid.uuid5(NS,'/'.join(map(str,k))))
ROOT=uid('sheet'); f=lambda v:f'{round(v,4):g}'
def block(s,i):
    d=0;q=False
    for j in range(i,len(s)):
        c=s[j]
        if c=='"' and s[j-1]!='\\': q=not q
        if q: continue
        d+=(c=='(')-(c==')')
        if d==0: return s[i:j+1]
cache={}
def libsym(lib,name):
    if (lib,name) in cache: return cache[lib,name]
    if lib=='chaos': t=OWN[name]
    else:
        s=open(f'{LIB}{lib}.kicad_sym').read(); t=block(s,s.index(f'(symbol "{name}"')); m=re.search(r'\(extends "([^"]+)"\)',t)
        if m: p=m[1]; t=block(s,s.index(f'(symbol "{p}"')).replace(f'(symbol "{p}',f'(symbol "{name}')
    pins=[]
    for sub in re.finditer(r'\(symbol "[^"]*_(\d+)_(\d+)"',t):
        b=block(t,sub.start())
        if int(sub[2])>1: continue
        for m in re.finditer(r'\(pin ',b):
            pb=block(b,m.start()); a=re.search(r'\(at ([-\d.]+) ([-\d.]+) ?([-\d.]*)\)',pb)
            pins.append((int(sub[1]),re.search(r'\(number "([^"]*)"',pb)[1],float(a[1]),float(a[2]),float(a[3] or 0),re.search(r'\(name "([^"]*)"',pb)[1]))
    cache[lib,name]=(t.replace(f'(symbol "{name}"',f'(symbol "{lib}:{name}"',1),pins); return cache[lib,name]
SEEDP={1:'D0',2:'D1',3:'D2',4:'D3',5:'D4',6:'D5',7:'D6',8:'D7 / SPI1 CS',9:'D8 / SPI1 SCK',10:'D9',11:'D10 / SPI1 MOSI',12:'D11 / I2C1 SCL',13:'D12 / I2C1 SDA',14:'D13',15:'D14',16:'AUDIO IN L',17:'AUDIO IN R',18:'AUDIO OUT L',19:'AUDIO OUT R',20:'AGND',
 21:'3V3 A',22:'D15 / A0',23:'D16 / A1',24:'D17 / A2',25:'D18 / A3',26:'D19 / A4',27:'D20 / A5',28:'D21 / A6',29:'D22 / A7',30:'D23 / A8',31:'D24 / A9',32:'D25 / A10',33:'D26',34:'D27',35:'D28 / A11',36:'D29',37:'D30',38:'3V3 D',39:'VIN',40:'DGND'}
def seed():
    e='(effects (font (size 1.27 1.27)))';o=[]
    for n,nm in SEEDP.items():
        L=n<=20;y=24.13-(n-1)*2.54 if L else 24.13-(40-n)*2.54
        ty='power_out' if n in(21,38) else 'power_in' if n in(20,40) else 'bidirectional'
        o.append(f'(pin {ty} line (at {-20.32 if L else 20.32} {f(y)} {0 if L else 180}) (length 2.54) (name "{nm}" {e}) (number "{n}" {e}))')
    return f'''(symbol "Daisy_Seed" (pin_names (offset 1.016)) (in_bom yes) (on_board yes)
 (property "Reference" "A" (at 0 27.94 0) {e}) (property "Value" "Daisy_Seed" (at 0 -29.21 0) {e}) (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide)) (property "Datasheet" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
 (symbol "Daisy_Seed_0_1" (rectangle (start -17.78 26.67) (end 17.78 -26.67) (stroke (width 0.254) (type default)) (fill (type background))))
 (symbol "Daisy_Seed_1_1" {" ".join(o)}))'''
SEED=seed()
def own(lib,n,new): return libsym(lib,n)[0].replace(f'"{lib}:{n}"',f'"{new}"').replace(f'(symbol "{n}_',f'(symbol "{new}_')
OWN={'Daisy_Seed':SEED,'TLV9064':own('Amplifier_Operational','MCP6004','TLV9064'),'74HC165D':own('74xx','74HC165','74HC165D')}
items=[];used={};bom={};intent={};npw=[0]
def xf(px,py,r): return {0:(px,-py),90:(-py,-px),180:(-px,py),270:(py,px)}[r]
WS=[];DOTS=set()
def wire(*pts): WS.extend((tuple(a),tuple(b)) for a,b in zip(pts,pts[1:]) if a!=b)
def flush():  # KiCad exige que les fils soient coupes a chaque jonction
    for a,b in WS:
        on=[d for d in DOTS if min(a[0],b[0])-.01<=d[0]<=max(a[0],b[0])+.01 and min(a[1],b[1])-.01<=d[1]<=max(a[1],b[1])+.01]
        q=sorted({(round(p[0],3),round(p[1],3)) for p in on+[a,b]},key=lambda p:abs(p[0]-a[0])+abs(p[1]-a[1]))
        for u,v in zip(q,q[1:]): items.append(f'(wire (pts (xy {f(u[0])} {f(u[1])}) (xy {f(v[0])} {f(v[1])})) (stroke (width 0) (type default)) (uuid {uid("w",u,v)}))')
def dot(x,y): DOTS.add((x,y)); items.append(f'(junction (at {f(x)} {f(y)}) (diameter 0) (color 0 0 0 0) (uuid {uid("j",x,y)}))')
def label(t,x,y,a=0):
    items.append(f'(label "{t}" (at {f(x)} {f(y)} {a}) (effects (font (size 1.27 1.27)) (justify {"right" if a==180 else "left"} bottom)) (uuid {uid("l",t,x,y)}))')
PW={'GND':'GND','+3.3V':'+3.3V','+3.3VA':'+3.3VA'}
def power(n,x,y,rot=0):
    npw[0]+=1; sym('power',n,f'#PWR{npw[0]:03d}',x,y,rot,n,hide=True)
def sym(lib,name,ref,x,y,rot=0,value=None,nets={},fp='',lcsc='',unit=1,wired=(),hide=False,rp=None,vp=None):
    t,pins=libsym(lib,name);used[lib,name]=t;value=value or name;P={}
    ys=[xf(p[2],p[3],rot)[1] for p in pins if p[0] in(0,unit)];rp=rp or (0,min(ys+[0])-3.2);vp=vp or (0,max(ys+[0])+3.2)
    h='hide';e=lambda k:f'(effects (font (size 1.27 1.27)){" "+h if k else ""})';pw=lib=='power'
    pr=lambda k,v,dx,dy,hd:f'(property "{k}" "{v}" (at {f(x+dx)} {f(y+dy)} {90 if rot in(90,270) else 0}) {e(hd)})'
    up=[p for p in pins if p[0] in (0,unit)]
    items.append(f'(symbol (lib_id "{lib}:{name}") (at {f(x)} {f(y)} {rot}) (unit {unit}) (in_bom {"no" if pw else "yes"}) (on_board yes) (dnp no) (uuid {uid("s",ref,unit)}) '
     +pr('Reference',ref,*rp,pw)+pr('Value',value,*(vp if not pw else (0,3.8 if name=="GND" else -3.6)),False)+pr('Footprint',fp,0,0,True)+pr('Datasheet','',0,0,True)+(pr('LCSC',lcsc,0,0,True) if lcsc else '')
     +' '.join(f'(pin "{p[1]}" (uuid {uid("p",ref,p[1])}))' for p in pins)+f' (instances (project "{PRJ}" (path "/{ROOT}" (reference "{ref}") (unit {unit})))))')
    if not pw: bom.setdefault(ref,(value,fp,lcsc))
    for u,num,px,py,pa,nm in up:
        dx,dy=xf(px,py,rot);X,Y=x+dx,y+dy;P[num]=(X,Y)
        if pw or num in wired: continue
        n=nets.get(num)
        if n is None: items.append(f'(no_connect (at {f(X)} {f(Y)}) (uuid {uid("nc",ref,num)}))');continue
        intent.setdefault(n,set()).add((ref,num))
        ox,oy=xf(-math.cos(math.radians(pa)),-math.sin(math.radians(pa)),rot);ox,oy=round(ox),round(oy);S=2.54
        if n in PW and not ox:
            E=(X+ox*S,Y+oy*S);wire((X,Y),E);power(n,*E)
        elif ox: wire((X,Y),(X+ox*S,Y));label(n,X+ox*S,Y,0 if ox>0 else 180)
        else: wire((X,Y),(X,Y+oy*S));label(n,X,Y+oy*S,0)
    return P
def frame(t,x,y,w,h,sub=''):
    items.append(f'(rectangle (start {x} {y}) (end {x+w} {y+h}) (stroke (width 0.3) (type solid)) (fill (type none)) (uuid {uid("fr",t)}))')
    items.append(f'(text "{t}" (at {x+3} {y+7} 0) (effects (font (size 3 3) bold) (justify left bottom)) (uuid {uid("ft",t)}))')
    if sub: items.append(f'(text "{sub}" (at {x+3} {y+h-3} 0) (effects (font (size 1.7 1.7)) (justify left bottom)) (uuid {uid("fs",t)}))')
R6='Resistor_SMD:R_0603_1608Metric';C6='Capacitor_SMD:C_0603_1608Metric';C8='Capacitor_SMD:C_0805_2012Metric'
PH='Connector_JST:JST_PH_B2B-PH-K_1x02_P2.00mm_Vertical'
RV={'10k':'C25804','100k':'C25803','47k':'C25819','1k':'C21190','100':'C22775','470':'C23179','4.7k':'C23162','2.2k':'C4190','75k 1%':'C23242'}
CV={'100nF':(C6,'C14663'),'10nF':(C6,'C57112'),'100pF':(C6,'C14858'),'1uF 50V':(C8,'C28323'),'10uF':(C8,'C15850'),'47uF':(C8,'C16780')}
cnt={'R':0,'C':0}
def R(v,x,y,rot=0,a=None,b=None,wired=()):
    cnt['R']+=1;off=dict(rp=(0,-2.4),vp=(0,2.9)) if rot in(90,270) else dict(rp=(4.6,-1.3),vp=(4.6,1.3));return sym('Device','R',f'R{cnt["R"]}',x,y,rot,v,{'1':a,'2':b},R6,RV[v],wired=wired,**off)
def C(v,x,y,rot=0,a=None,b=None,wired=()):
    cnt['C']+=1;off=dict(rp=(0,-3.4),vp=(0,4)) if rot in(90,270) else dict(rp=(5.6,-1.3),vp=(6,1.3));return sym('Device','C',f'C{cnt["C"]}',x,y,rot,v,{'1':a,'2':b},*CV[v],wired=wired,**off)
G='GND';V='+3.3V';VA='+3.3VA'
# ---------------------------------------------------------------- 1. Daisy
frame('1. Daisy Seed',12.7,12.7,152.4,99,'Alimentation par la prise USB de la Seed. Seed sur 2 barrettes femelles 1x20 (LCSC C5224030).')
sym('chaos','Daisy_Seed','A1',88.9,58.42,0,'Daisy Seed',{**{k:v for k,v in {'5':'PWR_SW','2':'SR_CLK_S','3':'SR_LOAD','4':'SR_DATA','8':'OLED_CS','9':'OLED_SCK','10':'OLED_DC','11':'OLED_MOSI','12':'I2C_SCL','13':'I2C_SDA','14':'TOUCH_IRQ','15':'UNMUTE','16':'SEED_IN','17':'SEED_IN','18':'SEED_OUT_L','19':'SEED_OUT_R','20':G,'21':VA,'22':'POT_VOL','37':'OLED_RST','38':V,'40':G}.items()}},'chaos-seed:Daisy_Seed_2x20','')
# ---------------------------------------------------------------- 2. alim + volume + ecran
frame('2. Alimentation, VOLUME, ecran',12.7,116.84,152.4,81.28,'J5, ecran Waveshare 2,42 (SSD1309, SPI) : 1 VCC, 2 GND, 3 DIN, 4 CLK, 5 CS, 6 DC, 7 RST.')
for i,(v,n) in enumerate([('10uF',V),('10uF',V),('10uF',VA),('100nF',VA)]): C(v,25.4+i*17.78,137.16,0,n,G)
power(G,101.6,139.7);sym('power','PWR_FLAG','#FLG01',101.6,139.7,0,'PWR_FLAG',hide=True)
sym('Device','R_Potentiometer','RV1',38.1,172.72,0,'10k lin VOLUME',{'1':VA,'2':'POT_VOL','3':G},'Potentiometer_THT:Potentiometer_Alps_RK09K_Single_Vertical','C209770',rp=(-9,-1.3),vp=(-14,1.3))
C('100nF',66.04,172.72,0,'POT_VOL',G)
sym('Connector_Generic','Conn_01x07','J5',129.54,165.1,0,'OLED Waveshare 2,42',{'1':V,'2':G,'3':'OLED_MOSI','4':'OLED_SCK','5':'OLED_CS','6':'OLED_DC','7':'OLED_RST'},'Connector_PinHeader_2.54mm:PinHeader_1x07_P2.54mm_Vertical','')
C('10uF',147.32,170.18,0,V,G)
# ---------------------------------------------------------------- 3. audio
X0=172.72;frame('3. Audio : IN mono, OUT L et OUT R, mute materiel',X0,12.7,408.94,185.42,'UNMUTE a 0 ou Seed eteinte : les deux sorties recoivent VMID, donc silence. La Seed leve UNMUTE une fois le codec pret.')
AMP=('chaos','TLV9064');SO14='Package_SO:SOIC-14_3.9x8.7mm_P1.27mm'
def amp(u,x,y,wired=(),nets={}): return sym(*AMP,'U5',x,y,0,'TLV9064IDR',nets,SO14,'C388176',unit=u,wired=wired,rp=(0,-6.5),vp=(4,6.5))
def jack(ref,val,x,y,net=None,wired=(),rot=0): return sym('Connector_Generic','Conn_01x02',ref,x,y,rot,val,{'1':net,'2':G},PH,'C131337',wired=wired,rp=(0,-6),vp=(4,8) if not rot else (0,7))
def join(*pts,name=None,pins=()):  # fil dessine + intention declaree
    wire(*pts)
    if name: intent.setdefault(name,set()).update(pins)
y=50.8
j=jack('J1','IN (jack 6,35)',190.5,y,None,('1',),180)
c=C('1uF 50V',223.52,y,90,wired=('1','2'));r=R('100k',243.84,y,90,wired=('1','2'))
wire(j['1'],c['1']);rb=R('47k',208.28,y+3.81,0,None,G,wired=('1',));dot(208.28,y)
wire(c['2'],r['1'])
a=amp(1,276.86,y-2.54,('1','2','3'));wire(r['2'],a['2']);wire(a['3'],(a['3'][0]-5.08,a['3'][1]));label('VMID',a['3'][0]-5.08,a['3'][1],180)
nx=259.08;dot(nx,y);rf=R('47k',276.86,y+12.7,90,wired=('1','2'));cf=C('100pF',276.86,y+25.4,90,wired=('1','2'));ox=292.1
wire((nx,y),(nx,y+25.4),cf['1']);wire((nx,y+12.7),rf['1']);dot(nx,y+12.7);wire(rf['2'],(ox,y+12.7));wire(cf['2'],(ox,y+25.4),(ox,a['1'][1]));dot(ox,y+12.7)
co=C('10uF',309.88,a['1'][1],90,None,'SEED_IN',wired=('1',));wire(a['1'],co['1']);dot(ox,a['1'][1])
rn=lambda k:f'R{cnt["R"]+k}'
# bornes attendues des fils dessines
intent['IN_JACK']={('J1','1'),('C7','1'),('R2','1')};intent['IN_C']={('C7','2'),('R1','1')};intent['IN_NEG']={('R1','2'),('U5','2'),('R3','1'),('C8','1')};intent['IN_OUT']={('U5','1'),('R3','2'),('C8','2'),('C9','1')};intent.setdefault('VMID',set()).add(('U5','3'))
# VMID
r=R('10k',365.76,38.1,0,VA,None,wired=('2',));r2=R('10k',365.76,58.42,0,None,G,wired=('1',));cm=C('47uF',381,58.42,0,None,G,wired=('1',))
a=amp(4,408.94,50.8,('12','13','14'));ym=a['12'][1];wire(r['2'],r2['1']);wire((365.76,ym),(381,ym),a['12']);dot(365.76,ym);dot(381,ym);wire(cm['1'],(381,ym))
wire(a['13'],(a['13'][0],63.5),(421.64,63.5),(421.64,50.8));wire(a['14'],(429.26,50.8));dot(421.64,50.8);label('VMID',429.26,50.8,0)
intent['VREF']={(f'R{cnt["R"]-1}','2'),(f'R{cnt["R"]}','1'),(f'C{cnt["C"]}','1'),('U5','12')};intent['VMID']|={('U5','13'),('U5','14')}
amp(5,474.98,50.8,(),{'4':VA,'11':G});C('100nF',495.3,50.8,0,VA,G)
# sorties
sym('Analog_Switch','CD4053B','U6',243.84,142.24,0,'74HC4053D',{'11':'UNMUTE','10':'UNMUTE','9':G,'6':G,'7':G,'8':G,'16':VA,'12':'VMID','13':'SIG_L','14':'SW_L','2':'VMID','1':'SIG_R','15':'SW_R','5':'VMID','3':'VMID'},'Package_SO:SOIC-16_3.9x9.9mm_P1.27mm','C5647')
C('100nF',297.18,157.48,0,VA,G);R('100k',297.18,129.54,0,'UNMUTE',G)
for k,(s,yy,u,pi,mi,po) in enumerate([('L',101.6,2,'5','6','7'),('R',152.4,3,'10','9','8')]):
    xx=198.12;C('1uF 50V',xx,109.22+k*66.04,90,f'SEED_OUT_{s}',f'SIG_{s}');R('100k',xx+76.2 if 0 else 327.66,109.22+k*48.26,0,f'SIG_{s}','VMID')
    a=amp(u,365.76,yy,(mi,po),{pi:f'SW_{s}'});ya=yy
    r=R('100',393.7,ya,90,wired=('1','2'));wire(a[mi],(a[mi][0],ya+12.7),(381,ya+12.7),(381,ya));wire(a[po],r['1']);dot(381,ya);rA=cnt['R']
    d=sym('Diode','BAT54S',f'D{k+1}',408.94,ya+10.16,180,'BAT54S',{'1':G,'2':VA},'Package_TO_SOT_SMD:SOT-23','C47546',wired=('3',),rp=(0,5),vp=(0,8))
    c=C('10uF',429.26,ya,90,wired=('1','2'));wire(r['2'],c['1']);wire(d['3'],(408.94,ya));dot(408.94,ya)
    r=R('470',459.74,ya,90,wired=('1','2'));wire(c['2'],r['1']);rb=R('100k',477.52,ya+10.16,0,None,G,wired=('1',));j=jack(f'J{k+2}',f'OUT {s} (jack 6,35)',500.38,ya,None,('1',),0)
    wire(r['2'],j['1']);wire((477.52,ya),rb['1']);dot(477.52,ya)
    intent[f'O1{s}']={('U5',mi),('U5',po),(f'R{rA}','1')};intent[f'O2{s}']={(f'R{rA}','2'),(f'D{k+1}','3'),(f'C{cnt["C"]}','1')};intent[f'O3{s}']={(f'C{cnt["C"]}','2'),(f'R{rA+1}','1')};intent[f'O4{s}']={(f'R{rA+1}','2'),(f'R{rA+2}','1'),(f'J{k+2}','1')}
# ---------------------------------------------------------------- 4. encodeurs
Y=203.2;frame('4. Encodeurs (tirage 2,2k sur A et B pour passer 1,5 mA, filtre 10 nF)',12.7,Y,303.53,203.2,'9 x Alps EC11E18244AU, axe plat 6 mm, 20 mm, avec poussoir. Poussoir : anti-rebond dans le firmware.')
ENC=['OSC','FM','NOISE','FEEDBACK','CRUSH','FOLD','TIME','CHAOS','MENU']
bits=[f'{e}_{s}' for e in ENC for s in ('A','B','SW')]
for i,e in enumerate(ENC):
    x=38.1+(i%3)*99.06;y=Y+30.48+(i//3)*58.42
    sym('Device','RotaryEncoder_Switch',f'SW{i+1}',x+5.08,y,0,e,{'A':f'{e}_A','B':f'{e}_B','C':G,'S1':f'{e}_SW','S2':G},'Rotary_Encoder:RotaryEncoder_Alps_EC11E-Switch_Vertical_H20mm','C202365',rp=(0,-9),vp=(0,-6.6))
    for k,s in enumerate(('A','B','SW')): R('10k' if s=='SW' else '2.2k',x+43.18+k*15.24,y-6.35,0,V,f'{e}_{s}')
    for k,s in enumerate(('A','B')): C('10nF',x+43.18+k*15.24,y+20.32,0,f'{e}_{s}',G)
# ---------------------------------------------------------------- 5. registres
X=321.31;frame('5. Lecture des encodeurs : 32 bits en serie',X,Y,132.08,203.2,'5 bits libres = 1 0 1 1 0 : le firmware verifie ainsi la chaine au demarrage.')
bits+=['@1','@0','@1','@1','@0'];chain=[G,'SR_Q1','SR_Q2','SR_Q3','SR_DATA']
Dp=['11','12','13','14','3','4','5','6']
for n in range(4):
    nets={'1':'SR_LOAD','2':'SR_CLK','15':G,'10':chain[n],'9':chain[n+1],'16':V,'8':G}
    for b in range(8): v=bits[n*8+b];nets[Dp[b]]={'@1':V,'@0':G}.get(v,v)
    x=X+38+(n%2)*63.5;x=round(x/1.27)*1.27;y=Y+45.72+(n//2)*76.2
    sym('chaos','74HC165D',f'U{n+1}',x,y,0,'74HC165D',nets,'Package_SO:SOIC-16_3.9x9.9mm_P1.27mm','C5613',rp=(8,-17),vp=(12,19));C('100nF',x+20.32,y+30.48,0,V,G)
xs=round((X+20)/1.27)*1.27;R('100',xs+12.7,Y+182.88,90,'SR_CLK_S','SR_CLK');R('10k',xs+63.5,Y+182.88,0,V,'SR_LOAD')
# ---------------------------------------------------------------- 6. tactile
X=458.47;frame('6. Tactile : 12 zones de la facade',X,Y,123.19,172,'K1 a K14 : contacts a ressort qui touchent le cuivre au dos de la facade.')
T=['FREEZE','RANDOM','MODE']+[f'DESTROY{i}' for i in range(1,10)]
el=['8','9','10','11','12','13','14','15','16','17','18','19'];xs=round((X+38)/1.27)*1.27
sym('Sensor_Touch','MPR121QR2','U7',xs,Y+40.64,0,'MPR121QR2',{'1':'TOUCH_IRQ','2':'I2C_SCL','3':'I2C_SDA','4':G,'5':'T_VREG','6':G,'7':'T_REXT','20':V,**{p:f'EL{i}' for i,p in enumerate(el)}},'Package_DFN_QFN:UQFN-20_3x3mm_P0.4mm','C91322',rp=(9,-22),vp=(17,18))
C('100nF',xs-22.86,Y+76.2,0,'T_VREG',G);R('75k 1%',xs-2.54,Y+76.2,0,'T_REXT',G);C('100nF',xs+17.78,Y+76.2,0,V,G)
for k,n in enumerate(('I2C_SCL','I2C_SDA','TOUCH_IRQ')): R('4.7k' if k<2 else '10k',xs+38.1+k*17.78,Y+40.64,0,V,n)
for i,t in enumerate(T):
    x=xs-12.7+(i%2)*55.88;y=Y+93.98+(i//2)*11.43
    a=R('1k',x,y,90,f'EL{i if i<3 else 14-i}',None,wired=('2',));k=sym('Connector_Generic','Conn_01x01',f'K{i+1}',x+24.13,y,0,t,{},'','',wired=('1',),rp=(6,-1.3),vp=(6,1.3) if len(t)<6 else (8,1.3))
    wire(a['2'],k['1']);label(t,x+6.35,y,0);intent[t]={(f'R{cnt["R"]}','2'),(f'K{i+1}','1')}
for i in range(2): sym('Connector_Generic','Conn_01x01',f'K{13+i}',xs+11.43+i*55.88,Y+161.29,0,'GND facade',{'1':G},'','',rp=(6,-1.3),vp=(9,1.3))
# ---------------------------------------------------------------- 7. switch arriere
items.append(f'(text "Switch arriere : contact ouvert = marche, contact ferme = veille." (at 519 20 0) (effects (font (size 1.7 1.7)) (justify left bottom)) (uuid {uid("t7")}))')
R('10k',530.86,48.26,0,V,'PWR_SW');R('1k',530.86,78.74,0,'SW_J','PWR_SW');C('100nF',551.18,78.74,0,'PWR_SW',G)
sym('Connector_Generic','Conn_01x02','J4',571.5,78.74,0,'SWITCH POWER',{'1':'SW_J','2':G},PH,'C131337',rp=(0,-6),vp=(4,8))
flush();libs='\n'.join(used.values())
open(f'{PRJ}.kicad_sch','w').write(f'''(kicad_sch (version 20230121) (generator eeschema) (uuid {ROOT}) (paper "A2")
(title_block (title "CHAOS SEED V1 - carte principale") (date "2026-12-22") (rev "F") (company "ocTavio"))
(lib_symbols {libs})
{chr(10).join(items)}
(sheet_instances (path "/" (page "1"))))
''')
open('chaos.kicad_sym','w').write('(kicad_symbol_lib (version 20220914) (generator chaos_seed)\n'+'\n'.join(OWN.values())+')\n')
open('sym-lib-table','w').write('(sym_lib_table (lib (name "chaos")(type "KiCad")(uri "${KIPRJMOD}/chaos.kicad_sym")(options "")(descr "Daisy Seed")))\n')
open(f'{PRJ}.kicad_pro','w').write('{"meta":{"filename":"'+PRJ+'.kicad_pro","version":1}}')
bom['A1']=('Barrettes femelles 1x20 pour la Daisy Seed (2 par carte)','PinSocket_1x20_P2.54mm_Vertical','C5224030')
import json,csv;json.dump({k:sorted(map(list,v)) for k,v in intent.items()},open('intent.json','w'))
grp={}
for r_,(v,fp,l) in bom.items(): grp.setdefault((v,fp,l),[]).append(r_)
w=csv.writer(open('chaos-seed-bom.csv','w'));w.writerow(['Comment','Designator','Footprint','LCSC Part #','Qty'])
for (v,fp,l),rs in grp.items(): w.writerow([v,','.join(rs),fp.split(':')[-1],l,len(rs)])
print(len(bom),'pieces',cnt)
