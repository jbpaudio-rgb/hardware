# netlist.json (Little Moon) -> ngspice deck of the analog main board
import json, re, sys, itertools

NL = json.load(open('/home/claude/moon/out/netlist.json'))
M = '/home/claude/ext/ksl/Models'
MODELS = f'''
.include "{M}/Manufacturer/Texas Instruments/tl072.mod"
.include "{M}/Manufacturer/Texas Instruments/tl074.mod"
.include "{M}/Manufacturer/Texas Instruments/tl062.mod"
.include "{M}/Manufacturer/Texas Instruments/tl064.mod"
.include /home/claude/sim/lm13700.lib
.include /home/claude/sim/ne5532.lib
.include /home/claude/sim/opbeh.lib
.model BC847B NPN(IS=1.822E-14 NF=0.9932 ISE=2.894E-16 NE=1.4 BF=324.4 IKF=0.109 VAF=82 NR=0.9931 ISC=9.982E-12 NC=1.763 BR=8.29 IKR=0.09 VAR=17.9 RB=10 IRB=5.00E-06 RBM=5 RE=0.649 RC=0.7014 XTB=0 EG=1.11 XTI=3 CJE=1.244E-11 VJE=0.7579 MJE=0.3656 TF=4.908E-10 XTF=9.51 VTF=2.927 ITF=0.3131 PTF=0 CJC=3.347E-12 VJC=0.5463 MJC=0.391 XCJC=0.6193 TR=9.00E-08 CJS=0 VJS=0.75 MJS=0.333 FC=0.979)
.model J112 NJF(VTO=-2.3303 BETA=5.97264m LAMBDA=2.31986E-2 RD=2.29075 RS=2.29075 CGS=1.05000E-11 CGD=1.20000E-11 PB=6.09944E-1 IS=8.87988E-16 FC=0.5)
.model D1N4148 D(Is=2.52n Rs=.568 N=1.752 Cjo=4p M=.4 tt=20n)
.model DBAT54 D(Is=.1u Rs=2.2 N=1 Cjo=12p M=.3 Eg=.69 Xti=2)
.model DZ5V1 D(Is=1n Rs=5 N=1.5 Cjo=100p BV=5.1 IBV=5m)
.model DZ8V2 D(Is=1n Rs=5 N=1.5 Cjo=60p BV=8.2 IBV=5m)
.model DLED D(Is=1e-19 N=1.8 Rs=5)
.model DSS34 D(Is=10u Rs=0.02 N=1.1)
.model SW4066 SW(VT=6 VH=0.5 RON=120 ROFF=1e10)
.model ad_b adc_bridge(in_low=5.5 in_high=6.5)
.model da_b dac_bridge(out_low=0 out_high=12 t_rise=50n t_fall=50n)
.model dff1 d_dff(clk_delay=100n set_delay=100n reset_delay=100n)
'''

def val(s, pot=False):
    s = s.split()[0]
    s = re.sub(r'^([AB])(\d)', r'\2', s)          # pots "A1M"
    m = re.match(r'^(\d+)([RkKMunp]?)(\d*)$', s)
    if not m: raise ValueError(s)
    a, u, b = m.groups()
    x = float(a + ('.' + b if b else ''))
    x *= {'': 1, 'R': 1, 'k': 1e3, 'K': 1e3, 'M': 1e6, 'u': 1e-6, 'n': 1e-9, 'p': 1e-12}[u]
    return x

