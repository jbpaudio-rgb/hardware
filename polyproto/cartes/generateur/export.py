import pcbnew, json, csv, subprocess, os, collections, sys, zipfile, glob
os.chdir('/home/claude/pcb/out')
for name in ['main','facade']:
    b=pcbnew.LoadBoard(f'polyproto-{name}.kicad_pcb')
    pcbnew.WriteDRCReport(b, f'{name}-drc.txt', pcbnew.EDA_UNITS_MILLIMETRES, True)
    d=f'gerbers-{name}'; subprocess.run(f'rm -rf {d}; mkdir {d}',shell=True)
    lay='F.Cu,B.Cu,F.Mask,B.Mask,F.Silkscreen,B.Silkscreen,Edge.Cuts,F.Paste'
    subprocess.run(['kicad-cli','pcb','export','gerbers','-o',d+'/','-l',lay,'--subtract-soldermask',f'polyproto-{name}.kicad_pcb'],check=True,capture_output=True)
    subprocess.run(['kicad-cli','pcb','export','drill','-o',d+'/','--excellon-separate-th','--generate-map','--map-format','gerberx2',f'polyproto-{name}.kicad_pcb'],check=True,capture_output=True)
    # contour : le rectangle extérieur en premier dans le fichier, avant les trous
    import re
    ef=glob.glob(d+'/*Edge_Cuts*')[0]; t=open(ef).read()
    head,body=t.split('D10*\n',1); body=body.replace('M02*\n','')
    blocks=re.split(r'(?m)^(?=X-?\d+Y-?\d+D02\*)',body); pre=blocks[0]; blocks=blocks[1:]
    def outer(k):
        pts=[(int(x),int(y)) for x,y in re.findall(r'X(-?\d+)Y(-?\d+)',k)]
        return all(x in (20000000,224000000) for x,y in pts) or all(y in (-20000000,-167600000) for x,y in pts)
    blocks.sort(key=lambda k: not outer(k))
    open(ef,'w').write(head+'D10*\n'+pre+''.join(blocks)+'M02*\n')
    z=f'polyproto-{name}-gerbers-jlcpcb.zip'
    with zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED) as Z:
        for f in sorted(glob.glob(d+'/*')):
            if 'map' in f: continue
            Z.write(f, os.path.basename(f))
parts=json.load(open('parts.json'))
g=collections.OrderedDict()
for p in parts:
    if not p.get('lcsc'): continue
    k=(p['value'],p['fp'].split(':')[-1],p['lcsc']); g.setdefault(k,[]).append(p['ref'])
with open('jlcpcb-bom-main.csv','w',newline='') as f:
    w=csv.writer(f); w.writerow(['Comment','Designator','Footprint','LCSC Part #'])
    for (v,fp,lc),refs in g.items(): w.writerow([v,','.join(refs),fp,lc])
# CPL : JLCPCB place le centre de la pièce ; pour les pièces traversantes, l'origine KiCad est la broche 1,
# donc on prend le centre du corps (couche Fab). Les CMS ont déjà leur origine au centre.
b=pcbnew.LoadBoard('polyproto-main.kicad_pcb')
keep={p['ref'] for p in parts if p.get('lcsc')}
with open('jlcpcb-cpl-main.csv','w',newline='') as o:
    w=csv.writer(o); w.writerow(['Designator','Mid X','Mid Y','Layer','Rotation'])
    for f in b.Footprints():
        r=f.GetReference()
        if r not in keep: continue
        x,y=f.GetPosition().x,f.GetPosition().y
        if any(p.GetAttribute()==pcbnew.PAD_ATTRIB_PTH for p in f.Pads()):
            xs=[];ys=[]
            for g in f.GraphicalItems():
                if g.GetLayerName() in ('F.Fab','B.Fab'):
                    bb=g.GetBoundingBox(); xs+=[bb.GetLeft(),bb.GetRight()]; ys+=[bb.GetTop(),bb.GetBottom()]
            if xs: x,y=(min(xs)+max(xs))/2,(min(ys)+max(ys))/2
        rot=f.GetOrientationDegrees()%360
        w.writerow([r,f"{pcbnew.ToMM(x):.6f}mm",f"{-pcbnew.ToMM(y):.6f}mm",'Bottom' if f.IsFlipped() else 'Top',f"{rot:.6f}"])
