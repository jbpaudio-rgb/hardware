import sys,subprocess,numpy as np; sys.path.insert(0,'/home/claude/sim')
from gen_spice import build
def run(name,pos,drive,tstop,vecs,tmax='2u',tstart=0,ic='',beh=(),nl=None):
    extra=ic+f'''
.options method=gear reltol=1e-3 abstol=1e-10 vntol=1e-5 itl1=500 itl4=200
.control
tran 5u {tstop} {tstart} {tmax}
wrdata /home/claude/sim/{name}.dat {' '.join('v(%s)'%v for v in vecs)}
.endc'''
    open(f'{name}.cir','w').write(build(pos,drive,extra,beh=beh,nl=nl))
    r=subprocess.run(['ngspice','-b',f'{name}.cir'],capture_output=True,text=True,timeout=3000)
    err=[l for l in (r.stdout+r.stderr).splitlines() if 'rror' in l or 'too small' in l]
    a=np.loadtxt(f'{name}.dat')
    t=a[:,0]; out={v:a[:,2*i+1] for i,v in enumerate(vecs)}
    return t,out,err
def freq(t,x,t0,t1):
    m=(t>=t0)&(t<=t1); tt,xx=t[m],x[m]; mid=(xx.max()+xx.min())/2
    up=np.where((xx[:-1]<mid)&(xx[1:]>=mid))[0]
    if len(up)<3: return 0
    return (len(up)-1)/(tt[up[-1]]-tt[up[0]])
