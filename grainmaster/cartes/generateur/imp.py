import sys
import pcbnew as K
from sexpr import parse,find,first
def imp(p):
    b=K.LoadBoard(p+'.kicad_pcb')
    for t in list(b.GetTracks()):b.Delete(t)
    s=parse(open(p+'.ses').read());r=first(s,'routes');q=float(first(r,'resolution')[2]);u=lambda v:int(round(float(v)/q*1000));N=b.GetNetsByName();lay={'F.Cu':K.F_Cu,'B.Cu':K.B_Cu};L={'F.Cu':0,'B.Cu':0};v=0
    for n in find(first(r,'network_out'),'net'):
        net=N[str(n[1])]
        for w in find(n,'wire'):
            h=first(w,'path');P=[(u(h[i]),-u(h[i+1])) for i in range(3,len(h)-1,2)]
            for a,c in zip(P,P[1:]):
                t=K.PCB_TRACK(b);t.SetStart(K.VECTOR2I(*a));t.SetEnd(K.VECTOR2I(*c));t.SetLayer(lay[h[1]]);t.SetWidth(u(h[2]));t.SetNet(net);b.Add(t);L[h[1]]+=t.GetLength()/1e6
        for w in find(n,'via'):
            t=K.PCB_VIA(b);t.SetPosition(K.VECTOR2I(u(w[2]),-u(w[3])));t.SetDrill(300000);t.SetWidth(600000);t.SetNet(net);b.Add(t);v+=1
    K.ZONE_FILLER(b).Fill(b.Zones());b.BuildConnectivity();K.SaveBoard(p+'.kicad_pcb',b)
    print(p,{k:round(x) for k,x in L.items()},'mm, vias',v,'| liens restants',b.GetConnectivity().GetUnconnectedCount(True))
for p in sys.argv[1:]:imp(p)
