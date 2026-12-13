from runtran import *
import gen_spice, json, importlib
NL=[p for p in json.load(open('/home/claude/moon/out/netlist.json')) if not p.get('dnp')]
from concurrent.futures import ProcessPoolExecutor
tw=lambda t,x: np.trapezoid(x,t)/(t[-1]-t[0])
def vco(p1):
    nl=[p for p in NL if p['sec'].startswith(('VCO 1','DAC'))]
    for T,tm in (('200m','2u'),('20m','0.2u')):
        t,o,err=run(f'tf_v_{p1}',{'SW1':4},{'P1D':str(p1),'P2D':'0','P3D':'0','FCVD':'1.03'},T,['V1_RAMP'],tmax=tm,ic='.ic v(V1_RAMP)=0 v(V1_INTN)=0',nl=nl)
        Tf=float(T[:-1])*1e-3; x=o['V1_RAMP']; f=freq(t,x,Tf*0.25,Tf); m=t>Tf*0.5
        if f*Tf*0.75<300 or T=='20m': return ('VCO1 DAC',p1,'f=%.2f Hz'%f,'rampe %.2f..%.2f moy %.2f'%(x[m].min(),x[m].max(),tw(t[m],x[m])))
def full(case):
    pos={'RV14':0.5 if case!='mute' else 1e-4,'RV15':1e-4,'RV16':1e-4,'RV17':1e-4,'RV18':0.6,'RV19':0.2,'RV20':0.5,
         'RV21':1e-4,'RV22':0.3,'RV23':0.7,'RV24':1e-4,'RV25':0.3,'RV26':0.7,'RV29':0.8,'SW7':'A','SW1':4,'SW2':4,'RV27':0.3}
    drive={'P1D':'1.2','P2D':'1.2','P3D':'1.2','FCVD':'1.03','GATE_L':'PULSE(0 3.3 10m 10u 10u 50m 200m)'}
    ic='.ic '+' '.join(f'v(V{i}_RAMP)=0 v(V{i}_INTN)=0' for i in (1,2,3))
    V=['V1_RAMP','V2_RAMP','V3_RAMP','VCF_OUT','VCA_OUT','LINEJ']
    t,o,err=run('tf_'+case,pos,drive,'90m',V,tmax='5u',ic=ic,nl=NL)
    r=[case]
    for v in V:
        x=o[v]; s=[]
        for lo,hi in ((5e-3,9e-3),(30e-3,55e-3),(75e-3,90e-3)):
            m=(t>lo)&(t<hi); s.append('%.2f/%.2f/%.2f'%(x[m].min(),tw(t[m],x[m]),x[m].max()))
        r.append(v+': '+' | '.join(s)+(' f=%.0f'%freq(t,x,30e-3,55e-3) if 'RAMP' in v else ''))
    return '\n'.join(r)
if __name__=='__main__':
    with ProcessPoolExecutor(2) as ex:
        futs=[ex.submit(full,'mute'),ex.submit(full,'normal')]+[ex.submit(vco,p) for p in (0.0,0.8,1.6,2.4,3.2)]
        for f in futs: print(f.result(),flush=True)
