import pickle,re,json
rows=pickle.load(open('/home/claude/jlc/db.pkl','rb'))
RANK={'Basic':0,'Preferred':1,'Extended':2}
def num(s):
    try: return float(s)
    except: return None
def tol(a):
    t=a.get('Tolerance','')
    m=re.findall(r'[-\d.]+',t)
    return abs(float(m[-1])) if m else 99
def parse_val(v):
    v=v.split()[0]
    m=re.match(r'^(\d+)([RkKMunp]?)(\d*)$',v)
    if not m: return None
    a,u,b=m.groups(); x=float(a+('.'+b if b else ''))
    return x*{'':1,'R':1,'k':1e3,'K':1e3,'M':1e6,'u':1e-6,'n':1e-9,'p':1e-12}[u]
RES=[r for r in rows if r['cat']=='resistors_chip_resistor_surface_mount' and (r['stock'] or 0)>=50]
MLCC=[r for r in rows if r['cat'].startswith('capacitors_multilayer_ceramic_capacitors_mlcc_smd') and (r['stock'] or 0)>=50]
def best(cands):
    cands.sort(key=lambda r:(RANK.get(r['a'].get('Basic/Extended'),3),-(r['stock'] or 0)))
    return cands[0] if cands else None
def res(val,pkg,maxtol=1.0):
    x=parse_val(val)
    c=[r for r in RES if r['a'].get('Package')==pkg and num(r['a'].get('Resistance'))==x and tol(r['a'])<=maxtol+1e-9]
    return best(c)
def cap(val,pkg,vmin=25,diel=None):
    x=parse_val(val)
    c=[r for r in MLCC if r['a'].get('Package')==pkg and num(r['a'].get('Capacitance')) and abs(num(r['a']['Capacitance'])-x)/x<1e-6
       and (num(r['a'].get('Rated Voltage')) or 0)>=vmin and (diel is None or r['a'].get('Temperature Coefficient') in diel)]
    return best(c)
