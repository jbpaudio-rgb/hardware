# tiny 2-layer (F.Cu/B.Cu) grid router for a few leftover connections
import pcbnew, sys, heapq, math
mm=pcbnew.FromMM; tomm=pcbnew.ToMM
src,out=sys.argv[1],sys.argv[2]
b=pcbnew.LoadBoard(src)
FP=list(b.GetFootprints()); TR=list(b.GetTracks()); ZN=list(b.Zones())
TW=0.2; CL=0.2; VD=0.6; VDR=0.3; G=0.1
LAY=[pcbnew.F_Cu,pcbnew.B_Cu]
def items_on(L):
    its=[]
    for t in TR:
        if t.IsOnLayer(L): its.append(t)
    for f in FP:
        for p in f.Pads():
            if p.IsOnLayer(L) or p.GetDrillSize().x>0: its.append(p)
    return its
ALLL=[pcbnew.F_Cu,pcbnew.In1_Cu,pcbnew.In2_Cu,pcbnew.B_Cu]
ALL={L:items_on(L) for L in ALLL}
def blocked(net, L, x, y, r):
    pt=pcbnew.VECTOR2I(mm(x),mm(y)); c=pcbnew.SHAPE_CIRCLE(pt,mm(r))
    for it in ALL[L]:
        bb=it.GetBoundingBox()
        if not (bb.GetLeft()-mm(r+CL)<pt.x<bb.GetRight()+mm(r+CL) and bb.GetTop()-mm(r+CL)<pt.y<bb.GetBottom()+mm(r+CL)): continue
        same = it.GetNetname()==net
        if same: continue
        if it.GetEffectiveShape(L).Collide(c, mm(CL)): return True
        if hasattr(it,'GetDrillSize') and it.GetDrillSize().x>0 and it.GetNetname()!=net:
            if it.GetEffectiveHoleShape().Collide(c, mm(CL)): return True
    # zones of other nets on this layer
    for z in ZN:
        if z.GetNetname()!=net and z.IsOnLayer(L) and z.GetNetname()!='GND':
            if z.Outline().Collide(pt, mm(r+CL)): return True
    return False
def route(net, a, b_, La, Lb, margin=6):
    x0,x1=min(a[0],b_[0])-margin,max(a[0],b_[0])+margin; y0,y1=min(a[1],b_[1])-margin,max(a[1],b_[1])+margin
    nx,ny=int((x1-x0)/G)+1,int((y1-y0)/G)+1
    cache={}
    def free(i,j,l,via=False):
        k=(i,j,l,via)
        if k not in cache: cache[k]=not blocked(net,LAY[l],x0+i*G,y0+j*G,(VD/2 if via else TW/2))
        return cache[k]
    def freeIn(i,j):
        k=(i,j,'in')
        if k not in cache: cache[k]=not blocked(net,pcbnew.In1_Cu,x0+i*G,y0+j*G,VD/2) and not blocked(net,pcbnew.In2_Cu,x0+i*G,y0+j*G,VD/2)
        return cache[k]
    si,sj=round((a[0]-x0)/G),round((a[1]-y0)/G); ti,tj=round((b_[0]-x0)/G),round((b_[1]-y0)/G)
    start=(si,sj,La); goal=(ti,tj,Lb)
    h=lambda i,j: math.hypot(i-ti,j-tj)
    pq=[(h(si,sj),0,start,None)]; came={}; seen=set()
    D=[(1,0,1),(-1,0,1),(0,1,1),(0,-1,1),(1,1,1.414),(1,-1,1.414),(-1,1,1.414),(-1,-1,1.414)]
    n=0
    while pq:
        f,g,cur,par=heapq.heappop(pq)
        if cur in seen: continue
        seen.add(cur); came[cur]=par; n+=1
        if n>400000: return None
        i,j,l=cur
        if (i,j,l)==goal:
            path=[]; c=cur
            while c: path.append(c); c=came[c]
            return [(x0+i*G,y0+j*G,LAY[l]) for i,j,l in path[::-1]]
        near_end = math.hypot(i-si,j-sj)<6 or math.hypot(i-ti,j-tj)<6   # pads: allow entering
        for di,dj,c in D:
            ni,nj=i+di,j+dj
            if not(0<=ni<nx and 0<=nj<ny): continue
            nb=(ni,nj,l)
            if nb in seen: continue
            if not free(ni,nj,l) and not (math.hypot(ni-si,nj-sj)<4 and l==La) and not (math.hypot(ni-ti,nj-tj)<4 and l==Lb): continue
            heapq.heappush(pq,(g+c+h(ni,nj),g+c,nb,cur))
        ol=1-l; nb=(i,j,ol)
        if nb not in seen and free(i,j,0,True) and free(i,j,1,True) and freeIn(i,j):
            heapq.heappush(pq,(g+15+h(i,j),g+15,nb,cur))
    return None
def add_path(net, pts):
    ni=b.FindNet(net); nt=nv=0
    # simplify collinear
    for k in range(len(pts)-1):
        (xa,ya,la),(xb,yb,lb)=pts[k],pts[k+1]
        if la!=lb:
            v=pcbnew.PCB_VIA(b); v.SetPosition(pcbnew.VECTOR2I(mm(xa),mm(ya))); v.SetWidth(mm(VD)); v.SetDrill(mm(VDR)); v.SetNet(ni); b.Add(v); nv+=1
        else:
            t=pcbnew.PCB_TRACK(b); t.SetStart(pcbnew.VECTOR2I(mm(xa),mm(ya))); t.SetEnd(pcbnew.VECTOR2I(mm(xb),mm(yb))); t.SetWidth(mm(TW)); t.SetLayer(la); t.SetNet(ni); b.Add(t); nt+=1
    return nt,nv
JOBS=[l.split(';') for l in sys.argv[3:]]   # "net;x1,y1,L;x2,y2,L"
for net,a,c in JOBS:
    ax,ay,al=a.split(','); cx,cy,cl=c.split(',')
    La=0 if al=='F' else 1; Lb=0 if cl=='F' else 1
    p=route(net,(float(ax),float(ay)),(float(cx),float(cy)),La,Lb)
    print(net,'FAIL' if not p else ('ok',len(p),add_path(net,p)))
b.Save(out)
