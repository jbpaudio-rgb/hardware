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
subprocess.run(['kicad-cli','pcb','export','pos','--format','csv','--units','mm','--use-drill-file-origin','-o','main-pos.csv','polyproto-main.kicad_pcb'],check=True,capture_output=True)
keep={p['ref'] for p in parts if p.get('lcsc')}
with open('main-pos.csv') as f, open('jlcpcb-cpl-main.csv','w',newline='') as o:
    w=csv.writer(o); w.writerow(['Designator','Mid X','Mid Y','Layer','Rotation'])
    for r in csv.DictReader(f):
        if r['Ref'] in keep:
            w.writerow([r['Ref'],f"{float(r['PosX']):.6f}mm",f"{float(r['PosY']):.6f}mm",r['Side'].capitalize(),f"{float(r['Rot']):.6f}"])
