import pcbnew,json
from pcbnew import VECTOR2I,FromMM as mm
b=pcbnew.LoadBoard('nocturne.kicad_pcb'); j=json.load(open('route.json')); X0,Y0,S=j['X0'],j['Y0'],j['S']
net=lambda n:b.FindNet(j['names'][n-1]); LY=[pcbnew.F_Cu,pcbnew.B_Cu]; pt=lambda x,y:VECTOR2I(mm(round(X0+x*S,3)),mm(round(Y0+y*S,3)))
used=set()
def track(p,q,l,n):
    if p==q:return
    t=pcbnew.PCB_TRACK(b); t.SetStart(p);t.SetEnd(q);t.SetLayer(LY[l]);t.SetWidth(mm(.22));t.SetNet(net(n)); b.Add(t)
adj={}; vias=[]
for L in open('out.txt'):
    a=L.split()
    if a[0]=='s':
        n,l,x1,y1,x2,y2=map(int,a[1:]); adj.setdefault((n,l),{}); d=adj[(n,l)]
        d.setdefault((x1,y1),set()).add((x2,y2)); d.setdefault((x2,y2),set()).add((x1,y1))
    else: vias.append(tuple(map(int,a[1:])))
c=0
for (n,l),d in adj.items():      # fusion des segments alignes
    done=set()
    for p in list(d):
        for q in d[p]:
            if frozenset((p,q)) in done: continue
            dx,dy=q[0]-p[0],q[1]-p[1]; a,e=p,q; done.add(frozenset((p,q)))
            while (e[0]+dx,e[1]+dy) in d.get(e,()): f=(e[0]+dx,e[1]+dy); done.add(frozenset((e,f))); e=f
            while (a[0]-dx,a[1]-dy) in d.get(a,()): f=(a[0]-dx,a[1]-dy); done.add(frozenset((a,f))); a=f
            track(pt(*a),pt(*e),l,n); c+=1
for n,x,y in set(vias):
    v=pcbnew.PCB_VIA(b); v.SetPosition(pt(x,y)); v.SetWidth(mm(.6)); v.SetDrill(mm(.3)); v.SetNet(net(n)); b.Add(v)
for n,l,x,y,cx,cy in j['terms']:
    for L in ([0,1] if l==2 else [l]):
        if (x,y) in adj.get((n,L),{}): track(VECTOR2I(mm(cx),mm(cy)),pt(x,y),L,n)
b.GetDesignSettings().m_NetSettings.m_DefaultNetClass.SetClearance(mm(.15))
pcbnew.ZONE_FILLER(b).Fill(b.Zones()); b.Save('Nocturne carte v0.4.kicad_pcb'); print(c,'pistes',len(set(vias)),'vias')