def build(pos=None, drive=None, extra='', skip_noise=False, beh=(), nl=None):
    pos = pos or {}; drive = drive or {}
    NLx = nl if nl is not None else NL
    L = [f'* Little Moon analog main board', MODELS]
    uniq = itertools.count()
    def n(x):
        if x is None: return f'nc{next(uniq)}'
        x = 'GND_' if x == 'GND' else x
        return '0' if x == 'GND_' else re.sub(r'[^A-Za-z0-9_]', lambda m: {'+': 'P', '-': 'M'}.get(m.group(), '_'), x)
    floating = []
    for p in NLx:
        if p['board'] != 'MAIN': continue
        k, r, P = p['kind'], p['ref'], p['pins']
        g = lambda pin: n(P.get(pin))
        v0 = p['val'].split()[0]
        if k == 'R': L.append(f'R{r} {g("1")} {g("2")} {max(val(p["val"]),1e-3)}')
        elif k == 'C': L.append(f'C{r} {g("1")} {g("2")} {val(p["val"])}')
        elif k in ('POT', 'TRIM'):
            R = val(p['val']); w = min(max(pos.get(r, 0.5), 1e-4), 1 - 1e-4)
            L.append(f'R{r}a {g("1")} {g("2")} {R*w}'); L.append(f'R{r}b {g("2")} {g("3")} {R*(1-w)}')
        elif k == 'TOG3':
            s = str(pos.get(r, 1)); L.append(f'R{r} {g("C")} {g(s)} 0.1')
        elif k == 'RANGE':
            s = str(pos.get(r, 4)); L.append(f'R{r} {g("C")} {g(s)} 0.1')
        elif k == 'SPDT':
            s = pos.get(r, '1'); L.append(f'R{r} {g("2")} {g(s)} 0.1')
        elif k == 'DPDT':
            s = pos.get(r, 'A')
            L.append(f'R{r}a {g("2")} {g("1" if s=="A" else "3")} 0.1'); L.append(f'R{r}b {g("5")} {g("4" if s=="A" else "6")} 0.1')
        elif k in ('TL072', 'TL074'):
            mdl = {'TL072': 'TL072', 'TL074': 'TL074', 'TL062': 'TL062', 'TL064': 'TL064', 'NE5532': 'NE5532'}[v0]
            if k == 'TL072': amps, vp, vn = [('1', '2', '3'), ('7', '6', '5')], '8', '4'
            else: amps, vp, vn = [('1', '2', '3'), ('7', '6', '5'), ('8', '9', '10'), ('14', '13', '12')], '4', '11'
            for i, (o, m_, pl) in enumerate(amps):
                no, nm, npl = g(o), g(m_), g(pl)
                for x in (no, nm, npl):
                    if x.startswith('nc'): floating.append(x)
                sr = {'TL062': 3.5e6, 'TL064': 3.5e6, 'NE5532': 9e6}.get(mdl, 13e6); gbw = {'TL062': 1e6, 'TL064': 1e6, 'NE5532': 10e6}.get(mdl, 3e6)
                if 'all' in beh or r + 'ABCD'[i] in beh: L.append(f'X{r}{"ABCD"[i]} {npl} {nm} {g(vp)} {g(vn)} {no} OPBEH SR={sr} GBW={gbw}')
                else: L.append(f'X{r}{"ABCD"[i]} {npl} {nm} {g(vp)} {g(vn)} {no} {mdl}')
        elif k == 'LM13700':
            for half, pins in (('A', ['1', '2', '3', '4', '5', '7', '8']), ('B', ['16', '15', '14', '13', '12', '10', '9'])):
                nn = [g(x) for x in pins]
                if all(P.get(x) is None for x in pins): continue
                floating += [x for x in nn if x.startswith('nc')]
                L.append(f'X{r}{half} {nn[0]} {nn[1]} {nn[2]} {nn[3]} {nn[4]} {g("6")} {nn[5]} {nn[6]} {g("11")} LM13700')
        elif k == 'DUALNPN':
            L.append(f'Q{r}a {g("6")} {g("2")} {g("1")} BC847B'); L.append(f'Q{r}b {g("3")} {g("5")} {g("4")} BC847B')
        elif k == 'NPN':
            if skip_noise and r in ('Q10',): continue
            L.append(f'Q{r} {g("3")} {g("1")} {g("2")} BC847B')
        elif k == 'JFET': L.append(f'J{r} {g("1")} {g("3")} {g("2")} J112')
        elif k == 'BAT54S':
            L.append(f'D{r}a {g("1")} {g("3")} DBAT54'); L.append(f'D{r}b {g("3")} {g("2")} DBAT54')
        elif k == 'D':
            mdl = {'1N4148W': 'D1N4148', 'BZT52C5V1': 'DZ5V1', 'BZT52C8V2': 'DZ8V2', 'LED': 'DLED', 'SS34': 'DSS34', 'BAT54': 'DBAT54'}.get(v0)
            if v0 == 'SS34': continue
            L.append(f'D{r} {g("2")} {g("1")} {mdl}')
        elif k == 'CD4066':
            for a, b, c in (('1', '2', '13'), ('4', '3', '5'), ('8', '9', '6'), ('11', '10', '12')):
                if P.get(c) in (None, 'GND'): continue
                L.append(f'S{r}{a} {g(a)} {g(b)} {g(c)} 0 SW4066')
        elif k == 'CD4013':
            for half, (q, qn, ck, rs, d, st) in (('A', ('1', '2', '3', '4', '5', '6')), ('B', ('13', '12', '11', '10', '9', '8'))):
                if P.get(ck) in (None, 'GND'): continue
                h = f'{r}{half}'
                L.append(f'A{h}in [{g(d)} {g(ck)} {g(st)} {g(rs)}] [d{h}d d{h}c d{h}s d{h}r] ad_b')
                L.append(f'A{h} d{h}d d{h}c d{h}s d{h}r d{h}q d{h}qn dff1')
                L.append(f'A{h}out [d{h}q d{h}qn] [{g(q)} {g(qn)}] da_b')
        else:
            pass   # digital / power parts : replaced by sources below
    for x in set(floating): L.append(f'Rfl_{x} {x} 0 1G')
    nets = set()
    for line in L[2:]:
        t = line.split()
        if not t or t[0][0] in '*.A': continue
        t = [x for x in t if '=' not in x]
        nodes = t[1:3] if t[0][0] in 'RCDVLSJ' else (t[1:4] if t[0][0] == 'Q' else t[1:-1])
        nets |= {x for x in nodes if '=' not in x}
    for x in sorted(nets - {'0'}): L.append(f'Rlk_{x} {x} 0 1e10')
    L.append('Vp12 P12V 0 12'); L.append('Vm12 M12V 0 -12'); L.append('V3v3 3V3 0 3.3'); L.append('V3v3a 3V3A 0 3.3'); L.append('V5 P5V 0 5')
    for net, src in drive.items(): L.append(f'V_{net} {n(net)} 0 {src}')
    L.append(extra)
    return '\n'.join(L) + '\n.end\n'

if __name__ == '__main__':
    print(build())
