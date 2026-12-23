from kisch import *
R6='Resistor_SMD:R_0603_1608Metric';C6='Capacitor_SMD:C_0603_1608Metric';C8='Capacitor_SMD:C_0805_2012Metric'
RL={'10k':'C25804','1k':'C21190','100R':'C22775','47k':'C25819','100k':'C25803','75k 1%':'C23242','2k2':'C4190','1M':'C22935','220R':'C22962','470R':'C23179'}
CL={'100nF':'C14663','1uF':'C15849','10uF':'C15850','22pF':'C1653'}
JST='Connector_JST:JST_PH_B2B-PH-K_1x02_P2.00mm_Vertical';QW='Connector_JST:JST_SH_SM04B-SRSS-TB_1x04-1MP_P1.00mm_Horizontal'
class S(Sch):
    r=c=0
    def R(s,v,x,y,a,b,rot=0,w=0):
        s.r+=1;z=dict(tr=(2.2,-1),tv=(2.2,1.5),j='left') if rot==0 else dict(tr=(0,-4),tv=(0,-2));k=dict(wired={'1':a,'2':b}) if w else {}
        return s.place('Device','R',f'R{s.r}',v,x,y,{'1':a,'2':b},rot=rot,fp=R6,lcsc=RL[v],desc='Résistance 0603',**z,**k)
    def C(s,v,x,y,a,b,rot=0,w=0):
        s.c+=1;z=dict(tr=(2.8,-1),tv=(2.8,1.5),j='left') if rot==0 else dict(tr=(0,-5.2),tv=(0,-3.2));k=dict(wired={'1':a,'2':b}) if w else {}
        return s.place('Device','C',f'C{s.c}',v,x,y,{'1':a,'2':b},rot=rot,fp=C8 if v=='10uF' else C6,lcsc=CL[v],desc='Condensateur',**z,**k)
    def flag(s,n,x,y):
        x,y=g(x),g(y);s.power('FLAG',x,y);s.wire((x,y),(x,y+2.54));s.power(n,x,y+2.54) if n=='GND' else (s.wire((x,y+2.54),(x+5.08,y+2.54)),s.power(n,x+5.08,y+2.54))

