#!/usr/bin/env python3
"""Schéma KiCad de la carte principale, tiré de la carte routée : un symbole rectangulaire par pièce,
chaque broche reliée à son net par une étiquette (même principe que la façade du Sinecraft)."""
import json, os, uuid, re
import pcbnew
import design as D
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "out")
NS = uuid.UUID("706f6c79-7072-6f74-6f00-000000000001")
uid = lambda *k: str(uuid.uuid5(NS, "/".join(map(str, k))))
G = 2.54
snap = lambda v: round(round(v / 1.27) * 1.27, 4)
esc = lambda s: s.replace('"', '\\"')
b = pcbnew.LoadBoard(os.path.join(OUT, "polyproto-main.kicad_pcb"))
info = {p["ref"]: p for p in json.load(open(os.path.join(OUT, "parts.json")))}
NAMES = {"A1": {str(k): v for k, v in D.SEED_PINS.items()},
         "U1": {str(k): ("COM" if v == "MUX_SIG" else v) for k, v in D.MUX_PINS.items()},
         "U2": {"1": "A", "2": "K", "3": "NC", "4": "VO", "5": "GND", "6": "VCC"},
         "J1": {"1": "GND", "2": "VCC", "3": "SCL", "4": "SDA"}}
libs, inst, labels, nocon, insts = {}, [], [], [], []
x, y, rowh, X0, XMAX = 25.4, 30.48, 0, 25.4, 560
def key(r):
    pre = re.match(r"[A-Z]+", r).group(0)
    return (["A", "U", "J", "D", "R", "C", "SW", "RV"].index(pre) if pre in ["A", "U", "J", "D", "R", "C", "SW", "RV"] else 9, int(r[len(pre):]))
