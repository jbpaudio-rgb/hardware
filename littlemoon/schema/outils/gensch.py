# Writes the Little Moon schematic: a root sheet + one sub-sheet per block, global labels on every pin.
# KiCad 7 format (20230121) so it can be checked with kicad-cli 7 and opens as-is in KiCad 8.
import json, sys, uuid, re, csv, os
OUT = sys.argv[1] if len(sys.argv) > 1 else "/home/claude/moon/out"
PROJ = "octavio-little-moon"
P = json.load(open(f"{OUT}/netlist.json"))
def U(): return str(uuid.uuid4())
def q(s): return '"' + str(s).replace('\\', '\\\\').replace('"', '\\"') + '"'
def f(v):
    s = f"{v:.4f}".rstrip('0').rstrip('.')
    return "0" if s in ("-0", "") else s
G = 2.54
SYM = {}
def box(name, left, right, width, names=True):
    n = max(len(left), len(right), 1); H = (n + 1) * G; top = H / 2; pins = []
    for i, (num, nm) in enumerate(left): pins.append((num, nm, -(width / 2 + G), top - G * (i + 1), 0))
    for i, (num, nm) in enumerate(right): pins.append((num, nm, (width / 2 + G), top - G * (i + 1), 180))
    SYM[name] = dict(W=width, H=H, pins=pins, names=names)
box("R", [("1", "~")], [("2", "~")], 5.08, False)
box("C", [("1", "~")], [("2", "~")], 5.08, False)
box("L", [("1", "~")], [("2", "~")], 5.08, False)
box("FUSE", [("1", "~")], [("2", "~")], 5.08, False)
box("D", [("2", "A")], [("1", "K")], 5.08)
box("NPN", [("1", "B")], [("3", "C"), ("2", "E")], 5.08)
box("JFET", [("3", "G")], [("1", "D"), ("2", "S")], 5.08)
box("DUALNPN", [("2", "B1"), ("5", "B2")], [("6", "C1"), ("1", "E1"), ("3", "C2"), ("4", "E2")], 7.62)
box("TL074", [("3", "+A"), ("2", "-A"), ("5", "+B"), ("6", "-B"), ("10", "+C"), ("9", "-C"), ("12", "+D"), ("13", "-D")],
    [("1", "OA"), ("7", "OB"), ("8", "OC"), ("14", "OD"), ("4", "V+"), ("11", "V-")], 10.16)
box("TL072", [("3", "+A"), ("2", "-A"), ("5", "+B"), ("6", "-B")], [("1", "OA"), ("7", "OB"), ("8", "V+"), ("4", "V-")], 10.16)
box("LM13700", [("3", "+IN1"), ("4", "-IN1"), ("1", "IABC1"), ("2", "DB1"), ("7", "BIN1"), ("14", "+IN2"), ("13", "-IN2"), ("16", "IABC2"), ("15", "DB2"), ("10", "BIN2")],
    [("5", "OUT1"), ("8", "BOUT1"), ("12", "OUT2"), ("9", "BOUT2"), ("11", "V+"), ("6", "V-")], 10.16)
box("CD4013", [("5", "D1"), ("3", "CLK1"), ("4", "R1"), ("6", "S1"), ("9", "D2"), ("11", "CLK2"), ("10", "R2"), ("8", "S2")],
    [("1", "Q1"), ("2", "~Q1"), ("13", "Q2"), ("12", "~Q2"), ("14", "VDD"), ("7", "VSS")], 10.16)
box("CD4066", [("1", "A1"), ("13", "CA"), ("3", "B1"), ("5", "CB"), ("8", "C1"), ("6", "CC"), ("11", "D1"), ("12", "CD")],
    [("2", "A2"), ("4", "B2"), ("9", "C2"), ("10", "D2"), ("14", "VDD"), ("7", "VSS")], 10.16)
