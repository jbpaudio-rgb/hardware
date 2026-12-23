import re,sys,collections
D={};order=[];sym={};cur=''
for L in open('m7/t.dis'):
    m=re.match(r'^([0-9a-f]+) <(.+)>:',L)
    if m: cur=m[2];sym[int(m[1],16)]=cur;continue
    m=re.match(r'^\s+([0-9a-f]+):\t((?:[0-9a-f]{4} ?)+)\s*\t(\S+)\s*([^;@]*)',L)
    if m: a=int(m[1],16);D[a]=(m[3],m[4].strip(),a+2*len(m[2].split()),cur)
def regs(s):
    o=[]
    for t in re.findall(r'\{[^}]*\}|\b(?:[rsd]\d+|sp|lr|pc|ip|fp|sl|r9|sb)\b',s):
        if t[0]=='{':
            for p in t[1:-1].split(','):
                p=p.strip()
                if '-' in p:
                    a,b=p.split('-'); o+= [a[0]+str(i) for i in range(int(a[1:]),int(b[1:])+1)] if a[0]==b[0] and a[1:].isdigit() and b[1:].isdigit() else [a,b]
                else:o.append(p)
        else:o.append(t)
    r=[]
    for x in o:
        if x[0]=='d' and x[1:].isdigit(): r+=['s%d'%(2*int(x[1:])),'s%d'%(2*int(x[1:])+1)] if int(x[1:])<16 else [x]
        else:r.append(x)
    return r
C={}
def info(a,P):
    op,ar,nx,fn=D[a];b=op.split('.')[0];dbl='.f64' in op;ops=re.split(r',\s*(?![^\[{]*[\]}])',ar);br=b in('b','bl','bx','blx','cbz','cbnz','tbb','tbh') or re.match(r'^b(eq|ne|cs|cc|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|hs|lo)$',b) is not None
    st=b.startswith(('str','vstr','stm','push','vpush','vstm'));ld=b.startswith(('ldr','vldr','ldm','pop','vpop','vldm','ldrd'));fp=b.startswith('v') and not st and not ld
    cmp=b.startswith(('cmp','cmn','tst','teq','vcmp'));R=[regs(x) for x in ops];n=1
    if st:w=[];r=sum(R,[])
    elif cmp:w=['fpf' if fp else 'F'];r=sum(R,[])
    elif br:w=[];r=sum(R,[]);r+=['F'] if len(b)==3 and b!='blx' else []
    elif b in('it','ite','itt','ittt','itte','itee','itet','iteee','ittee','itttt','nop'):w=[];r=['F']
    elif b=='vmrs':w=['F'];r=['fpf']
    elif b.startswith(('push','pop')):w=sum(R,[]);r=[]
    else:
        k=2 if b in('ldrd','umull','smull') else 1;w=sum(R[:k],[]);r=sum(R[k:],[]);r+=w if b.startswith(('vmla','vmls','vfma','vfms','vnmls','vnmla','vfnma')) or len(ops)==2 else []
        if op.endswith('s') and not fp:w=w+['F']
        if re.search(r'(eq|ne|cs|cc|mi|pl|hi|ls|ge|lt|gt|le)(\.|$)',op) and len(b)>4:r=r+['F']+w
    if ld or st:n=max(1,(len(R[0]) if '{' in ar else 1+(b[-1:]=='d' and b in('ldrd','strd')))+1>>1)
    lat=1;blk=0
    if ld:lat=P['ld']
    elif fp:
        lat=P['fa']
        if b.startswith(('vmla','vmls','vfma','vfms','vnmls','vnmla','vfnma')):lat=P['fma']
        if b.startswith('vdiv'):lat,blk=(30,28) if dbl else (P['div'],P['div']-2)
        elif b.startswith('vsqrt'):lat,blk=(30,28) if dbl else (P['div'],P['div']-2)
        elif dbl:lat+=2;blk=1
        elif b in('vmov','vabs','vneg','vcmp','vcmpe','vmrs') or b.startswith(('vsel','vcmp')):lat=P['mv']
    elif b.startswith(('mul','mla','mls','umull','smull')):lat=2
    elif b.startswith(('sdiv','udiv')):lat=8
    return (r,w,lat,blk,fp,ld or st,br,n)
def run(P):
    C.clear();T=collections.defaultdict(int);t=0;slot=0;fpb=-1;usedfp=usedm=False;ni=0;pred={};mis=0;marks=[];per=collections.Counter()
    pcs=[int(L.split('/')[1],16) for L in open('m7/tr.txt') if L.startswith('Trace')]
    entry=[a for a,s in sym.items() if 'bloc' in s][0]
    for k in range(len(pcs)-1):
        a=pcs[k];nxt=pcs[k+1]
        if a==entry:marks.append((t,ni))
        g=0
        while a in D and g<600:
            if a not in C:C[a]=info(a,P)
            r,w,lat,blk,fp,mem,br,n=C[a];g+=1;ni+=1
            rd=max([T[x] for x in r],default=0);
            if fp:rd=max(rd,fpb)
            if rd>t:t=rd;slot=0;usedfp=usedm=False
            if slot==2 or(fp and usedfp)or(mem and usedm):t+=1;slot=0;usedfp=usedm=False
            t0=t
            if n>1:t+=n-1;slot=1
            for x in w:T[x]=t+lat
            if blk:fpb=t+blk
            slot+=1;usedfp|=fp;usedm|=mem
            nx=D[a][2];per[D[a][3]]+=1
            if br:
                tk=nxt!=nx;p=pred.get(a,1);
                if (p>1)!=tk:mis+=1;t+=P['mis'];slot=0;usedfp=usedm=False
                elif tk:t+=1;slot=0;usedfp=usedm=False
                pred[a]=min(3,p+1) if tk else max(0,p-1);break
            a=nx
            if a==nxt:break
    d=[((marks[i+1][0]-marks[i][0])/48,(marks[i+1][1]-marks[i][1])/48) for i in range(len(marks)-1)]
    cy=[x[0] for x in d];ins=[x[1] for x in d]
    return sum(cy)/len(cy),max(cy),sum(ins)/len(ins),max(ins),len(d),mis,per.most_common(6)
for nm,P in(('nominal',dict(ld=2,fa=3,fma=5,div=16,mv=1,mis=8)),('severe',dict(ld=3,fa=4,fma=7,div=18,mv=2,mis=12))):
    c,cm,i,im,n,mis,per=run(P);print(nm,'cycles/ech %.0f pire %.0f  instr %.0f pire %.0f  CPI %.2f  blocs %d'%(c,cm,i,im,c/i,n));
print(per)
