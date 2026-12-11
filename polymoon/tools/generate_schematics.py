import schemdraw
import schemdraw.elements as elm

schemdraw.config(fontsize=11, lw=1.3, margin=0.8)

def ic(d, name, part, left, right, at=(0, 0)):
    pins = []
    for num, lab in reversed(left):
        pins.append(elm.IcPin(name=lab, pin=str(num), side='left', anchorname=f'p{num}'))
    for num, lab in reversed(right):
        pins.append(elm.IcPin(name=lab, pin=str(num), side='right', anchorname=f'p{num}'))
    return d.add(elm.Ic(pins=pins, edgepadW=2.4, pinspacing=0.9, leadlen=0.6,
                        label=f'{name}\n{part}', lblsize=12).at(at))

def tag(d, anchor, text, side, length=0.9):
    if side == 'left':
        d.add(elm.Line().at(anchor).left(length).label(text, loc='left', halign='right', valign='center', ofst=0.1))
    else:
        d.add(elm.Line().at(anchor).right(length).label(text, loc='right', halign='left', valign='center', ofst=0.1))

# ---------- VCO ----------
with schemdraw.Drawing(file='schematics/1_VCO.svg', show=False) as d:
    u = ic(d, 'U1', 'AS3340', [(1, 'SCALE1'), (2, 'SCALE2'), (3, 'VEE'), (4, 'PULSE'), (5, 'PWM'), (6, 'HSYNC'), (7, 'HF TRK'), (8, 'SAW')],
           [(16, 'VCC'), (15, 'FREQ CV'), (14, 'SCALE'), (13, 'LIN FM'), (12, 'GND'), (11, 'CAP'), (10, 'TRI'), (9, 'SSYNC')], at=(5, 0))
    d.add(elm.Label().at((u.p1[0]+3.0, u.p1[1]+1.4)).label('1 — VCO  (AS3340, SOIC-16)  ·  +12 V / −5 V', fontsize=15, halign="center"))
    tag(d, u.p1, 'R3 24k → RV1 10k (trim ÉCHELLE) → −5 V', 'left')
    tag(d, u.p2, 'R4 5k6 → −5 V', 'left')
    tag(d, u.p3, '−5 V (sortie 79L05)', 'left')
    tag(d, u.p4, 'non connectée', 'left')
    tag(d, u.p5, 'R5 10k → GND', 'left')
    tag(d, u.p6, 'non connectée', 'left')
    tag(d, u.p7, 'RV2 10k (trim HF) : bout→GND, curseur → R6 560k → pin 15', 'left')
    tag(d, u.p8, 'C3 10 µF → [nœud SAW] → R7 10k → GND', 'left')
    tag(d, u.p16, '+12 V  (+ C4 100 nF → GND)', 'right')
    tag(d, u.p15, 'R8 360k → +12 V ;  R9 470 Ω + C5 10 nF → GND ;  R10 100k ← jack 1V/oct ;  R11 100k ← curseur POT TUNE (+12 V / GND)', 'right')
    tag(d, u.p14, 'R12 1k8 → GND', 'right')
    tag(d, u.p13, 'R13 1M5 → +12 V ;  R14 470 Ω + C6 10 nF → GND', 'right')
    tag(d, u.p12, 'GND', 'right')
    tag(d, u.p11, 'C1 1 nF C0G/polystyrène → GND', 'right')
    tag(d, u.p10, 'non connectée', 'right')
    tag(d, u.p9, 'C2 1 nF → GND', 'right')