box("POT", [("1", "CCW"), ("3", "CW")], [("2", "W")], 7.62)
box("TRIM", [("1", "1"), ("3", "3")], [("2", "W")], 7.62)
box("RANGE", [("C", "C")], [(str(i), str(i)) for i in range(1, 9)], 7.62)
box("TOG3", [("C", "C")], [("1", "UP"), ("2", "MID"), ("3", "DOWN")], 7.62)
box("SPDT", [("2", "COM")], [("1", "1"), ("3", "3")], 7.62)
box("DPDT", [("2", "COM A"), ("5", "COM B")], [("1", "A1"), ("3", "A3"), ("4", "B1"), ("6", "B3")], 10.16)
box("JACKTRS", [("T", "T"), ("R", "R"), ("S", "S")], [], 7.62)
box("IDC16", [(str(i), str(i)) for i in range(1, 17, 2)], [(str(i), str(i)) for i in range(2, 17, 2)], 7.62)
box("TACT", [("1", "1"), ("2", "2")], [("3", "3"), ("4", "4")], 7.62)
box("CONN3", [("1", "1"), ("2", "2"), ("3", "3")], [], 7.62)
box("BAT54S", [("1", "A1"), ("2", "K2")], [("3", "COM")], 7.62)
box("MCP4822", [("2", "~CS"), ("3", "SCK"), ("4", "SDI"), ("5", "~LDAC")], [("8", "VOUTA"), ("6", "VOUTB"), ("1", "VDD"), ("7", "VSS")], 10.16)
box("FLASH", [("1", "~CS"), ("6", "CLK"), ("5", "IO0"), ("2", "IO1"), ("3", "IO2"), ("7", "IO3")], [("8", "VCC"), ("4", "GND")], 10.16)
box("XTAL4", [("1", "X1"), ("3", "X2")], [("2", "GND"), ("4", "GND")], 7.62)
box("OPTO", [("1", "A"), ("2", "K")], [("4", "VO"), ("6", "VCC"), ("5", "GND")], 7.62)
box("ESD", [("1", "IO1"), ("3", "IO2")], [("5", "VBUS"), ("2", "GND"), ("4", "IO2b"), ("6", "IO1b")], 7.62)
box("MT3608", [("5", "IN"), ("4", "EN"), ("3", "FB")], [("1", "SW"), ("2", "GND"), ("6", "NC")], 7.62)
box("LDO", [("1", "IN")], [("3", "OUT"), ("2", "GND")], 7.62)
box("LDO79", [("2", "IN")], [("3", "OUT"), ("1", "GND")], 7.62)
box("LDO3", [("3", "IN")], [("2", "OUT"), ("1", "GND")], 7.62)
usbp = [("A4", "VBUS"), ("A9", "VBUS"), ("B4", "VBUS"), ("B9", "VBUS"), ("A5", "CC1"), ("B5", "CC2"), ("A6", "D+"), ("B6", "D+"), ("A7", "D-"), ("B7", "D-")]
box("USBC", usbp, [("A8", "SBU1"), ("B8", "SBU2"), ("A1", "GND"), ("A12", "GND"), ("B1", "GND"), ("B12", "GND"), ("S1", "SHIELD")], 10.16)
rp_l = [("2", "GPIO0"), ("3", "GPIO1"), ("4", "GPIO2"), ("5", "GPIO3"), ("6", "GPIO4"), ("7", "GPIO5"), ("8", "GPIO6"), ("9", "GPIO7"),
        ("11", "GPIO8"), ("12", "GPIO9"), ("13", "GPIO10"), ("14", "GPIO11"), ("15", "GPIO12"), ("16", "GPIO13"), ("17", "GPIO14"), ("18", "GPIO15"),
        ("27", "GPIO16"), ("28", "GPIO17"), ("29", "GPIO18"), ("30", "GPIO19"), ("31", "GPIO20"), ("32", "GPIO21"), ("34", "GPIO22"), ("35", "GPIO23"),
        ("36", "GPIO24"), ("37", "GPIO25"), ("38", "GPIO26/ADC0"), ("39", "GPIO27/ADC1"), ("40", "GPIO28/ADC2"), ("41", "GPIO29/ADC3")]