# ================= CARTE PRINCIPALE =================
m=S('miettes-principale','MIETTES - carte principale','A1')
m.text('MIETTES - carte principale',20,20,6,1);m.text('Daisy Seed3 enfichée. Aucune LED, aucune CV. Une étiquette du même nom = un fil.',20,28,2.5)
NC=None
D={1:('D0','EXT_D0'),2:('D1','EXT_D1'),3:('D2','ENC_CLK'),4:('D3','ENC_LATCH'),5:('D4','ENC_DATA'),6:('D5','OLED_RST'),7:('D6','POWER_SW'),8:('D7','OLED_CS'),9:('D8','OLED_CLK'),10:('D9','OLED_DC'),11:('D10','OLED_DIN'),12:('D11 / SCL','I2C_SCL'),13:('D12 / SDA','I2C_SDA'),14:('D13 / TX','EXT_TX'),15:('D14 / RX','MIDI_RX'),16:('AUDIO IN L','AUDIO_IN_L'),17:('AUDIO IN R','AUDIO_IN_R'),18:('AUDIO OUT L','AUDIO_OUT_L'),19:('AUDIO OUT R','AUDIO_OUT_R'),20:('AGND','GND'),21:('3V3 ANALOG','+3V3A'),22:('D15 / A0','VOLUME'),38:('3V3 DIGITAL','+3V3'),39:('VIN',NC),40:('DGND','GND')}
for i in range(23,38):D[i]=(f'D{i-7}'+(f' / A{i-22}' if i<33 else ''),NC)
D[23]=('D16 / A1','EXT_D16')
ty=lambda i:'power_out' if i in(21,38) else 'power_in' if i in(20,39,40) else 'bidirectional'
dz=custom('Daisy_Seed3',[(i,D[i][0],ty(i)) for i in range(1,21)],[(i,D[i][0],ty(i)) for i in range(40,20,-1)],45.72,5.08)
m.frame('1. Daisy Seed3 65 MB, sur deux barrettes 1x20',15,35,140,140)
m.place('Miettes','Daisy_Seed3','A1','Daisy Seed3 65 MB',85,105,{str(i):D[i][1] for i in D},symb=dz,fp='Miettes:Daisy_Seed3',tr=(0,-56),tv=(0,57),desc='Daisy Seed3, déjà achetée',stub=5.08)
m.text('USB-C de la Daisy = alimentation et mise à jour. VIN reste libre.',20,171,2)
# entrees
def entree(ch,x0,y,jn,un):
    x0,y=g(x0),g(y);X=lambda k:g(x0+k);N=f'IN_{ch}'
    m.place('Connector','Conn_01x02_Pin',jn,f'Jack IN {ch}',x0,y,{'2':'GND'},wired={'1':N+'_JACK'},fp=JST,lcsc='C131337',tr=(0,-5.5),tv=(0,-3.2),desc='Connecteur JST PH 2 broches')
    m.wire((X(5.08),y),(X(24.13),y));m.wire((X(31.75),y),(X(35.56),y));m.wire((X(43.18),y),(X(76.2),y))
    m.R('1M',X(17.78),y+3.81,N+'_JACK','GND',w=1);m.power('GND',X(17.78),g(y+7.62));m.dot(X(17.78),y)
    m.C('1uF',X(27.94),y,N+'_JACK',N+'_AC',rot=90,w=1)
    m.R('100k',X(39.37),y,N+'_AC',N+'_DIV',rot=90,w=1)
    m.C('22pF',X(48.26),y+3.81,N+'_DIV','GND',w=1);m.power('GND',X(48.26),g(y+7.62));m.dot(X(48.26),y)
    m.R('47k',X(60.96),y+3.81,N+'_DIV','VREF_'+ch,w=1);m.dot(X(60.96),y);m.wire((X(60.96),g(y+7.62)),(X(60.96),g(y+11.43)));m.label('VREF_'+ch,X(60.96),g(y+11.43),(0,1))
    p={1:('3','2','1'),2:('5','6','7')}[un]
    m.place('Amplifier_Operational','TLV9062','U5','TLV9062IDR',X(83.82),y+2.54,{},unit=un,wired={p[0]:N+'_DIV',p[1]:N+'_BUF',p[2]:N+'_BUF'},fp='Package_SO:SOIC-8_3.9x4.9mm_P1.27mm',lcsc='C398355',tr=(2,-6.5),tv=(5,-4.3),desc='Ampli op double, rail à rail')
    m.wire((X(91.44),y+2.54),(X(91.44),y+11.43),(X(72.39),y+11.43),(X(72.39),y+5.08),(X(76.2),y+5.08));m.wire((X(91.44),y+2.54),(X(95.25),y+2.54));m.dot(X(91.44),y+2.54)
    m.R('100R',X(99.06),y+2.54,N+'_BUF','AUDIO_IN_'+ch,rot=90,w=1);m.wire((X(102.87),y+2.54),(X(105.41),y+2.54));m.label('AUDIO_IN_'+ch,X(105.41),y+2.54,(1,0))
m.frame('2. Entrées audio IN L et IN R',165,35,250,140)
entree('L',182,62,'J1',1);entree('R',182,97,'J2',2)
m.text('Chaque entrée : 100k / 47k divise par 3, donc accepte environ 10 V crête à crête avant de saturer.\\nImpédance vue par l\'instrument : environ 130k. Le suiveur TLV9062 attaque ensuite la Daisy.\\nIN L et IN R sont deux jacks mono 6,35 mm.',172,168,2.2)
for i,ch in enumerate('LR'):
    x=325+i*38;m.R('10k',x,60,'+3V3A','VREF_'+ch);m.R('10k',x,92,'VREF_'+ch,'GND');m.C('10uF',x+15,92,'VREF_'+ch,'GND')
