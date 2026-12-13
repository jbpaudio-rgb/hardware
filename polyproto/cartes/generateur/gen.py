#!/usr/bin/env python3
"""Génère les deux cartes du PolyProto avec l'API pcbnew de KiCad 7 :
  facade : PCB de façade (trous, fenêtre de l'écran, inscriptions), sans composant
  main   : carte principale (potentiomètres, boutons, écran, Seed, mux, MIDI, sortie audio), routée par Freerouting
Usage : python3 gen.py [facade|main-place|main-import]"""
import math, os, sys, subprocess
import pcbnew
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
import design as D
from sexpr import parse, find, first

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "out")
LIB = "/usr/share/kicad/footprints"
OWN = os.path.join(OUT, "PolyProto.pretty")
OX, OY = D.OFFSET
FONT = FontProperties(fname="/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf")
mm = lambda v: pcbnew.FromMM(float(v))


def P(x, y):
    return pcbnew.VECTOR2I(mm(x + OX), mm(y + OY))


# ---------------------------------------------------------------- dessin
def seg(b, a, c, layer, w=0.15):
    s = pcbnew.PCB_SHAPE(b)
    s.SetShape(pcbnew.SHAPE_T_SEGMENT)
    s.SetStart(P(*a)); s.SetEnd(P(*c)); s.SetLayer(layer); s.SetWidth(mm(w))
    b.Add(s)


def circle(b, c, r, layer, w=0.15, fill=False):
    s = pcbnew.PCB_SHAPE(b)
    s.SetShape(pcbnew.SHAPE_T_CIRCLE)
    s.SetCenter(P(*c)); s.SetEnd(P(c[0] + r, c[1])); s.SetLayer(layer); s.SetWidth(mm(w)); s.SetFilled(fill)
    b.Add(s)


def rrect_cut(b, c, w, h, r, layer):
    """Rectangle à coins arrondis (contour), pour une découpe."""
    x0, y0, x1, y1 = c[0] - w / 2, c[1] - h / 2, c[0] + w / 2, c[1] + h / 2
    seg(b, (x0 + r, y0), (x1 - r, y0), layer, .1); seg(b, (x1, y0 + r), (x1, y1 - r), layer, .1)
    seg(b, (x1 - r, y1), (x0 + r, y1), layer, .1); seg(b, (x0, y1 - r), (x0, y0 + r), layer, .1)
    for cx, cy, a0 in ((x1 - r, y0 + r, -90), (x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180)):
        s = pcbnew.PCB_SHAPE(b)
        s.SetShape(pcbnew.SHAPE_T_ARC)
        s.SetCenter(P(cx, cy))
        s.SetStart(P(cx + r * math.cos(math.radians(a0)), cy + r * math.sin(math.radians(a0))))
        s.SetArcAngleAndEnd(pcbnew.EDA_ANGLE(90, pcbnew.DEGREES_T), True)
        s.SetLayer(layer); s.SetWidth(mm(.1))
        b.Add(s)


def inside(pt, poly):
    x, y = pt; c = False
    for i in range(len(poly)):
        (x1, y1), (x2, y2) = poly[i], poly[(i + 1) % len(poly)]
        if (y1 > y) != (y2 > y) and x < x1 + (y - y1) * (x2 - x1) / (y2 - y1):
            c = not c
    return c


def polys(b, loops, layers):
    """Boucles fermées (mm façade) -> polygones pleins, les boucles contenues dans une autre deviennent des trous."""
    outers = [l for l in loops if sum(inside(l[0], m) for m in loops if m is not l) % 2 == 0]
    for o in outers:
        holes = [l for l in loops if l is not o and inside(l[0], o) and l not in outers]
        for layer in layers:
            ps = pcbnew.SHAPE_POLY_SET()
            k = ps.NewOutline()
            for x, y in o:
                ps.Append(mm(x + OX), mm(y + OY), k)
            for h in holes:
                hk = ps.NewHole(k)
                for x, y in h:
                    ps.Append(mm(x + OX), mm(y + OY), k, hk)
            s = pcbnew.PCB_SHAPE(b)
            s.SetShape(pcbnew.SHAPE_T_POLY)
            s.SetPolyShape(ps); s.SetFilled(True); s.SetWidth(0); s.SetLayer(layer)
            b.Add(s)