fps = sorted([f for f in b.GetFootprints() if not f.GetReference().startswith("H")], key=lambda f: key(f.GetReference()))
for fp in fps:
    ref = fp.GetReference()
    pads = {}
    for p in fp.Pads():
        if p.GetNumber():
            pads.setdefault(p.GetNumber(), p.GetNetname())
    pins = sorted(pads, key=lambda s: (int(s) if s.isdigit() else 999, s))
    names = NAMES.get(ref, {})
    n = len(pins)
    left, right = (pins[:1], pins[1:]) if n <= 2 else (pins[:(n + 1) // 2], pins[(n + 1) // 2:])
    if ref == "A1":
        left, right = pins[:20], pins[20:]
    rows = max(len(left), len(right))
    title = info[ref]["value"]
    w = 5.08 if n <= 2 else max(10.16, snap(max([len(names.get(p, p)) for p in pins] + [len(title)]) * 2 + 2.54))
    h = rows * G + G
    top = snap(h / 2)
    name = "".join(c if c.isalnum() else "_" for c in title) + f"_{n}p"
    pl, pinpos = [], {}
    for side, lst in (("L", left), ("R", right)):
        for i, p in enumerate(lst):
            py = snap(top - G - i * G)
            px = snap(-w / 2 - G) if side == "L" else snap(w / 2 + G)
            pinpos[p] = (px, py, side)
            pn = esc(names.get(p, p)) if n > 2 else "~"
            pl.append(f'      (pin passive line (at {px} {py} {0 if side == "L" else 180}) (length 2.54) (name "{pn}" (effects (font (size 1.016 1.016)))) (number "{esc(p)}" (effects (font (size 1.016 1.016)))))')
    if name not in libs:
        libs[name] = (f'    (symbol "PolyProto:{name}" (in_bom yes) (on_board yes)\n'
                      f'      (property "Reference" "{re.match(r"[A-Z]+", ref).group(0)}" (id 0) (at 0 {top + 1.27} 0) (effects (font (size 1.27 1.27))))\n'
                      f'      (property "Value" "{esc(title)}" (id 1) (at 0 {top - h - 1.27} 0) (effects (font (size 1.27 1.27))))\n'
                      f'      (property "Footprint" "" (id 2) (at 0 0 0) (effects (font (size 1.27 1.27)) hide))\n'
                      f'      (property "Datasheet" "" (id 3) (at 0 0 0) (effects (font (size 1.27 1.27)) hide))\n'
                      f'      (symbol "{name}_0_1"\n      (rectangle (start {-w / 2} {top}) (end {w / 2} {top - h}) (stroke (width 0.254) (type default) (color 0 0 0 0)) (fill (type background)))\n      )\n'
                      f'      (symbol "{name}_1_1"\n' + "\n".join(pl) + "\n      )\n    )")
    labw = max([len(v) for v in pads.values()] + [4]) * 1.1 + 5
    cw, ch = w + 2 * labw + 2 * G, h + 7.62
    if x + cw > XMAX:
        x, y, rowh = X0, y + rowh + 5.08, 0
    cx, cy = snap(x + cw / 2), snap(y + ch / 2)
    sid = uid("sym", ref)
    fpid = info[ref]["fp"]
    inst.append(f'  (symbol (lib_id "PolyProto:{name}") (at {cx} {cy} 0) (unit 1)\n    (in_bom {"no" if ref == "A1" else "yes"}) (on_board yes) (uuid {sid})\n'
                f'    (property "Reference" "{ref}" (id 0) (at {cx} {snap(cy - top - 1.27)} 0) (effects (font (size 1.27 1.27))))\n'
                f'    (property "Value" "{esc(title)}" (id 1) (at {cx} {snap(cy + top + 1.27)} 0) (effects (font (size 1.27 1.27))))\n'
                f'    (property "Footprint" "{fpid}" (id 2) (at {cx} {cy} 0) (effects (font (size 1.27 1.27)) hide))\n'
                f'    (property "Datasheet" "" (id 3) (at {cx} {cy} 0) (effects (font (size 1.27 1.27)) hide))\n'
                f'    (property "LCSC" "{info[ref]["lcsc"].rstrip("?")}" (id 4) (at {cx} {cy} 0) (effects (font (size 1.27 1.27)) hide))\n'
                + " ".join(f'(pin "{esc(p)}" (uuid {uid("pin", ref, p)}))' for p in pinpos) + "\n  )")
    insts.append(f'    (path "/{sid}" (reference "{ref}") (unit 1) (value "{esc(title)}") (footprint "{fpid}"))')
    for p, (px, py, side) in pinpos.items():
        ax, ay = snap(cx + px), snap(cy - py)
        net = pads[p]
        if net:
            labels.append(f'  (label "{esc(net)}" (at {ax} {ay} {180 if side == "L" else 0}) (effects (font (size 1.27 1.27)) (justify {"right" if side == "L" else "left"})) (uuid {uid("lab", ref, p)}))')
        else:
            nocon.append(f'  (no_connect (at {ax} {ay}) (uuid {uid("nc", ref, p)}))')
    x += cw
    rowh = max(rowh, ch)
note = ('  (text "PolyProto - carte principale v1. Genere depuis la carte routee : chaque broche est reliee a son net par une etiquette.\\n'
        'J1 : ecran OLED I2C (GND VCC SCL SDA). J2 : jack MIDI 3,5 mm TRS type A (1 pointe, 2 bague, 3 corps). J3 : jack LINE OUT 6,35 mm (1 signal, 2 masse)." '
        f'(at 25.4 15.24 0) (effects (font (size 2 2)) (justify left bottom)) (uuid {uid("note")}))')
out = ['(kicad_sch (version 20211123) (generator polyproto)', f'  (uuid {uid("sheet")})', '  (paper "A2")',
       '  (title_block (title "PolyProto - carte principale") (rev "1"))', '  (lib_symbols'] + list(libs.values()) + ['  )', note]
out += inst + labels + nocon + ['  (sheet_instances (path "/" (page "1")))', '  (symbol_instances'] + insts + ['  )\n)']
open(os.path.join(OUT, "polyproto-main.kicad_sch"), "w").write("\n".join(out) + "\n")
print("symboles", len(inst), "etiquettes", len(labels), "non connectees", len(nocon))