m.text('Point milieu 1,65 V, un par canal',318,46,2)
m.place('Amplifier_Operational','TLV9062','U5','TLV9062IDR',335,125,{'8':'+3V3A','4':'GND'},unit=3,fp='Package_SO:SOIC-8_3.9x4.9mm_P1.27mm',lcsc='C398355',tr=(6,-1),tv=(10,1.5));m.C('100nF',360,125,'+3V3A','GND')
# sorties
m.frame('3. Sorties audio OUT L et OUT R',425,35,155,65)
for i,ch in enumerate('LR'):
    x=g(450+i*72);y=g(62)
    m.R('100R',x,y,'AUDIO_OUT_'+ch,f'OUT_{ch}',rot=90,w=1);m.wire((x-3.81,y),(x-6.35,y));m.label('AUDIO_OUT_'+ch,x-6.35,y,(-1,0))
    m.wire((x+3.81,y),(x+26.67,y));m.R('47k',x+10.16,y+3.81,f'OUT_{ch}','GND',w=1);m.dot(x+10.16,y);m.power('GND',x+10.16,g(y+7.62))
    m.place('Connector_Generic','Conn_01x02',f'J{3+i}',f'Jack OUT {ch}',x+31.75,y,{'2':'GND'},wired={'1':f'OUT_{ch}'},fp=JST,lcsc='C131337',tr=(2,-5.5),tv=(2,-3.2),desc='Connecteur JST PH 2 broches')
m.text('Les sorties de la Daisy sont déjà couplées par condensateur.',432,94,2)
# volume, power
m.frame('4. VOLUME et POWER',425,110,155,65)
m.place('Device','R_Potentiometer','RV1','VOLUME 10k lin.',450,140,{'1':'+3V3A','2':'VOLUME','3':'GND'},fp='Potentiometer_THT:Potentiometer_Alps_RK09K_Single_Vertical',lcsc='C209770',tr=(-14,-1),tv=(-14,1.5),desc='Alps RK09K1130A6S, axe plat')
m.C('100nF',478,140,'VOLUME','GND')
m.place('Connector','Conn_01x02_Pin','J5','Switch POWER',492,140,{'1':'POWER_JACK','2':'GND'},fp=JST,lcsc='C131337',tr=(0,-5.5),tv=(0,-3.2),desc='Connecteur JST PH 2 broches')
m.R('1k',537,140,'POWER_JACK','POWER_SW',rot=90);m.R('10k',560,125,'+3V3','POWER_SW');m.C('100nF',573,150,'POWER_SW','GND')
m.text('Switch fermée = veille (son et écran coupés par le firmware). Le courant USB n\'est pas coupé.',432,170,1.9)
# ecran, facade, extension
m.frame('5. Écran, façade tactile, extension',15,185,200,85)
m.place('Connector_Generic','Conn_01x07','J6','Écran OLED 2,42 po',65,217,dict(zip('1234567',['+3V3','GND','OLED_DIN','OLED_CLK','OLED_CS','OLED_DC','OLED_RST'])),fp='Connector_PinHeader_2.54mm:PinHeader_1x07_P2.54mm_Horizontal',tr=(2,-12.5),tv=(10,-10.3),desc='Barrette mâle 1x7 coudée, à souder soi-même')
m.C('10uF',90,217,'+3V3','GND');m.C('100nF',105,217,'+3V3','GND')
m.place('Connector_Generic','Conn_01x04','J7','Façade (câble Qwiic)',140,217,{'1':'GND','2':'+3V3','3':'I2C_SDA','4':'I2C_SCL','MP':'GND'} if 0 else {'1':'GND','2':'+3V3','3':'I2C_SDA','4':'I2C_SCL'},fp=QW,lcsc='C160404',tr=(2,-7.5),tv=(10,-5.3),desc='Connecteur JST SH 4 broches (Qwiic)')
m.R('2k2',165,217,'+3V3','I2C_SDA');m.R('2k2',185,217,'+3V3','I2C_SCL')
m.place('Connector_Generic','Conn_01x06','J8','Extension',65,250,dict(zip('123456',['+3V3','GND','EXT_TX','EXT_D16','EXT_D0','EXT_D1'])),fp='Connector_PinHeader_2.54mm:PinHeader_1x06_P2.54mm_Vertical',tr=(2,-10),tv=(12,-7.8),desc='Trous vides, rien à acheter',bom=0)
m.text('J8 : seulement des trous. Rien à souder, sauf pour un ajout un jour (TX donne un MIDI OUT).',90,262,2)
m.flag('GND',150,245);m.C('10uF',185,247,'+3V3A','GND')
# registres
NAMES=[f'E{i}' for i in range(1,9)]+['MENU'];sig=[f'{n}_{k}' for n in NAMES for k in('A','B','SW')]+['GND']*5
m.frame('6. Lecture des 9 encodeurs : 27 contacts sur 3 fils de la Daisy',225,185,355,85)
T='11 12 13 14 3 4 5 6'.split()  # D0..D7
for i in range(4):
    x=265+i*84;n={p:sig[i*8+k] for k,p in enumerate(T)}
    n|={'1':'ENC_LATCH','2':'ENC_CLK','15':'GND','10':'GND' if i==3 else f'CHAINE_{i+1}','9':'ENC_DATA' if i==0 else f'CHAINE_{i}','7':NC,'16':'+3V3','8':'GND'}
    m.place('74xx','74HC165',f'U{i+1}','74HC165D',x,228,n,fp='Package_SO:SOIC-16_3.9x9.9mm_P1.27mm',lcsc='C5613',tr=(-9,-22),tv=(-9,-19.8),desc='Registre 8 entrées')
    m.C('100nF',x+36,250,'+3V3','GND')
