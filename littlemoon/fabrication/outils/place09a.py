# rev 0.9 : value changes, new nets, place the 10 new parts on the bottom side near their pins
import pcbnew, json, math, sys
mm=pcbnew.FromMM; tomm=pcbnew.ToMM
NL={p['ref']:p for p in json.load(open('/home/claude/moon/out/netlist.json'))}
b=pcbnew.LoadBoard(sys.argv[1])
FP=list(b.GetFootprints()); TR=list(b.GetTracks())
def net(n):
    ni=b.FindNet(n)
    if not ni:
        ni=pcbnew.NETINFO_ITEM(b,n); b.Add(ni)
    return ni
# 1) values + pad nets of existing parts
for f in FP:
    r=f.GetReference()
    if r not in NL: continue
    p=NL[r]
    if f.GetValue()!=p['val']: f.SetValue(p['val'])
    for pd in f.Pads():
        n=p['pins'].get(pd.GetNumber())
        if p['kind'] in ('TL074','JFET') and n and pd.GetNetname()!=n: print('renet',r,pd.GetNumber(),pd.GetNetname(),'->',n); pd.SetNet(net(n))
# 2) rip up RAMP / HFC (they get re-routed with the new pins)
rip={f'V{k}_{s}' for k in (1,2,3) for s in ('RAMP','HFC','CMPP')}
n0=0
keep=[]
for t in TR:
    if t.GetNetname() in rip: b.Remove(t); n0+=1
    else: keep.append(t)
TR=keep
print('ripped',n0)
b.Save(sys.argv[2])
