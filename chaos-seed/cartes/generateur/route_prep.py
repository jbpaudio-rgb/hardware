import pcbnew,re,json,math
from pcbnew import FromMM as mm
b=pcbnew.LoadBoard('chaos-seed-main.kicad_pcb');ds=b.GetDesignSettings();ns=ds.m_NetSettings
d=ns.m_DefaultNetClass;d.SetClearance(mm(.16));d.SetTrackWidth(mm(.22));d.SetViaDiameter(mm(.6));d.SetViaDrill(mm(.3))
ds.m_CopperEdgeClearance=mm(.4);ds.m_MinClearance=mm(.15);ds.m_TrackMinWidth=mm(.15);ds.m_ViasMinSize=mm(.5);ds.m_MinThroughDrill=mm(.3)
KO=[[(.6,16.55),(19.05,16.55),(19.05,36.95),(.6,36.95)]]+[[(x+3.6*math.cos(k*math.pi/8),y+3.6*math.sin(k*math.pi/8)) for k in range(16)] for x,y in json.load(open('facade.json'))['col']]
for Q in KO:
  z=pcbnew.ZONE(b);z.SetIsRuleArea(True);z.SetDoNotAllowTracks(True);z.SetDoNotAllowVias(True);z.SetDoNotAllowCopperPour(True);z.SetDoNotAllowPads(False);z.SetDoNotAllowFootprints(False)
  ls=pcbnew.LSET();ls.AddLayer(pcbnew.F_Cu);ls.AddLayer(pcbnew.B_Cu);z.SetLayerSet(ls);o=z.Outline();o.NewOutline()
  for x,y in Q: o.Append(mm(x),mm(y))
  b.Add(z)
# broche d'adresse (4) de la MPR121 : masse par un via sous la puce
N=b.FindNet('GND');p=next(p for p in b.FindFootprintByReference('U7').Pads() if p.GetNumber()=='4').GetPosition()
q=pcbnew.PCB_TRACK(b);q.SetStart(p);q.SetEnd(pcbnew.VECTOR2I(mm(95),p.y));q.SetWidth(mm(.2));q.SetLayer(pcbnew.F_Cu);q.SetNet(N);b.Add(q)
q=pcbnew.PCB_VIA(b);q.SetPosition(pcbnew.VECTOR2I(mm(95),p.y));q.SetWidth(mm(.6));q.SetDrill(mm(.3));q.SetNet(N);b.Add(q)
pcbnew.SaveBoard('route.kicad_pcb',b);print(pcbnew.ExportSpecctraDSN(b,'main0.dsn'))
s=open('main0.dsn').read()
i=s.index('(class ');print(s[i:i+200].replace('\n',' '));print(re.findall(r'\(rule.*?\)\s*\)',s,re.S)[:2])
# classe alim plus large
P=['GND','+3.3V','+3.3VA'];j=s.index('(class ');k=j;dp=0
for k in range(j,len(s)):
    dp+=(s[k]=='(')-(s[k]==')')
    if dp==0: break
c=s[j:k+1];c2=c
for p in P: c2=re.sub(r'(?<=\s)"?'+re.escape(p)+r'"?(?=\s)','',c2,1)
cir=re.search(r'\(circuit.*?\)\s*\)',c,re.S)[0]
pw='(class alim '+' '.join(P)+' '+cir+' (rule (width 350) (clearance 160)))'
open('main.dsn','w').write(s[:j]+c2+'\n    '+pw+s[k+1:])
