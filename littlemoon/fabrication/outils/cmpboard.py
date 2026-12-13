import pcbnew,json,sys
NL={p['ref']:p for p in json.load(open('/home/claude/moon/out/netlist.json'))}
def pinmap(p):
    pins=dict(p['pins'])
    if p['kind']=='TOG3':
        br=p['ref']+'_BR'; return {"2":pins["C"],"1":pins["1"],"4":pins["2"],"6":pins["3"],"3":br,"5":br}
    if p['kind']=='JACKTRS' and p['val']=='MIDI IN': return {"T":pins["T"],"R1":pins["R"]}
    if p['kind']=='TACT' and p['val']=='LEARN': return {"1":"LEARN","2":"GND"}
    return pins
for f,brd in zip(sys.argv[1::2],sys.argv[2::2]):
    b=pcbnew.LoadBoard(f); bad=0; seen=set()
    for fp in list(b.GetFootprints()):
        r=fp.GetReference()
        if r not in NL: continue
        seen.add(r)
        if fp.GetValue()!=NL[r]['val']: bad+=1; print('val',r,fp.GetValue(),NL[r]['val'])
        for pd in fp.Pads():
            e=pinmap(NL[r]).get(pd.GetNumber())
            if e and e!=pd.GetNetname(): bad+=1; print('net',r,pd.GetNumber(),e,pd.GetNetname())
    miss=[r for r,p in NL.items() if p['board']==brd and r not in seen]
    b.BuildConnectivity(); print(f,'mismatch',bad,'missing',miss,'unconnected',b.GetConnectivity().GetUnconnectedCount(True))
