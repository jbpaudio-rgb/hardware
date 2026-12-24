import pcbnew,csv,subprocess,os,collections,shutil
from board import P
f='Nocturne carte v0.5.kicad_pcb'; b=pcbnew.LoadBoard(f)
for p in b.GetFootprints():
    r=p.GetReference()
    if r.startswith('J'): p.Value().SetLayer(pcbnew.B_SilkS); p.Value().SetVisible(True); p.Value().SetMirrored(True)
    if r=='U1': p.Reference().SetPosition(pcbnew.VECTOR2I(pcbnew.FromMM(200),pcbnew.FromMM(40)))
b.Save(f)
D='Nocturne carte v0.5'; shutil.rmtree(D,ignore_errors=True); os.makedirs(D+'/gerbers')
subprocess.run(['kicad-cli','pcb','export','gerbers','-l','F.Cu,B.Cu,F.Mask,B.Mask,F.Paste,B.Paste,F.SilkS,B.SilkS,Edge.Cuts','-o',D+'/gerbers/',f],check=True,capture_output=True)
subprocess.run(['kicad-cli','pcb','export','drill','-o',D+'/gerbers/',f],check=True,capture_output=True)
shutil.make_archive(D+'/Nocturne gerbers v0.5','zip',D+'/gerbers'); shutil.rmtree(D+'/gerbers')
g=collections.OrderedDict()
for r,l,fp,v,x,y,rot,s,c in P:
    if c: g.setdefault((v,fp,c),[]).append(r)
w=csv.writer(open(D+'/Nocturne BOM JLCPCB.csv','w',newline='')); w.writerow(['Comment','Designator','Footprint','LCSC Part #']); [w.writerow([v,','.join(rs),fp,c]) for (v,fp,c),rs in g.items()]
cf=open(D+'/Nocturne CPL JLCPCB.csv','w',newline=''); w=csv.writer(cf); w.writerow(['Designator','Mid X','Mid Y','Layer','Rotation']); smd={r for rs in g.values() for r in rs}
for p in b.GetFootprints():
    if p.GetReference() in smd: q=p.GetPosition(); w.writerow([p.GetReference(),'%.3fmm'%(q.x/1e6),'%.3fmm'%(-q.y/1e6),'Bottom','%g'%(p.GetOrientationDegrees()%360)])
cf.close()
for e in('.kicad_pcb','.kicad_sch','.kicad_pro'):
    if os.path.exists('Nocturne carte v0.5'+e): shutil.copy('Nocturne carte v0.5'+e,D)
shutil.copy('Nocturne schema v0.5.pdf',D); shutil.make_archive(D,'zip','.',D); print(len(smd),'CMS',len(g),'types',os.listdir(D))
