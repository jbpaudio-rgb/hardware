"""Compare la netlist lue par KiCad avec les connexions voulues, puis regles electriques de base."""
import json,sys,os,glob

from sexpr import *
A=json.load(open('attendu.json'));ok=1
for p,f in(('grainmaster-principale','principale.net'),('grainmaster-facade','facade.net')):
    t=parse(open(f).read());got={};ty={}
    for n in find(first(t,'nets'),'net'):
        for q in find(n,'node'):k=(first(q,'ref')[1],first(q,'pin')[1]);got[k]=first(n,'name')[1].lstrip('/');ty[k]=first(q,'pintype')[1]
    exp={(a,b):{'+3V3A':'+3.3VA'}.get(c,c) for a,b,c in A[p]['exp']}
    # chaque groupe voulu = un seul fil dans KiCad, et l'inverse
    m={};r={};bad=[]
    for k,v in exp.items():
        g=got.get(k)
        if g is None:bad.append((k,v,'absent'));continue
        if m.setdefault(v,g)!=g or r.setdefault(g,v)!=v:bad.append((k,v,g))
    nets={}
    for k,v in exp.items():nets.setdefault(v,[]).append(k)
    solo=[v for v,L in nets.items() if len(L)<2]
    drv=[(v,[k for k in L if 'power_out' in ty.get(k,'')]) for v,L in nets.items()];two=[d for d in drv if len(d[1])>1]
    fp=set()
    for c in find(first(t,'components'),'comp'):
        x=first(c,'footprint');x=x and x[1]
        if not x:bad.append((first(c,'ref')[1],'sans empreinte'))
        elif not x.startswith('GrainMaster:') and not os.path.exists('/usr/share/kicad/footprints/%s.pretty/%s.kicad_mod'%tuple(x.split(':'))):fp.add(x)
    print(p,len(got),'broches,',len(nets),'fils | ecarts',bad[:8],'| fils a un seul bout',solo,'| deux alims',two,'| empreintes introuvables',fp)
