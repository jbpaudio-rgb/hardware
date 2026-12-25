import pcbnew, json, sys
from pcbnew import VECTOR2I, FromMM as mm
F='/usr/share/kicad/footprints/'
G='GND';V='+3V3';VA='+3V3A'
N={}   # ref -> {pad: net}
P=[]   # ref, lib, fp, value, x, y, rot, side, lcsc
def add(ref,lib,fp,val,x,y,rot,side,nets,lcsc=''):
    P.append((ref,lib,fp,val,x,y,rot,side,lcsc)); N[ref]={str(k):v for k,v in nets.items()}
# ---- Seed (sous la carte, USB vers l'arriere)
ENC=['MASS','TENSION','DEPTH','MOTION','DARKNESS','DISSOLVE','NAV']
pinD=lambda d: d+1 if d<15 else d+7
s={}
for e,(a,b) in zip(ENC,[(0,1),(2,3),(4,5),(6,26),(18,19),(20,21),(22,23)]): s[pinD(a)]=e+'_A'; s[pinD(b)]=e+'_B'
for d,n in {7:'OLED_CS',8:'OLED_SCK',9:'OLED_DC',10:'OLED_SDA',24:'OLED_RES',11:'SCL',12:'SDA',14:'MIDI_RX',15:'VOL',16:'JOY_X',17:'JOY_Y',27:'TOUCH_IRQ'}.items(): s[pinD(d)]=n
s.update({16:'AIN',17:'AIN',18:'AOUT_L',19:'AOUT_R',20:G,21:VA,38:V,39:'VIN',40:G})
add('U1','Module','Electrosmith_Daisy_Seed','Daisy Seed',207.62,15.5,0,'B',s)
# ---- encodeurs, volume, boutons : cotes de la facade B (mm, coin haut gauche)
for i,(e,x,y) in enumerate(zip(ENC,[20,46,72,160,186,212,116],[34,34,34,34,34,34,78])):
    add('SW%d'%(i+1),'Rotary_Encoder','RotaryEncoder_Alps_EC11E-Switch_Vertical_H20mm',e,x-7.5,y-2.5,0,'F',{'A':e+'_A','B':e+'_B','C':G,'S1':e+'_SW','S2':G})