def text(b, s, x, base, size, layers, align="c"):
    """Texte en DejaVu Sans Condensed Bold, converti en polygones (comme les inscriptions du Sinecraft)."""
    tp = TextPath((0, 0), s, size=size, prop=FONT)
    ext = tp.get_extents()
    dx = x - ext.x0 - (ext.width / 2 if align == "c" else 0)
    loops = []
    for l in tp.to_polygons(closed_only=True):
        if len(l) < 3:
            continue
        pts = [(px + dx, base - py) for px, py in l]
        if pts[0] == pts[-1]:
            pts = pts[:-1]
        loops.append(pts)
    polys(b, loops, layers)


PIX = {"P": ["####.", "#...#", "#...#", "####.", "#....", "#....", "#...."],
       "O": [".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
       "L": ["#....", "#....", "#....", "#....", "#....", "#....", "#####"],
       "Y": ["#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."],
       "R": ["####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"],
       "T": ["#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."]}


def pixel_word(b, word, c, px, layers):
    rows = [""] * 7
    for i, ch in enumerate(word):
        for r in range(7):
            rows[r] += ("." if i else "") + PIX[ch][r]
    W = len(rows[0])
    x0, y0 = c[0] - W * px / 2, c[1] - 3.5 * px
    for r, row in enumerate(rows):   # une bande par suite de pixels allumés
        q = 0
        while q < W:
            if row[q] == "#":
                s = q
                while q < W and row[q] == "#":
                    q += 1
                a, z = x0 + s * px, x0 + q * px
                polys(b, [[(a, y0 + r * px), (z, y0 + r * px), (z, y0 + (r + 1) * px), (a, y0 + (r + 1) * px)]], layers)
            else:
                q += 1


def outline(b, pts):
    for a, c in zip(pts, pts[1:] + pts[:1]):
        seg(b, a, c, pcbnew.Edge_Cuts, .1)


def setup(b, track=.3, clear=.2):
    ds = b.GetDesignSettings()
    ds.SetCopperLayerCount(2)
    nc = ds.m_NetSettings.m_DefaultNetClass
    nc.SetTrackWidth(mm(track)); nc.SetClearance(mm(clear)); nc.SetViaDiameter(mm(.6)); nc.SetViaDrill(mm(.3))
    ds.m_TrackMinWidth = mm(.15); ds.m_ViasMinSize = mm(.5); ds.m_MinThroughDrill = mm(.3)


# ---------------------------------------------------------------- façade
def facade():
    b = pcbnew.NewBoard(os.path.join(OUT, "polyproto-facade.kicad_pcb"))
    setup(b)
    outline(b, [(0, 0), (D.PW, 0), (D.PW, D.PD), (0, D.PD)])
    white = [pcbnew.F_SilkS]
    gold = white                                  # v1 : tout en sérigraphie blanche (plus de cuivre nu, finition au choix)
    for px, py, label, net, r in D.KNOBS:
        c = (D.mx(px), D.mz(py))
        circle(b, c, D.POT_HOLE / 2, pcbnew.Edge_Cuts, .1)
        text(b, label, c[0], c[1] + (r + 4.6 if label != "CUTOFF" else D.CUTOFF_RING + 5.2), 3.5, white)
    for px, py, net, label in D.BUTTONS:
        c = (D.mx(px), D.mz(py))
        circle(b, c, D.BTN_HOLE / 2, pcbnew.Edge_Cuts, .1)
        if label:
            text(b, label, c[0], c[1] + 9, 3.5, white)
    for px, py, t, al in D.TITLES:
        if al == "l":
            text(b, t, D.mx(px), D.mz(py) - 13.5, 3.3, gold, "l")
        else:
            text(b, t, D.mx(px), D.mz(py) - 13.5, 3.3, gold, "c")
    # flèches de la croix, gravées à côté des boutons
    for (px, py, net, _), ang in zip(D.BUTTONS[:4], (90, -90, 180, 0)):
        c = (D.mx(px), D.mz(py))
        a = math.radians(ang)
        tip = (c[0] + 5.6 * math.cos(a), c[1] - 5.6 * math.sin(a))
        base = (c[0] + 4.6 * math.cos(a), c[1] - 4.6 * math.sin(a))
        nx, ny = -math.sin(a) * .7, -math.cos(a) * .7
        polys(b, [[tip, (base[0] + nx, base[1] + ny), (base[0] - nx, base[1] - ny)]], white)
    rrect_cut(b, D.OLED_C, D.OLED_WIN[0], D.OLED_WIN[1], 1.0, pcbnew.Edge_Cuts)
    pixel_word(b, "POLYPROTO", D.NAME_C, .75, gold)
    cut = next(k for k in D.KNOBS if k[2] == "CUTOFF")
    circle(b, (D.mx(cut[0]), D.mz(cut[1])), D.CUTOFF_RING, pcbnew.F_SilkS, .6)
    seg(b, *D.DIVIDER, pcbnew.F_SilkS, .3)
    for c in D.STANDOFFS:
        circle(b, c, 1.6, pcbnew.Edge_Cuts, .1)
    for c in D.MOUNT:
        circle(b, c, 1.6, pcbnew.Edge_Cuts, .1)
        circle(b, c, 2.2, pcbnew.F_SilkS, .8)
    # cuivre plein au dos, caché sous le vernis : rigidité, et le contour de la carte est sans ambiguïté pour les visionneuses
    z = pcbnew.ZONE(b)
    z.SetLayer(pcbnew.B_Cu); z.SetLocalClearance(mm(.5)); z.SetMinThickness(mm(.25))
    o = z.Outline(); o.NewOutline()
    for x, y in [(0, 0), (D.PW, 0), (D.PW, D.PD), (0, D.PD)]:
        o.Append(mm(x + OX), mm(y + OY))
    b.Add(z)
    pcbnew.ZONE_FILLER(b).Fill(b.Zones())
    t = pcbnew.PCB_TEXT(b)
    t.SetText("PolyProto - facade v1"); t.SetLayer(pcbnew.B_SilkS); t.SetPosition(P(D.PW / 2, D.PD - 6))
    t.SetTextSize(pcbnew.VECTOR2I(mm(1.5), mm(1.5))); t.SetMirrored(True)
    b.Add(t)
    pcbnew.SaveBoard(os.path.join(OUT, "polyproto-facade.kicad_pcb"), b)
    print("facade ok")


# ---------------------------------------------------------------- carte principale
def seed_footprint():
    """Deux barrettes femelles 1 x 20 au pas de 2,54, écartées de 15,24 mm (Daisy Seed, vue de dessus, USB en haut)."""
    os.makedirs(OWN, exist_ok=True)
    pads = []
    for n in range(1, 41):
        if n <= 20:
            x, y = 0, (n - 1) * 2.54
        else:
            x, y = 15.24, (40 - n) * 2.54
        shape = "rect" if n == 1 else "circle"
        pads.append(f'  (pad "{n}" thru_hole {shape} (at {x} {y}) (size 1.7 1.7) (drill 1.0) (layers "*.Cu" "*.Mask"))')
    L = ['(footprint "DaisySeed_Socket" (version 20221018) (generator polyproto) (layer "F.Cu")',
         '  (descr "Daisy Seed sur deux barrettes femelles 1x20, 2.54 mm, rangées à 15.24 mm")',
         '  (attr through_hole)',
         '  (fp_text reference "REF**" (at 7.62 -4) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))',
         '  (fp_text value "Daisy Seed" (at 7.62 50.5) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))',
         '  (fp_text user "USB" (at 7.62 -1.5) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))',
         '  (fp_rect (start -1.38 -3.5) (end 16.62 47.76) (layer "F.SilkS") (width 0.15) (fill none))',
         '  (fp_rect (start -1.6 -3.7) (end 16.84 47.96) (layer "F.CrtYd") (width 0.05) (fill none))']
    L += pads + [")"]
    open(os.path.join(OWN, "DaisySeed_Socket.kicad_mod"), "w").write("\n".join(L) + "\n")


parts = []   # (ref, valeur, empreinte, lcsc, couche) pour la BOM / CPL


def place(b, nets, ref, lib, name, value, x, y, rot, pads, back=False, lcsc=""):
    fp = pcbnew.FootprintLoad(lib, name)
    fp.SetReference(ref); fp.SetValue(value)
    fp.SetPosition(P(x, y)); fp.SetOrientationDegrees(rot)
    b.Add(fp)
    if back:
        fp.Flip(fp.GetPosition(), False)
    for pad in fp.Pads():
        n = pads.get(pad.GetNumber())
        if n:
            if n not in nets:
                ni = pcbnew.NETINFO_ITEM(b, n)
                b.Add(ni)
                nets[n] = ni
            pad.SetNet(nets[n])
    parts.append(dict(ref=ref, value=value, fp=f"{os.path.basename(lib).replace('.pretty', '')}:{name}", lcsc=lcsc,
                      side="bottom" if back else "top", fpobj=fp, pads=pads))
    return fp


def fp_offset(lib, name, rot, anchor):
    """Décalage à donner à l'origine de l'empreinte pour que son point `anchor` (coord. empreinte) tombe au bon endroit."""
    a = math.radians(rot)
    ax, ay = anchor
    return ax * math.cos(a) + ay * math.sin(a), -ax * math.sin(a) + ay * math.cos(a)


LC = {"100nF": "C14663", "10k": "C25804", "470R": "C23179", "220R": "C22962", "47k": "C25819", "10uF": "C15850",
      "1N4148W": "C81598", "CD74HC4067SM96": "C98457", "H11L1SR2M": "C20082", "RK09L1140A5L": "C7419101",
      "KH-6X6X13H-TJ": "C2837523", "B3B-PH-K-S": "C131339", "B2B-PH-K-S": "C131337", "PM2.54-1*20": "C5224030",
      "2.54-1*4": "C5116483"}


def main_place():
    seed_footprint()
    path = os.path.join(OUT, "polyproto-main.kicad_pcb")
    b = pcbnew.NewBoard(path)
    setup(b, .3, .2)
    outline(b, D.MAIN_OUTLINE)
    nets = {}
    lib = lambda n: f"{LIB}/{n}.pretty"
    # potentiomètres Alps RK09L à bague M9 : axe au centre du trou de la façade (empreinte : axe en (7.5, 2.5))
    mux_in = {n: f"I{k}" for k, n in enumerate(D.MUX_ORDER)}
    for k, (px, py, label, net, r) in enumerate(D.KNOBS):
        cx, cy = D.mx(px), D.mz(py)
        place(b, nets, f"RV{k + 1}", lib("Potentiometer_THT"), "Potentiometer_Alps_RK09L_Single_Vertical",
              "RK09L1140A5L", cx - 7.5, cy - 2.5, 0, {"1": "GND", "2": net, "3": "+3V3A", "MP": "GND"},
              lcsc=LC["RK09L1140A5L"])
    # boutons 6 x 6 mm, tige de 13 mm : centre en (3.25, 2.25)
    for k, (px, py, net, label) in enumerate(D.BUTTONS):
        cx, cy = D.mx(px), D.mz(py)
        place(b, nets, f"SW{k + 1}", lib("Button_Switch_THT"), "SW_PUSH_6mm_H13mm", "KH-6X6X13H-TJ",
              cx - 3.25, cy - 2.25, 0, {"1": net, "2": "GND"}, lcsc=LC["KH-6X6X13H-TJ"])
    # écran OLED 0,96" I2C sur barrette 4 broches (GND VCC SCL SDA), le long du bord haut du module
    ox, oy = D.OLED_C
    place(b, nets, "J1", lib("Connector_PinHeader_2.54mm"), "PinHeader_1x04_P2.54mm_Vertical", "2.54-1*4",
          ox - 3.81, oy - 12.2, 90, {"1": "GND", "2": "+3V3D", "3": "I2C_SCL", "4": "I2C_SDA"}, lcsc=LC["2.54-1*4"])
    # Daisy Seed 3 sous la carte, dans la colonne de gauche, USB-C au bord arrière (sortie directe par le mur du boîtier)
    sx, sy = D.SEED_AT
    seed_pads = {str(n): v for n, v in D.SEED_NETS.items()}
    fp = place(b, nets, "A1", OWN, "DaisySeed_Socket", "Daisy Seed", 0, 0, 0, seed_pads, back=False, lcsc="")
    fp.Flip(fp.GetPosition(), True)     # dessous, miroir gauche-droite : l'USB reste vers l'arrière
    xs = sorted({p.GetPosition().x for p in fp.Pads()})
    ys = sorted({p.GetPosition().y for p in fp.Pads()})
    fp.Move(pcbnew.VECTOR2I(mm(sx + OX) - (xs[0] + xs[-1]) // 2, mm(sy + OY) - ys[0]))
    seedpads = {(p.GetPosition().x, p.GetPosition().y): (p.GetNumber(), p.GetNetname()) for p in fp.Pads()}
    bb = fp.GetBoundingBox(False, False)
    b.Remove(fp); parts.pop()
    cols = {}
    for (x, y), (n, net) in seedpads.items():
        cols.setdefault(x, []).append((y, n, net))
    for k, (x, col) in enumerate(sorted(cols.items())):
        col.sort()
        ref = f"J{4 + k}"
        sk = pcbnew.FootprintLoad(f"{LIB}/Connector_PinSocket_2.54mm.pretty", "PinSocket_1x20_P2.54mm_Vertical")
        sk.SetReference(ref); sk.SetValue("PM2.54-1*20")
        b.Add(sk)
        sk.Flip(sk.GetPosition(), True)     # dessous ; broches le long de +y
        p1 = next(p for p in sk.Pads() if p.GetNumber() == "1").GetPosition()
        sk.Move(pcbnew.VECTOR2I(x - p1.x, col[0][0] - p1.y))
        pads = {}
        for p in sk.Pads():
            q = p.GetPosition()
            n, net = seedpads[min(seedpads, key=lambda k2: abs(k2[0] - q.x) + abs(k2[1] - q.y))]
            if net:
                p.SetNet(nets[net]); pads[p.GetNumber()] = net
        parts.append(dict(ref=ref, value="PM2.54-1*20", fp="Connector_PinSocket_2.54mm:PinSocket_1x20_P2.54mm_Vertical",
                          lcsc=LC["PM2.54-1*20"], side="bottom", pads=pads))
    t = pcbnew.PCB_TEXT(b)
    t.SetText("DAISY SEED 3 - USB-C ->"); t.SetLayer(pcbnew.B_SilkS); t.SetMirrored(True); t.SetTextAngleDegrees(90)
    t.SetPosition(pcbnew.VECTOR2I(bb.GetCenter().x, bb.GetCenter().y)); t.SetTextSize(pcbnew.VECTOR2I(mm(1.5), mm(1.5)))
    b.Add(t)
    for k, (hx, hy) in enumerate(D.STANDOFFS):
        place(b, nets, f"H{k + 1}", f"{LIB}/MountingHole.pretty", "MountingHole_3.2mm_M3", "M3", hx, hy, 0, {})
        parts.pop()
    # mux CD74HC4067
    mux = {str(p): (n if n not in ("/E", "GND", "VCC") else None) for p, n in D.MUX_PINS.items()}
    inv = {v: k for k, v in mux_in.items()}
    mp = {}
    for p, n in D.MUX_PINS.items():
        if n.startswith("I"):
            mp[str(p)] = inv[n]
        elif n.startswith("S"):
            mp[str(p)] = "MUX_" + n
        elif n == "MUX_SIG":
            mp[str(p)] = "MUX_SIG"
        elif n in ("/E", "GND"):
            mp[str(p)] = "GND"
        elif n == "VCC":
            mp[str(p)] = "+3V3A"
    mx_, my_ = D.MUX_AT
    place(b, nets, "U1", lib("Package_SO"), "SSOP-24_5.3x8.2mm_P0.65mm", "CD74HC4067SM96", mx_, my_, 90, mp,
          lcsc=LC["CD74HC4067SM96"])
    place(b, nets, "C1", lib("Capacitor_SMD"), "C_0603_1608Metric", "100nF", mx_ + 7, my_, 90,
          {"1": "+3V3A", "2": "GND"}, lcsc=LC["100nF"])
    # MIDI IN : jack 3,5 mm TRS type A sur le panneau arrière, câble vers J2 (1 pointe, 2 bague, 3 corps)
    jx, jy = 150.0, 7.0
    place(b, nets, "J2", lib("Connector_JST"), "JST_PH_B3B-PH-K_1x03_P2.00mm_Vertical", "B3B-PH-K-S",
          jx, jy, 0, {"1": "MIDI_TIP", "2": "MIDI_RING", "3": "GND"}, lcsc=LC["B3B-PH-K-S"])
    place(b, nets, "R1", lib("Resistor_SMD"), "R_0603_1608Metric", "220R", jx + 9, jy - 1, 0,
          {"1": "MIDI_RING", "2": "MIDI_A"}, lcsc=LC["220R"])
    place(b, nets, "D1", lib("Diode_SMD"), "D_SOD-123", "1N4148W", jx + 9, jy + 2.5, 0,
          {"1": "MIDI_A", "2": "MIDI_TIP"}, lcsc=LC["1N4148W"])
    place(b, nets, "U2", lib("Package_DIP"), "SMDIP-6_W9.53mm", "H11L1SR2M", jx + 20, jy + 2, 0,
          {"1": "MIDI_A", "2": "MIDI_TIP", "4": "MIDI_RX", "5": "GND", "6": "+3V3D"}, lcsc=LC["H11L1SR2M"])
    place(b, nets, "R2", lib("Resistor_SMD"), "R_0603_1608Metric", "470R", jx + 30, jy - 1, 0,
          {"1": "MIDI_RX", "2": "+3V3D"}, lcsc=LC["470R"])
    place(b, nets, "C2", lib("Capacitor_SMD"), "C_0603_1608Metric", "100nF", jx + 30, jy + 2, 0,
          {"1": "+3V3D", "2": "GND"}, lcsc=LC["100nF"])
    # LINE OUT : jack 6,35 mm sur le panneau arrière, câble vers J3 (1 signal, 2 masse)
    ax, ay = 110.0, 7.0
    place(b, nets, "J3", lib("Connector_JST"), "JST_PH_B2B-PH-K_1x02_P2.00mm_Vertical", "B2B-PH-K-S",
          ax, ay, 0, {"1": "LINE_OUT", "2": "GND"}, lcsc=LC["B2B-PH-K-S"])
    place(b, nets, "C3", lib("Capacitor_SMD"), "C_0805_2012Metric", "10uF", ax - 8, ay, 0,
          {"1": "AUDIO_L", "2": "LINE_OUT"}, lcsc=LC["10uF"])
    place(b, nets, "R3", lib("Resistor_SMD"), "R_0603_1608Metric", "47k", ax - 8, ay + 3, 0,
          {"1": "LINE_OUT", "2": "GND"}, lcsc=LC["47k"])
    # repères
    t = pcbnew.PCB_TEXT(b)
    t.SetText("PolyProto - carte principale v1"); t.SetLayer(pcbnew.F_SilkS); t.SetPosition(P(88, 141))
    t.SetTextSize(pcbnew.VECTOR2I(mm(1.5), mm(1.5)))
    b.Add(t)
    pcbnew.SaveBoard(path, b)
    import json
    json.dump([{k: v for k, v in p.items() if k != "fpobj"} for p in parts if not p["ref"].startswith("H")], open(os.path.join(OUT, "parts.json"), "w"), indent=1)
    ok = pcbnew.ExportSpecctraDSN(b, os.path.join(OUT, "main.dsn"))
    print("main placed, dsn", ok, "nets", len(nets))


def read_ses(path):
    t = parse(open(path).read())
    routes = first(t, "routes")
    res = first(routes, "resolution")
    scale = 1000.0 * float(res[2])
    segs, vias = [], []
    for net in find(first(routes, "network_out"), "net"):
        name = str(net[1])
        for w in find(net, "wire"):
            p = first(w, "path")
            lay, width = str(p[1]), float(p[2]) / scale
            c = [float(v) / scale for v in p[3:] if not isinstance(v, list)]
            pts = [(c[i], -c[i + 1]) for i in range(0, len(c) - 1, 2)]
            for a, z in zip(pts, pts[1:]):
                segs.append((name, lay, width, a, z))
        for v in find(net, "via"):
            vias.append((name, float(v[2]) / scale, -float(v[3]) / scale))
    return segs, vias


def main_import():
    path = os.path.join(OUT, "polyproto-main.kicad_pcb")
    b = pcbnew.LoadBoard(path)
    segs, vias = read_ses(os.path.join(OUT, "main.ses"))
    nets = {n: b.FindNet(n) for n in set(s[0] for s in segs) | set(v[0] for v in vias)}
    L = {"F.Cu": pcbnew.F_Cu, "B.Cu": pcbnew.B_Cu}
    for name, lay, w, a, z in segs:
        t = pcbnew.PCB_TRACK(b)
        t.SetStart(pcbnew.VECTOR2I(mm(a[0]), mm(a[1]))); t.SetEnd(pcbnew.VECTOR2I(mm(z[0]), mm(z[1])))
        t.SetWidth(mm(w)); t.SetLayer(L[lay]); t.SetNet(nets[name])
        b.Add(t)
    for name, x, y in vias:
        v = pcbnew.PCB_VIA(b)
        v.SetPosition(pcbnew.VECTOR2I(mm(x), mm(y))); v.SetWidth(mm(.6)); v.SetDrill(mm(.3)); v.SetNet(nets[name])
        b.Add(v)
    gnd = b.FindNet("GND")
    for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
        z = pcbnew.ZONE(b)
        z.SetLayer(layer); z.SetNetCode(gnd.GetNetCode()); z.SetLocalClearance(mm(.3))
        z.SetMinThickness(mm(.25)); z.SetPadConnection(pcbnew.ZONE_CONNECTION_FULL)
        o = z.Outline(); o.NewOutline()
        for x, y in D.MAIN_OUTLINE:
            o.Append(mm(x + OX), mm(y + OY))
        b.Add(z)
    pcbnew.ZONE_FILLER(b).Fill(b.Zones())
    import json
    lib_of = {p["ref"]: p["fp"] for p in json.load(open(os.path.join(OUT, "parts.json")))}
    for fp in b.GetFootprints():   # bibliothèques standard de KiCad, et PolyProto pour la Seed
        lib, name = lib_of.get(fp.GetReference(), "MountingHole:MountingHole_3.2mm_M3").split(":")
        fp.SetFPID(pcbnew.LIB_ID(lib, name))
    pcbnew.SaveBoard(path, b)
    print("routes", len(segs), "vias", len(vias))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    step = sys.argv[1] if len(sys.argv) > 1 else "facade"
    {"facade": facade, "main-place": main_place, "main-import": main_import}[step]()
