#!/usr/bin/env python3
"""Change les sons copies du simulateur (lignes CHAOS1;...) en presets pour ui.h.
   python3 outils/sons.py sons.txt            affiche le tableau kFactory
   python3 outils/sons.py sons.txt ui.h       le met dans ui.h (places 1 a N ; les autres presets restent)"""
import re, sys
def lire(t):
    out = []
    for l in re.findall(r'CHAOS1;[^\n]*', t):
        _, nom, v, r = l.strip().split(';'); v = [float(x) for x in v.split(',')]; r = [float(x) for x in r.split(',')]
        assert re.fullmatch(r'[A-Z0-9 +!?.-]{1,13}', nom) and len(v) == 8 and len(r) == 8, l
        assert all(0 <= x <= 1 for x in v + [r[2], r[3], r[6], r[7]]) and r[0] in range(6) and r[1] in range(3) and r[4] in range(-24, 25) and r[5] in range(1000), l
        out.append((nom, v, r))
    assert 1 <= len(out) <= 8, 'il faut de 1 a 8 sons'
    return out
f = lambda x: '0' if x == 0 else '1' if x == 1 else ('%.3f' % x).strip('0').rstrip('.').replace('.', '.', 1) + 'f'
def ligne(s):
    n, v, r = s
    return '    {%-18s{%s}, %d, %d, %s, %s, %d, %d, %s, %s},' % ('"%s",' % n, ', '.join(map(f, v)), r[0], r[1], f(r[2]), f(r[3]), r[4], r[5], f(r[6]), f(r[7]))
if __name__ == '__main__':
    S = [ligne(s) for s in lire(open(sys.argv[1]).read())]
    if len(sys.argv) < 3: print('\n'.join(S)); sys.exit()
    t = open(sys.argv[2]).read(); a = t.index('kFactory[kPresets] = {'); b = t.index('};', a); L = t[a:b].split('\n')
    i = [k for k, l in enumerate(L) if re.match(r'\s*\{"', l)]; assert len(i) == 8
    for k, l in zip(i, S): L[k] = l
    open(sys.argv[2], 'w').write(t[:a] + '\n'.join(L) + t[b:]); print(len(S), 'sons places')