# encodeurs
m.frame('7. Les 9 encodeurs EC11 avec bouton',15,280,565,100)
for i,n in enumerate(NAMES):
    x=50+i*61.5
    m.place('Device','RotaryEncoder_Switch',f'SW{i+1}',n,x,355,{'A':n+'_A','B':n+'_B','C':'GND','S1':n+'_SW','S2':'GND'},fp='Rotary_Encoder:RotaryEncoder_Alps_EC11E-Switch_Vertical_H20mm',lcsc='C202365',tr=(0,-8.5),tv=(0,8),desc='Alps EC11E18244AU')
    for k,q in enumerate(('A','B','SW')):m.R('10k',x-18+k*16,310,'+3V3',f'{n}_{q}')
# midi in : toujours a la fin, pour ne pas changer les numeros des autres pieces
m.frame('8. MIDI IN 3,5 mm (TRS type A), isolé',595,35,230,110)
m.place('Connector','Conn_01x02_Pin','J9','Jack MIDI IN',620,75,{'1':'MIDI_BAGUE','2':'MIDI_POINTE'},fp=JST,lcsc='C131337',tr=(0,-5.5),tv=(0,-3.2),desc='Connecteur JST PH 2 broches')
m.R('220R',662,75,'MIDI_BAGUE','MIDI_A',rot=90)
m.place('Diode','1N4148W','D1','1N4148W',690,90,{'1':'MIDI_A','2':'MIDI_POINTE'},rot=270,fp='Diode_SMD:D_SOD-123',lcsc='C81598',tr=(3,-1),tv=(3,1.5),j='left',desc='Diode de protection')
m.place('Isolator','H11L1','U6','H11L1SR2M',735,90,{'1':'MIDI_A','2':'MIDI_POINTE','3':NC,'4':'MIDI_RX','5':'GND','6':'+3V3'},fp='Package_DIP:SMDIP-6_W9.53mm',lcsc='C20082',tr=(0,-10),tv=(0,-7.8),desc='Optocoupleur MIDI')
m.R('470R',775,75,'+3V3','MIDI_RX');m.C('100nF',800,75,'+3V3','GND')
m.text('Le courant MIDI allume l\'optocoupleur : aucun fil commun avec l\'autre machine, donc pas de ronflement dans l\'audio.\\nPointe et bague seulement. Le corps du jack reste libre, comme le veut la norme pour une entrée.',602,138,2.2)
m.save('0.4')

