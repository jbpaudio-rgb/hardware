import pcbnew, re, sys
src, ses, out = sys.argv[1], sys.argv[2], sys.argv[3]
KEEP={f'V{k}_{s}' for k in (1,2,3) for s in ('RAMP','HFC','CMPP','RSTQ')}|{'F_Q0RB'}
b = pcbnew.LoadBoard(src)
s = open(ses).read(); w = s[s.index("(network_out"):]
LAY = {"F.Cu": pcbnew.F_Cu, "In1.Cu": pcbnew.In1_Cu, "In2.Cu": pcbnew.In2_Cu, "B.Cu": pcbnew.B_Cu}
def P(x, y): return pcbnew.VECTOR2I(int(round(float(x) * 100)), int(round(-float(y) * 100)))
ntr=nvia=0
res=re.search(r'\(resolution um (\d+)\)', s); print('res', res.group(1) if res else None)
for blk in re.split(r'\n\s*\(net ', w)[1:]:
    netn = blk.split()[0].strip('"')
    if netn not in KEEP: continue
    ni = b.FindNet(netn)
    for m in re.finditer(r'\(path (\S+) (\d+)\s+([-\d\s.]+)\)', blk):
        lay, wid, coords = m.groups(); c = coords.split()
        for i in range(0, len(c) - 2, 2):
            t = pcbnew.PCB_TRACK(b); t.SetStart(P(c[i], c[i + 1])); t.SetEnd(P(c[i + 2], c[i + 3]))
            t.SetWidth(int(int(wid) * 100)); t.SetLayer(LAY[lay]); t.SetNet(ni); b.Add(t); ntr += 1
    for m in re.finditer(r'\(via "?Via\[\d-\d\]_(\d+):(\d+)_um"? (-?[\d.]+) (-?[\d.]+)', blk):
        d, dr, x, y = m.groups()
        v = pcbnew.PCB_VIA(b); v.SetPosition(P(x, y)); v.SetWidth(pcbnew.FromMM(int(d) / 1000)); v.SetDrill(pcbnew.FromMM(int(dr) / 1000))
        v.SetNet(ni); b.Add(v); nvia += 1
print('tracks',ntr,'vias',nvia)
b.Save(out)