rp_r = [("1", "IOVDD"), ("10", "IOVDD"), ("22", "IOVDD"), ("33", "IOVDD"), ("42", "IOVDD"), ("49", "IOVDD"), ("44", "VREG_IN"), ("45", "VREG_VOUT"),
        ("23", "DVDD"), ("50", "DVDD"), ("43", "ADC_AVDD"), ("48", "USB_VDD"), ("46", "USB_DM"), ("47", "USB_DP"), ("20", "XIN"), ("21", "XOUT"),
        ("26", "RUN"), ("24", "SWCLK"), ("25", "SWDIO"), ("19", "TESTEN"), ("51", "QSPI_SD3"), ("52", "QSPI_SCLK"), ("53", "QSPI_SD0"),
        ("54", "QSPI_SD2"), ("55", "QSPI_SD1"), ("56", "QSPI_SS"), ("57", "GND")]
box("RP2040", rp_l, rp_r, 20.32)

def sym_def(name, prefix=""):
    s = SYM[name]; W, H = s["W"], s["H"]
    full = (prefix + ":" if prefix else "") + name
    out = [f'(symbol {q(full)} (pin_names (offset 0.508){"" if s["names"] else " hide"}){"" if s["names"] else " (pin_numbers hide)"} (in_bom yes) (on_board yes)',
           f'  (property "Reference" "X" (at 0 {f(H/2 + 1.27)} 0) (effects (font (size 1.27 1.27))))',
           f'  (property "Value" {q(name)} (at 0 {f(-H/2 - 1.27)} 0) (effects (font (size 1.27 1.27))))',
           f'  (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))',
           f'  (property "Datasheet" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))',
           f'  (symbol "{name}_0_1" (rectangle (start {f(-W/2)} {f(H/2)}) (end {f(W/2)} {f(-H/2)}) (stroke (width 0.254) (type default)) (fill (type background))))',
           f'  (symbol "{name}_1_1"']
    for (num, nm, x, y, ang) in s["pins"]:
        out.append(f'    (pin passive line (at {f(x)} {f(y)} {ang}) (length 2.54) (name {q(nm)} (effects (font (size 1.0 1.0)))) (number {q(num)} (effects (font (size 1.0 1.0)))))')
    out += ["  )", ")"]
    return "\n".join(out)

lib = ['(kicad_symbol_lib (version 20220914) (generator octavio_gen)']
for k in SYM: lib.append("  " + sym_def(k).replace("\n", "\n  "))
lib.append(")")
open(f"{OUT}/octavio_moon.kicad_sym", "w").write("\n".join(lib) + "\n")

# ---------------------------------------------------------------- sheets
SHEETS = [("VCO 1", "vco1", ["VCO 1"]), ("VCO 2", "vco2", ["VCO 2"]), ("VCO 3", "vco3", ["VCO 3"]),
          ("Bruit, formes d'onde, mixer", "mixer", ["NOISE", "WAVE SWITCHES", "MIXER"]),
          ("VCF", "vcf", ["VCF"]), ("Enveloppes", "contours", ["FILTER CONTOUR", "LOUDNESS CONTOUR", "DECAY SWITCH"]),
          ("VCA et sorties", "vca-out", ["VCA", "OUTPUT"]),
          ("RP2040, MIDI, DAC", "mcu", ["RP2040", "USB (", "MIDI IN", "DAC", "GATE", "NAPPE"]),
          ("Alimentation", "power", ["ALIMENTATION"]), ("Carte arriere", "rear", ["CARTE ARRIERE"])]
def sheet_of(sec):
    for i, (_, _, keys) in enumerate(SHEETS):
        if any(sec.startswith(k) for k in keys): return i
    raise ValueError(sec)
