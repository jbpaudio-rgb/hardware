import pcbnew, math, numpy as np
b=pcbnew.LoadBoard('nocturne.kicad_pcb'); mm=pcbnew.FromMM
X0,Y0,W,H,S=16.0,11.0,1341,621,.2
CLR,TW,VR=.18,.11,.3
trk=np.zeros((2,H,W),np.int16); via=np.zeros((2,H,W),np.int16)   # 0 libre, n = net seul admis, -1 interdit
def mark(a,l,y,x,n):
    v=a[l,y,x]; a[l,y,x]= n if v in(0,n) else -1
LY=[pcbnew.F_Cu,pcbnew.B_Cu]; terms=[]
names=sorted({p.GetNetname() for p in b.GetPads() if p.GetNetname()}); idx={n:i+1 for i,n in enumerate(names)}
def cells(x1,y1,x2,y2): return range(max(0,int((y1-Y0)/S)),min(H,int((y2-Y0)/S)+2)),range(max(0,int((x1-X0)/S)),min(W,int((x2-X0)/S)+2))
def raster(p,ly,cl):
    q=pcbnew.SHAPE_POLY_SET(); p.TransformShapeToPolygon(q,ly,mm(cl),2000); bb=q.BBox()
    ys,xs=cells(bb.GetX()/1e6,bb.GetY()/1e6,bb.GetRight()/1e6,bb.GetBottom()/1e6)
    return [(y,x) for y in ys for x in xs if q.Contains(pcbnew.VECTOR2I(mm(X0+x*S),mm(Y0+y*S)))]
for p in b.GetPads():
    n=idx.get(p.GetNetname(),-1); th=p.GetAttribute()!=pcbnew.PAD_ATTRIB_SMD
    if p.GetAttribute()==pcbnew.PAD_ATTRIB_NPTH and p.GetParent().GetReference().startswith('H'):
        cx,cy=p.GetPosition().x/1e6,p.GetPosition().y/1e6
        for a,r in((trk,3.4),(via,3.6)):
            ys,xs=cells(cx-r,cy-r,cx+r,cy+r)
            for y in ys:
                for x in xs:
                    if math.hypot(X0+x*S-cx,Y0+y*S-cy)<r: a[:,y,x]=-1
        continue
    for l in(0,1):
        if not th and not p.IsOnLayer(LY[l]): continue
        for y,x in raster(p,LY[l],CLR+TW): mark(trk,l,y,x,n)
        for y,x in raster(p,LY[l],CLR+VR): mark(via,l,y,x,n)
        for y,x in raster(p,LY[l],VR+.05): via[l,y,x]=-1     # pas de via dans une pastille
    if n>0:
        cx,cy=p.GetPosition().x/1e6,p.GetPosition().y/1e6
        terms.append((n,2 if th else(0 if p.IsOnLayer(LY[0]) else 1),round((cx-X0)/S),round((cy-Y0)/S),cx,cy))
# contour
E=[(d.GetStart().x/1e6,d.GetStart().y/1e6,d.GetEnd().x/1e6,d.GetEnd().y/1e6) for d in b.GetDrawings() if d.GetLayer()==pcbnew.Edge_Cuts]
yy,xx=np.mgrid[0:H,0:W]; px=X0+xx*S; py=Y0+yy*S; ins=np.zeros((H,W),bool); dmin=np.full((H,W),1e9)
for x1,y1,x2,y2 in E:
    dx,dy=x2-x1,y2-y1; t=np.clip(((px-x1)*dx+(py-y1)*dy)/(dx*dx+dy*dy),0,1); dmin=np.minimum(dmin,np.hypot(px-x1-t*dx,py-y1-t*dy))
    if y1!=y2: ins^=((py>=min(y1,y2))&(py<max(y1,y2))&(px<x1))
trk[:,~ins|(dmin<.45)]=-1; via[:,~ins|(dmin<.65)]=-1
trk.tofile('trk.bin'); via.tofile('via.bin')
open('terms.txt','w').write('%d %d %d %d\n'%(W,H,len(names),len(terms))+'\n'.join(' '.join(map(str,t[:4])) for t in terms)); 
import json; print('bloquees',[(names[t[0]-1],t[4],t[5]) for t in terms for L in ([0,1] if t[1]==2 else [t[1]]) if trk[L,t[3],t[2]]!=t[0]]); json.dump({'names':names,'terms':terms,'X0':X0,'Y0':Y0,'S':S},open('route.json','w')); print(len(names),len(terms),idx['GND'])