# ================= FACADE =================
f=S('miettes-facade','MIETTES - facade tactile','A2');f.r=100;f.c=100
f.text('MIETTES - façade tactile',20,20,6,1);f.text('Les 27 zones sont du cuivre sous le vernis, devant. Les trois puces sont soudées derrière. 4 fils vers la carte principale.',20,28,2.5)
RING=[f'ANNEAU_{i}' for i in range(1,13)];PERF='REC PLAY FREEZE STUTTER SCATTER MUTATE SNAP UNDO'.split();BL='TAPE GRAIN RESON BREAK SPACE MOD MORPH'.split()
EL=['8','9']+[str(k) for k in range(10,20)]
k=0
for i,(t,L,ad,ti) in enumerate([('Anneau, 12 zones',RING,'GND','adresse 0x5A'),('Touches rondes',PERF,'+3V3','adresse 0x5B'),('Blocs, MOD et MORPH',BL,'I2C_SDA','adresse 0x5C')]):
    x0=15+i*189;f.frame(f'{i+1}. {t} ({ti})',x0,35,184,260);x=x0+45;y=105
    n={'1':NC,'2':'I2C_SCL','3':'I2C_SDA','4':ad,'5':f'VREG_{i+1}','7':f'REXT_{i+1}','6':'GND','20':'+3V3'}
    for j,p in enumerate(EL):n[p]=(L[j]+'_R') if j<len(L) else NC
    f.place('Sensor_Touch','MPR121QR2',f'U{11+i}','MPR121QR2',x,y,n,fp='Package_DFN_QFN:UQFN-20_3x3mm_P0.4mm',lcsc='C91322',tr=(-9,-20),tv=(-9,-17.8),desc='Capteur tactile 12 zones')
    f.C('100nF',x-22,150,f'VREG_{i+1}','GND');f.R('75k 1%',x-2,150,f'REXT_{i+1}','GND');f.C('100nF',x+18,150,'+3V3','GND')
    for j,nm in enumerate(L):
        k+=1;yy=60+j*18;xx=x0+105
        f.R('1k',xx,yy,nm+'_R',nm,rot=90)
        f.place('Connector','TestPoint',f'TP{k}',nm.replace('_',' '),xx+45,yy,{'1':nm},fp=f'Miettes:Zone_{nm}',tr=(10,-1),tv=(10,1.4),j='left',bom=0,stub=5.08,rot=270)
f.frame('4. Câble vers la carte principale',15,305,184,75)
f.place('Connector_Generic','Conn_01x04','J11','Vers la carte principale',65,345,{'1':'GND','2':'+3V3','3':'I2C_SDA','4':'I2C_SCL'},fp=QW,lcsc='C160404',tr=(2,-7.5),tv=(12,-5.3),desc='Connecteur JST SH 4 broches (Qwiic)')
f.C('10uF',100,345,'+3V3','GND');f.flag('GND',130,345);f.flag('+3V3',160,345)
f.text('Les résistances 1k protègent les puces contre l\'électricité statique du doigt.\\nL\'anneau donne 12 valeurs graduées : le firmware calcule la position entre deux zones.',210,330,2.5)
f.save('0.2')
import json
json.dump({s.p:{'frames':s.F,'exp':[[*a,b] for a,b in s.exp.items()],'bom':s.bom} for s in(m,f)},open('attendu.json','w'))
print(len(m.exp),len(f.exp))