ROOT = U()
SH_UUID = [U() for _ in SHEETS]
def snap(v): return round(v / 1.27) * 1.27
placed = {}   # ref -> (sheet, x, y)
for si, (title, fname, _) in enumerate(SHEETS):
    parts = [p for p in P if sheet_of(p["sec"]) == si]
    blocks = []
    for p in parts:
        if not blocks or blocks[-1][0] != p["sec"]: blocks.append((p["sec"], []))
        blocks[-1][1].append(p)
    sch = [f'(kicad_sch (version 20230121) (generator eeschema) (uuid {q(SH_UUID[si])}) (paper "A2")',
           f'  (title_block (title {q("ocTavio LITTLE MOON - " + title)}) (company "ocTavio / Sinecraft") (rev "0.9") (comment 1 "Carte principale - circuits repris des modules ocTavio Eurorack"))',
           '  (lib_symbols']
    for k in sorted({p["kind"] for p in parts}): sch.append("    " + sym_def(k, "octavio_moon").replace("\n", "\n    "))
    sch.append("  )")
    COLW = 34 * G; x_cur, y_cur = 14 * G, 14 * G; YMAX = 158 * G
    for btitle, refs in blocks:
        if y_cur + 30 * G > YMAX: x_cur += COLW; y_cur = 14 * G
        sch.append(f'  (text {q(btitle)} (at {f(snap(x_cur - 6*G))} {f(snap(y_cur))} 0) (effects (font (size 2.0 2.0) (thickness 0.4) bold) (justify left bottom)) (uuid {q(U())}))')
        y_cur += 3 * G
        for p in refs:
            s = SYM[p["kind"]]
            if y_cur + s["H"] > YMAX: x_cur += COLW; y_cur = 14 * G
            sx = snap(x_cur); sy = snap(y_cur + s["H"] / 2)
            if s["H"] / 2 % 1.27: sy = snap(y_cur + s["H"] / 2) + 0.0
            r = p["ref"]; placed[r] = (si, sx, sy)
            val = p["val"] + (f'  [{p["panel"]}]' if p.get("panel") else "")
            sch.append(f'  (symbol (lib_id "octavio_moon:{p["kind"]}") (at {f(sx)} {f(sy)} 0) (unit 1) (in_bom yes) (on_board yes) (dnp no) (uuid {q(U())})')
            sch.append(f'    (property "Reference" {q(r)} (at {f(sx)} {f(sy - s["H"]/2 - 1.27)} 0) (effects (font (size 1.27 1.27))))')
            sch.append(f'    (property "Value" {q(val)} (at {f(sx)} {f(sy + s["H"]/2 + 1.27)} 0) (effects (font (size 1.27 1.27))))')
            sch.append(f'    (property "Footprint" {q(p["fp"])} (at {f(sx)} {f(sy)} 0) (effects (font (size 1.27 1.27)) hide))')
            sch.append(f'    (property "Datasheet" "" (at {f(sx)} {f(sy)} 0) (effects (font (size 1.27 1.27)) hide))')
            sch.append(f'    (property "MPN" {q(p["mpn"])} (at {f(sx)} {f(sy)} 0) (effects (font (size 1.27 1.27)) hide))')
            sch.append(f'    (property "Origine" {q(p["orig"])} (at {f(sx)} {f(sy)} 0) (effects (font (size 1.27 1.27)) hide))')
            for (num, nm, px, py, ang) in s["pins"]: sch.append(f'    (pin {q(num)} (uuid {q(U())}))')
            sch.append(f'    (instances (project {q(PROJ)} (path "/{ROOT}/{SH_UUID[si]}" (reference {q(r)}) (unit 1))))')
            sch.append("  )")
            for (num, nm, px, py, ang) in s["pins"]:
                cx, cy = sx + px, sy - py
                net = p["pins"].get(num)
                if not net:
                    sch.append(f'  (no_connect (at {f(cx)} {f(cy)}) (uuid {q(U())}))'); continue
                a, j = (180, "right") if ang == 0 else (0, "left")
                sch.append(f'  (global_label {q(net)} (shape passive) (at {f(cx)} {f(cy)} {a}) (fields_autoplaced) (effects (font (size 1.27 1.27)) (justify {j})) (uuid {q(U())})'
                           f' (property "Intersheetrefs" "${{INTERSHEET_REFS}}" (at {f(cx)} {f(cy)} 0) (effects (font (size 1.27 1.27)) hide)))')
            y_cur += s["H"] + 3 * G
        y_cur += 3 * G
    sch.append(")")
    open(f"{OUT}/{fname}.kicad_sch", "w").write("\n".join(sch) + "\n")

