import pcbnew, json, csv, subprocess, os, collections, sys, zipfile, glob
os.chdir('/home/claude/pcb/out')
for name in ['main','facade']:
    b=pcbnew.LoadBoard(f'polyproto-{name}.kicad_pcb')
    pcbnew.WriteDRCReport(b, f'{name}-drc.txt', pcbnew.EDA_UNITS_MILLIMETRES, True)
    d=f'gerbers-{name}'; subprocess.run(f'rm -rf {d}; mkdir {d}',shell=True)
    lay='F.Cu,B.Cu,F.Mask,B.Mask,F.Silkscreen,B.Silkscreen,Edge.Cuts,F.Paste'
    subprocess.run(['kicad-cli','pcb','export','gerbers','-o',d+'/','-l',lay,'--subtract-soldermask',f'polyproto-{name}.kicad_pcb'],check=True,capture_output=True)
    subprocess.run(['kicad-cli','pcb','export','drill','-o',d+'/','--excellon-separate-th','--generate-map','--map-format','gerberx2',f'polyproto-{name}.kicad_pcb'],check=True,capture_output=True)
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
