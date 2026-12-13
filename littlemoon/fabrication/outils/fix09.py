import pcbnew, sys, math
mm=pcbnew.FromMM
b=pcbnew.LoadBoard(sys.argv[1])
TR=list(b.GetTracks()); FP=list(b.GetFootprints())
seen={}; dup=[]
for t in TR:
    if t.GetClass()=='PCB_VIA':
        k=(t.GetPosition().x//1000,t.GetPosition().y//1000)
        if k in seen: dup.append(t)
        else: seen[k]=t
for t in dup: b.Remove(t)
print('duplicate vias removed',len(dup))
b.Save(sys.argv[2])
