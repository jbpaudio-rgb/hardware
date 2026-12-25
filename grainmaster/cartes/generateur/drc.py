import pcbnew as K,sys,re,collections
for p in('grainmaster-principale','grainmaster-facade'):
    b=K.LoadBoard(p+'.kicad_pcb');K.ZONE_FILLER(b).Fill(b.Zones());K.WriteDRCReport(b,p+'.drc',K.EDA_UNITS_MILLIMETRES,True)
    t=open(p+'.drc').read();c=collections.Counter(re.findall(r'^\[(\w+)\]',t,re.M));print(p,dict(c))