# ---------------------------------------------------------------- root sheet
NOTES = ["ocTavio LITTLE MOON - carte principale, rev 0.9 (schema)",
         "Synthe mono analogique facon Minimoog : 3 VCO, mixer + FEEDBACK, VCF ladder 24 dB, 2 enveloppes ADS, VCA, pilote en MIDI (jack TRS + USB-C).",
         "Circuits repris tels quels du depot ocTavio Eurorack (propriete 'Origine' sur chaque composant), sans les jacks ni les fonctions retirees :",
         "  VCO 921 rev 0.4 sans FM / PWM / SYNC / BLEND (largeur fixe 50 %), VCO 1 : FREQUENCY devient un trimmer TUNE, VCO 3 fixe sur 8' (octave par MIDI CC).",
         "  VCF rev 0.3 fixe en LP 24 dB ; FREQ CV = sortie FCV du RP2040 (suivi de clavier, LFO, velocite).",
         "  ADSR 911 rev 0.1 en ADS : DECAY (DPDT) = release egal au decay (ON) ou release court 1k5 (OFF), comme le Model D.",
         "  MIX CP3 rev 0.3 : IN 4 = FEEDBACK (sortie VCA), MASTER GAIN fixe 47k. VCA 902 rev 0.7 : RESPONSE fixe a mi-course, CV 1 = enveloppe (200k : 10 V -> 6 V).",
         "RP2040 : MIDI (H11L1 + USB), 2 x MCP4822 -> 3 hauteurs 1 V/oct (x2,5 : 5 octaves, 1,5 cent par pas) + FCV +-4 V, gate par comparateur,",
         "  GLIDE / LFO RATE / MOD AMOUNT lus par l'ADC, autotune par la sortie PULSE de chaque VCO.",
         "Alimentation : USB-C 5 V (bloc 5 V 2 A conseille) -> MT3608 +15 V + pompe de charge -15 V -> L78M12 / L79M12 -> +-12 V ; AMS1117 3,3 V.",
         "rev 0.2 : TL064 / TL062 basse consommation sur les etages de commande (enveloppes, CV du VCF et du VCA, tampons DAC) ; ampli du bruit ajoute (oubli rev 0.1) ;",
         "  lecture du courant annonce par le port USB-C (CC1/CC2 -> ADC3) : la LED MIDI previent si le port est trop faible. Conso estimee ~0,8 A sur le 5 V.",
         "rev 0.4 : FEEDBACK facon Brass Master, un seul bouton : fuzz (U1D x22, ecretage asymetrique) -> octave (redresseur double alternance) ->",
         "  formant cuivre (passe-bande MFB 750 Hz, Q 1,8) -> somme -> IN 4 du mixer. Le bouton FEEDBACK dose le fuzz et le retour en meme temps.",
         "rev 0.5 : prises arriere (USB-C, MIDI, LINE, PHONES, LEARN) sur une carte arriere reliee par une nappe 2x8 (J REAR / J MAIN).",
         "rev 0.6 : sortie casque retiree (LINE OUT 6,35 mm seul) ; carte arriere a plat au fond du boitier. La 2e moitie du NJM4556 reste en suiveur inutilise.",
         "rev 0.7 : pieces choisies dans la bibliotheque JLCPCB (NE5532, NMJ6HCD2, PTS645VK392) ; barrette de nappe J2 sous la carte (rangees inversees).",
         "rev 0.8 : moins de references Extended JLCPCB : TL062 -> TL072, 562 -> 560, 23k7 -> 24k, 15k/10k du DAC en 1 % (gain calibre dans le firmware), 14k en 0603.",
         "rev 0.9 (simulation SPICE) : remise a zero des VCO fiabilisee (reaction positive + JFET sur le condensateur), echelle RANGE -4 V, sinus non monte, sortie VCF basse impedance (22u/1k), echelle du VCF equilibree (220k).",
         "A VERIFIER : consommation reelle sur +-12 V (budget ~150 mA par rail), brochage des toggles ON-ON-ON, L78M12/L79M12, empreintes."]