add('SW8','Button_Switch_THT','SW_PUSH_6mm_H13mm','SAVE',92-3.25,78-2.25,0,'F',{1:'SAVE',2:G})
add('SW9','Button_Switch_THT','SW_PUSH_6mm_H13mm','MEMORY',140-3.25,78-2.25,0,'F',{1:'MEMORY',2:G})
add('RV1','Potentiometer_THT','Potentiometer_Alpha_RD901F-40-00D_Single_Vertical','10k lin',214-7.5,77-2.5,0,'F',{1:G,2:'VOL',3:VA})
R=lambda ref,val,x,y,a,b,l,rot=0: add(ref,'Resistor_SMD','R_0603_1608Metric',val,x,y,rot,'B',{1:a,2:b},l)
C=lambda ref,val,x,y,a,b,rot=0: add(ref,'Capacitor_SMD','C_0603_1608Metric' if val=='100nF' else 'C_0805_2012Metric',val,x,y,rot,'B',{1:a,2:b},'C14663' if val=='100nF' else 'C15850')
CT=lambda ref,x,y,a: add(ref,'Capacitor_Tantalum_SMD','CP_EIA-3216-18_Kemet-A','10uF tantale',x,y,90,'B',{1:a,2:G},'C7171')   # + sur la pastille 1
# ---- tactile
el={8+i:'E%d'%i for i in range(12)}
add('U2','Package_DFN_QFN','UQFN-20_3x3mm_P0.4mm','MPR121QR2',228,108,0,'B',{1:'TOUCH_IRQ',2:'SCL',3:'SDA',4:G,5:'VREG',6:G,7:'REXT',20:V,**el},'C91322')
for i in range(12): R('R%d'%(i+1),'1k',220.75-i*3,101,'E%d'%i,'T%d'%i,'C21190',90)
add('J3','Connector_JST','JST_XH_B14B-XH-A_1x14_P2.50mm_Vertical','Tactile',244.5,128,0,'B',{**{i+1:'T%d'%i for i in range(12)},13:G,14:G})
R('R13','75k 1%',235,104,'REXT',G,'C23242',90)
C('C1','100nF',228,103,V,G); C('C2','100nF',235,109,'VREG',G,90)
# ---- entrees/sorties
add('U3','Package_SO','SOIC-28W_7.5x17.9mm_P1.27mm','MCP23017-E/SO',204,88,0,'B',{1:'SAVE',2:'MEMORY',3:'JOY_SW',9:V,10:G,12:'SCL',13:'SDA',15:G,16:G,17:G,18:'RST',**{21+i:ENC[i]+'_SW' for i in range(7)}},'C47023')
C('C3','100nF',213,90,V,G,90); R('R14','10k',194.5,99.5,V,'RST','C25804')
R('R15','2.2k',216,99,V,'SCL','C4190',90); R('R16','2.2k',219,99,V,'SDA','C4190',90)
# ---- audio
add('U4','Package_SO','SOIC-8_3.9x4.9mm_P1.27mm','MCP6002T-I/SN',219,68,0,'B',{1:'AIN',2:'INV',3:'VREF',4:G,5:'VDIV',6:'VREF',7:'VREF',8:VA},'C7377')
C('C4','100nF',214,68,VA,G,90); C('C5','10uF',214,74,'VDIV',G); R('R17','10k',218,74,VA,'VDIV','C25804'); R('R18','10k',222,74,'VDIV',G,'C25804')
R('R19','22k',224,68,'INV','AIN','C31850',90); R('R20','47k',227,68,'INV','IN_C','C25819',90); C('C6','10uF',230.5,68,'IN_J','IN_C',90)
R('R21','100',242,68,'AOUT_L','OUT_L','C22775',270); R('R22','100',245,68,'AOUT_R','OUT_R','C22775',270)
R('R23','100k',248,68,'OUT_L',G,'C25803',90); R('R24','100k',251,68,'OUT_R',G,'C25803',90)
add('J5','Connector_JST','JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical','Audio IN',236.5,61,0,'B',{1:'IN_J',2:G})
add('J4','Connector_JST','JST_XH_B3B-XH-A_1x03_P2.50mm_Vertical','Audio OUT',250.5,61,0,'B',{1:'OUT_L',2:G,3:'OUT_R'})
# ---- MIDI
add('U5','Package_DIP','DIP-6_W8.89mm_SMDSocket_LongPads','H11L1SR2M',248.19,30.54,0,'B',{1:'M_A',2:'M_K',4:'MIDI_RX',5:G,6:V},'C20082')
add('D1','Diode_SMD','D_SOD-123','1N4148W',257.5,29.3,90,'B',{1:'M_A',2:'M_K'},'C81598')
R('R25','220',256.5,22,'M_R','M_A','C22962'); R('R26','1k',240,34,V,'MIDI_RX','C21190',90); C('C7','100nF',240,28,V,G,90)
add('J6','Connector_JST','JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical','MIDI IN',250,17,0,'B',{1:'M_R',2:'M_K'})
# ---- ecran, joystick, curseurs, alimentation
add('J1','Connector_JST','JST_XH_B7B-XH-A_1x07_P2.50mm_Vertical','Ecran',105,72.5,90,'B',{1:'OLED_VCC',2:G,3:'OLED_SDA',4:'OLED_SCK',5:'OLED_CS',6:'OLED_DC',7:'OLED_RES'})
add('J2','Connector_JST','JST_XH_B5B-XH-A_1x05_P2.50mm_Vertical','Joystick',72,107,90,'B',{1:G,2:VA,3:'JOY_X',4:'JOY_Y',5:'JOY_SW'})
C('C8','100nF',186.5,55,'VOL',G,90); C('C9','100nF',183.5,55,'JOY_X',G,90); C('C10','100nF',180.5,55,'JOY_Y',G,90)
C('C11','10uF',186.5,22,V,G,90); C('C12','10uF',198,69,VA,G)
CT('C13',99,73,'OLED_VCC'); C('C14','100nF',99,78,'OLED_VCC',G,90)
R('R27','10k',200,99.5,V,'TOUCH_IRQ','C25804'); R('R28','100k',233.5,68,'IN_J',G,'C25803',90)
# ---- alimentation arriere : 5 V -> switch -> VIN du Seed
add('J7','Connector_JST','JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical','5V IN',163,17,0,'B',{1:'5V_IN',2:G})
add('J8','Connector_JST','JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical','Switch',174,17,0,'B',{1:'5V_IN',2:'VIN'})
C('C15','10uF',181.5,17,'VIN',G,90)
# ---- 3,3 V reserve a l'ecran, a partir du 5 V (le Seed ne porte plus ses 196 mA)
add('U6','Package_TO_SOT_SMD','SOT-223-3_TabPin2','AMS1117-3.3',136,96,0,'B',{1:G,2:'LDO_OUT',3:'VIN'},'C6186')
C('C16','10uF',144,96,'VIN',G,90); CT('C17',127.8,97,'LDO_OUT')
R('R29','0',124.5,97,'LDO_OUT','OLED_VCC','C21189',90)
R('R30','0 (vide)',124.5,91,V,'OLED_VCC','',90)      # secours : ecran sur le 3,3 V du Seed, si R29 est retiree
# ---- points de test
TP=[('VIN','5V'),(V,'3V3'),(VA,'3V3A'),('OLED_VCC','ECRAN'),(G,'GND'),('VREF','VREF'),('AIN','AIN'),('MIDI_RX','MIDI'),('SDA','SDA'),('SCL','SCL')]
TPX=[(75+6.5*(i%5),101+7*(i//5)) for i in range(10)]; TPX[5]=(179,47); TPX[6]=(200,57.5);   # VREF et AIN restent pres de l'ampli
for i,(n,l) in enumerate(TP): add('TP%d'%(i+1),'TestPoint','TestPoint_Pad_D1.5mm',l,*TPX[i],0,'B',{1:n})
POS={'U1': (152, 64, 90), 'U2': (204.4, 91, None), 'J3': (220.5, 110, None), 'R13': (211, 86, None), 'C1': (204, 85, None), 'C2': (211, 91, None), 'U3': (74, 80, None), 'C3': (83, 82, None), 'R14': (74, 93, None), 'R15': (80, 93, None), 'R16': (83, 93, None), 'U4': (190, 48, None), 'C4': (185, 48, None), 'C5': (185, 54, None), 'R17': (189, 54, None), 'R18': (193, 54, None), 'R19': (195, 48, None), 'R20': (198, 48, None), 'C6': (201.5, 48, None), 'R28': (204.5, 48, None), 'R21': (208, 57, None), 'R22': (211, 57, None), 'R23': (214, 57, None), 'R24': (217, 57, None), 'J5': (212, 47, None), 'J4': (223, 47, None), 'U5': (172.19, 20, None), 'D1': (181.5, 18.8, None), 'R25': (180.5, 11.8, None), 'R26': (164, 23.5, None), 'C7': (164, 17.5, None), 'J6': (190, 14, None), 'J1': (123.5, 64, 0), 'C13': (130, 64, None), 'C14': (133.5, 64, None), 'J2': (66, 93, None), 'C8': (197.5, 84, None), 'C9': (194.5, 84, None), 'C10': (191.5, 84, None), 'C12': (188, 84, None), 'C11': (156, 84, None), 'C15': (152, 84, None), 'R27': (160, 84, None), 'J7': (216, 14, None), 'J8': (203, 14, None)}
P=[(a,b,c,d,*(POS[a][:2] if a in POS else (x,y)),(POS[a][2] if a in POS and POS[a][2] is not None else ro),s,l) for a,b,c,d,x,y,ro,s,l in P]
if __name__=='__main__':
    b=pcbnew.BOARD(); ds=b.GetDesignSettings()
    ds.m_TrackMinWidth=mm(.15); ds.m_ViasMinSize=mm(.5); ds.m_CopperEdgeClearance=mm(.3)
    nc=ds.m_NetSettings.m_DefaultNetClass; nc.SetClearance(mm(.18)); nc.SetTrackWidth(mm(.22)); nc.SetViaDiameter(mm(.6)); nc.SetViaDrill(mm(.3))
    nets={}
    for d in N.values():
        for n in d.values():
            if n not in nets: nets[n]=pcbnew.NETINFO_ITEM(b,n); b.Add(nets[n])
    for ref,lib,fp,val,x,y,rot,side,l in P:
        f=pcbnew.FootprintLoad(F+lib+'.pretty',fp); f.SetFPID(pcbnew.LIB_ID(lib,fp)); f.SetReference(ref); f.SetValue(val); b.Add(f)
        f.SetPosition(VECTOR2I(mm(x),mm(y)))
        if side=='B': f.Flip(f.GetPosition(),True)
        f.SetOrientationDegrees(rot+(180 if side=='B' else 0))
        names={p.GetNumber() for p in f.Pads()}
        for k in N[ref]: assert k in names,(ref,k)
        for p in f.Pads():
            n=N[ref].get(p.GetNumber())
            if n: p.SetNet(nets[n])
        if l: f.SetProperty('LCSC',l)
    for p in b.GetPads():
        x,y=p.GetPosition().x/1e6,p.GetPosition().y/1e6
        assert 6<x<226 and 10<y<115 and not(x<63 and y>51) and not(82<x<150 and 14.5<y<59.5),(p.GetParent().GetReference(),p.GetNumber(),x,y)
    def seg(x1,y1,x2,y2,ly=pcbnew.Edge_Cuts):
        g=pcbnew.PCB_SHAPE(b); g.SetShape(pcbnew.SHAPE_T_SEGMENT); g.SetStart(VECTOR2I(mm(x1),mm(y1))); g.SetEnd(VECTOR2I(mm(x2),mm(y2))); g.SetLayer(ly); g.SetWidth(mm(.1)); b.Add(g)
    def poly(q): [seg(*q[i],*q[(i+1)%len(q)]) for i in range(len(q))]
    OUT=[(12,9),(220,9),(220,12),(227,12),(227,116),(62,116),(62,52),(5,52),(5,12),(12,12)]; poly(OUT)
    poly([(83,15.5),(149,15.5),(149,58.5),(83,58.5)])
    for i,(x,y) in enumerate([(10.5,16.5),(222.5,22.5),(180,111),(67,111),(10.5,47),(116,108)]):
        f=pcbnew.FootprintLoad(F+'MountingHole.pretty','MountingHole_3.2mm_M3'); f.SetReference('H%d'%(i+1)); f.SetPosition(VECTOR2I(mm(x),mm(y))); b.Add(f); f.Reference().SetVisible(False)
    for ly in (pcbnew.F_Cu,pcbnew.B_Cu):
        z=pcbnew.ZONE(b); z.SetLayer(ly); z.SetNet(nets[G]); o=z.Outline(); o.NewOutline(); [o.Append(mm(x),mm(y)) for x,y in OUT]
        z.SetLocalClearance(mm(.25)); z.SetMinThickness(mm(.2)); z.SetThermalReliefGap(mm(.3)); z.SetThermalReliefSpokeWidth(mm(.4)); b.Add(z)
    t=pcbnew.PCB_TEXT(b); t.SetText('NOCTURNE  carte principale v0.6'); t.SetPosition(VECTOR2I(mm(148),mm(106))); t.SetLayer(pcbnew.B_SilkS); t.SetMirrored(True); t.SetTextSize(VECTOR2I(mm(1.5),mm(1.5))); b.Add(t)
    def silk(s,x,y,z=1.2):
        t=pcbnew.PCB_TEXT(b); t.SetText(s); t.SetPosition(VECTOR2I(mm(x),mm(y))); t.SetLayer(pcbnew.B_SilkS); t.SetMirrored(True); t.SetTextSize(VECTOR2I(mm(z),mm(z))); t.SetTextThickness(mm(.18)); b.Add(t)
    for i,(n,l) in enumerate(TP): silk(l,TPX[i][0],TPX[i][1]+2)
    for f in b.GetFootprints():
        if f.GetReference()[:2]=='TP': f.Reference().SetVisible(False); f.Value().SetVisible(False)
    b.Save('nocturne.kicad_pcb'); print(len(P),'pieces',len(nets),'nets', pcbnew.ExportSpecctraDSN(b,'nocturne.dsn'))