# ---------- ADSR ----------
with schemdraw.Drawing(file='schematics/2_ADSR.svg', show=False) as d:
    u = ic(d, 'U2', 'AS3310', [(1, 'CAP'), (2, 'ENV OUT'), (3, 'VP'), (4, 'GATE'), (5, 'TRIG'), (6, 'VEE'), (7, 'PWR GND'), (8, 'CCOMP')],
           [(16, 'ATK OUT'), (15, 'ATK CV'), (14, 'GND'), (13, 'REL CV'), (12, 'DEC CV'), (11, 'VCC'), (10, 'I IN'), (9, 'SUS CV')], at=(5, 0))
    d.add(elm.Label().at((u.p1[0]+3.0, u.p1[1]+1.4)).label('2 — ADSR  (AS3310, SOIC-16)', fontsize=15, halign="center"))
    tag(d, u.p1, 'C7 47 nF film/C0G → GND', 'left')
    tag(d, u.p2, '[ENV] 0…5 V → VCA + R15 30k → pin 10', 'left')
    tag(d, u.p3, 'non connectée', 'left')
    tag(d, u.p4, '[GATE] ← R16 1k ← jack GATE ;  R17 100k → GND', 'left')
    tag(d, u.p5, 'C8 2,7 nF ← [GATE]', 'left')
    tag(d, u.p6, 'R18 470 Ω → −12 V', 'left')
    tag(d, u.p7, 'GND', 'left')
    tag(d, u.p8, 'C9 10 nF → GND', 'left')
    tag(d, u.p16, 'non connectée', 'right')
    tag(d, u.p15, 'R19 1k → GND ;  R20 20k ← curseur POT A (10k lin, GND / −5 V)', 'right')
    tag(d, u.p14, 'GND', 'right')
    tag(d, u.p13, 'R21 1k → GND ;  R22 20k ← curseur POT R (10k lin, GND / −5 V)', 'right')
    tag(d, u.p12, 'R23 1k → GND ;  R24 20k ← curseur POT D (10k lin, GND / −5 V)', 'right')
    tag(d, u.p11, '+12 V  (+ C10 100 nF → GND)', 'right')
    tag(d, u.p10, 'R15 30k → [ENV] pin 2', 'right')
    tag(d, u.p9, 'curseur POT S (10k lin : bas GND, haut ← R25 15k ← +12 V ≈ 4,8 V)', 'right')

# ---------- VCA ----------
with schemdraw.Drawing(file='schematics/3_VCA.svg', show=False) as d:
    u = ic(d, 'U3', 'LM13700', [(1, 'IABC A'), (2, 'DIODE A'), (3, '+IN A'), (4, '−IN A'), (5, 'OUT A'), (6, 'V−'), (7, 'BUF IN A'), (8, 'BUF OUT A')],
           [(16, 'IABC B'), (15, 'DIODE B'), (14, '+IN B'), (13, '−IN B'), (12, 'OUT B'), (11, 'V+'), (10, 'BUF IN B'), (9, 'BUF OUT B')], at=(5, 0))
    d.add(elm.Label().at((u.p1[0]+3.0, u.p1[1]+1.4)).label('3 — VCA  (LM13700 SOIC-16 + TL072 + 1 PNP)', fontsize=15, halign="center"))
    tag(d, u.p1, '← collecteur Q1 (courant de contrôle)', 'left')
    tag(d, u.p2, 'non connectée', 'left')
    tag(d, u.p3, 'R26 100k ← [nœud SAW] ;  R27 470 Ω → GND', 'left')
    tag(d, u.p4, 'R28 470 Ω → GND', 'left')
    tag(d, u.p5, 'R29 22k → GND ;  → U4B + (pin 5)', 'left')
    tag(d, u.p6, '−12 V  (+ C11 100 nF → GND)', 'left')
    tag(d, u.p7, 'non connectée', 'left')
    tag(d, u.p8, 'non connectée', 'left')
    tag(d, u.p16, 'non connectée', 'right')
    tag(d, u.p15, 'non connectée', 'right')
    tag(d, u.p14, 'GND', 'right')
    tag(d, u.p13, 'GND', 'right')
    tag(d, u.p12, 'non connectée', 'right')
    tag(d, u.p11, '+12 V  (+ C12 100 nF → GND)', 'right')
    tag(d, u.p10, 'non connectée', 'right')
    tag(d, u.p9, 'non connectée', 'right')
print('ok')