root = [f'(kicad_sch (version 20230121) (generator eeschema) (uuid {q(ROOT)}) (paper "A3")',
        f'  (title_block (title "ocTavio LITTLE MOON") (company "ocTavio / Sinecraft") (rev "0.9") (comment 1 "Carte principale"))',
        '  (lib_symbols)']
for i, t in enumerate(NOTES):
    root.append(f'  (text {q(t)} (at 20.32 {f(20.32 + i * 5.08)} 0) (effects (font (size 1.8 1.8)) (justify left bottom)) (uuid {q(U())}))')
for si, (title, fname, _) in enumerate(SHEETS):
    x = 20.32 + (si % 5) * 76.2; y = 101.6 + (si // 5) * 50.8
    root.append(f'  (sheet (at {f(x)} {f(y)}) (size 63.5 30.48) (fields_autoplaced) (stroke (width 0.1524) (type solid)) (fill (color 0 0 0 0.0000)) (uuid {q(SH_UUID[si])})')
    root.append(f'    (property "Sheetname" {q(title)} (at {f(x)} {f(y - 0.7)} 0) (effects (font (size 1.8 1.8)) (justify left bottom)))')
    root.append(f'    (property "Sheetfile" {q(fname + ".kicad_sch")} (at {f(x)} {f(y + 31.1)} 0) (effects (font (size 1.27 1.27)) (justify left top)))')
    root.append(f'    (instances (project {q(PROJ)} (path "/{ROOT}" (page {q(str(si + 2))}))))')
    root.append('  )')
root.append('  (sheet_instances (path "/" (page "1")))')
root.append(")")
open(f"{OUT}/{PROJ}.kicad_sch", "w").write("\n".join(root) + "\n")
open(f"{OUT}/{PROJ}.kicad_pro", "w").write(json.dumps({"meta": {"filename": f"{PROJ}.kicad_pro", "version": 1}}, indent=2))
open(f"{OUT}/sym-lib-table", "w").write('(sym_lib_table\n  (lib (name "octavio_moon")(type "KiCad")(uri "${KIPRJMOD}/octavio_moon.kicad_sym")(options "")(descr "ocTavio Little Moon"))\n)\n')

# ---------------------------------------------------------------- BOM
rows = {}
for p in P:
    rows.setdefault((p["val"], p["fp"].split(":")[-1], p["mpn"]), []).append(p["ref"])
with open(f"{OUT}/{PROJ}-BOM.csv", "w", newline="") as fh:
    w = csv.writer(fh); w.writerow(["Valeur", "Quantite", "Designateurs", "Empreinte", "Piece / note", "Facade"])
    for (val, fp, mpn), refs in sorted(rows.items(), key=lambda kv: (re.sub(r"\d", "", kv[1][0]), kv[0][0])):
        pan = "; ".join(sorted({p["panel"] for p in P if p["ref"] in refs and p.get("panel")}))
        w.writerow([val, len(refs), " ".join(refs), fp, mpn, pan])
print("sheets ok", len(P))
