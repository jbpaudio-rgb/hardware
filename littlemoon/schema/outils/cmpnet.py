import re,json,sys,collections
s=open('/tmp/moon.net').read()
P=json.load(open('/home/claude/moon/out/netlist.json'))
# kicad nets
kn={}
for chunk in s.split('(net (code')[1:]:
    name=re.search(r'\(name "([^"]*)"\)',chunk).group(1); nodes=re.findall(r'\(node \(ref "([^"]+)"\) \(pin "([^"]+)"\)',chunk)
    kn[name.lstrip('/')]=set(f"{r}.{p}" for r,p in nodes)
mine=collections.defaultdict(set)
for p in P:
    for pin,n in p['pins'].items():
        if n: mine[n].add(f"{p['ref']}.{pin}")
# compare as partitions
def norm(d): return {frozenset(v) for v in d.values() if len(v)>0}
a=norm(mine); b={frozenset(v) for k,v in kn.items() if not k.startswith('unconnected')}
print('mine',len(a),'kicad',len(b))
print('only mine',len(a-b),'only kicad',len(b-a))
for x in list(a-b)[:5]: print(' M',sorted(x)[:6])
for x in list(b-a)[:5]: print(' K',sorted(x)[:6])
