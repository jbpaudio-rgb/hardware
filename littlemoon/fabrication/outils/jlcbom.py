# Fill the JLCPCB BOM with LCSC part numbers (from the JLCPCB parts library snapshot of 2026-12-06),
# split "assembled by JLCPCB" / "to solder yourself", write BOM + CPL for each board.
import sys, csv, json, collections, re
sys.path.insert(0, "/home/claude/jlc")
from match import res, cap, rows
import pcbnew
BYC = {r["lcsc"]: r for r in rows}
SPECIAL = {   # value -> LCSC part (checked by hand against the footprint / pinout)
 "RP2040": "C2040", "W25Q16JV": "C131025", "12MHz": "C9002", "TL074": "C12594", "TL072": "C6961", "TL064": "C402159",
 "LM13700": "C1346265", "CD4013": "C13527", "CD4066": "C54755", "MCP4822": "C16040",
 "BC847DS": "C549489", "BC847B": "C20069135", "MMBFJ112": "C258195", "BAT54S": "C7420333", "1N4148W": "C81598",
 "BZT52C5V1": "C19077401", "BZT52C8V2": "C19077406", "SS34": "C8678", "AMS1117-3.3": "C6186", "L78M12": "C16424",
 "L79M12": "C67852", "MT3608": "C84817", "USBLC6-2SC6": "C7519", "H11L1": "C78589", "NE5532": "C7426",
 "1.5A": "C883154", "BOOT": "C2886897", "REAR": "C68234", "MAIN": "C492443", "MIDI IN": "C431535",
 "USB-C": "C165948", "LINE OUT": "C368502", "LEARN": "C285519", "OSC 3": "C908280", "MOD TO": "C908280",
 "DECAY": "C908282",
}
TRIM = {"10k": "C36376", "500": "C123873", "1k": "C124640", "20k": "C55069", "200k": "C124643"}
HAND = {   # not in the JLCPCB library : solder them yourself
 "POT": "Alpha RV09AF-40 9 mm vertical, axe molete T18 (Thonk) - empreinte prevue pour RV09 : couper les 2 pattes de fixation",
 "RANGE": "commutateur rotatif Alpha SR16 (Thonk)",
 "TOG3": "Dailywell 2MD6T1B1M2QES (DPDT ON-ON-ON, Tayda A-7695)",
 "1k TC": "resistance tempco 1k +3300 ppm/K 0603 (ex. Panasonic ERA-S33J102V)",
 "POTX": "",
 "LED MIDI": "LED 3 mm orange (Everlight 204-10UYOC/S530-A3-L) + entretoise a couper a la bonne hauteur",
 # through-hole parts moved to hand soldering : each one would be one more JLCPCB "Extended" fee
 "OSC 3": "Dailywell 2MS1T1B1M2QES (SPDT ON-ON, LCSC C908280)", "MOD TO": "Dailywell 2MS1T1B1M2QES (SPDT ON-ON, LCSC C908280)",
 "DECAY": "Dailywell 2MD1T1B1M2QES (DPDT ON-ON, LCSC C908282)", "REAR": "barrette 2x8 2,54 mm droite (LCSC C68234), soudee SOUS la carte",
 "MAIN": "embase IDC 2x8 2,54 mm (LCSC C492443)", "LINE OUT": "Neutrik NMJ6HCD2 (LCSC C368502)",
 "LEARN": "C&K PTS645VK392LFS (LCSC C285519)",
}
DNP = {"SWD", "BOOT"}   # BOOT : a blank RP2040 boots in USB mode by itself; picotool reboots it later
def pkg(fpn):
    m = re.search(r"_(0402|0603|0805|1206|1812)_", fpn + "_"); return m.group(1) if m else None
def pick(p, fpn):
    v, k = p["val"], p["kind"]
    if v in DNP or p.get("dnp"): return "DNP", None
    if k in HAND: return "HAND", HAND[k]
    if v in HAND: return "HAND", HAND[v]
    if k == "TRIM": return "JLC", TRIM[v]
    if v in SPECIAL: return "JLC", SPECIAL[v]
    if "CP_Elec" in fpn: return "JLC", "C1984751"
    if fpn.startswith("L_0603") and v == "600R": return "JLC", "C1002"
    if fpn.startswith("L_Bourns_SRN6045"): return "JLC", "C2044314"
    if k == "R":
        t = 0.1 if "0.1%" in v else (5 if v == "0" else 1)
        r = res(v, pkg(fpn), t); return ("JLC", r["lcsc"]) if r else ("?", "introuvable")
    if k == "C":
        txt = v + " " + p["mpn"]
        vmin = 50 if "50V" in txt or "50 V" in txt else 25
        x = v.split()[0]
        small = x.endswith("p") or x in ("1n", "10n")
        diel = ["C0G", "NP0"] if ("C0G" in txt or small) else None
        r = cap(v, pkg(fpn), vmin, diel); return ("JLC", r["lcsc"]) if r else ("?", "introuvable")
    return "?", "introuvable"
NL = {p["ref"]: p for p in json.load(open("/home/claude/moon/out/netlist.json"))}
TOTAL = set()
for f, out, name in (("main-routed.kicad_pcb", "fab/main", "carte-principale"), ("rear-routed.kicad_pcb", "fab/rear", "carte-arriere")):
    b = pcbnew.LoadBoard(f)
    jlc = collections.OrderedDict(); hand = collections.OrderedDict(); cpl = []; unk = []
    for fp in b.GetFootprints():
        r = fp.GetReference()
        if r not in NL: continue
        p = NL[r]; fpn = fp.GetFPID().GetLibItemName().wx_str()
        how, c = pick(p, fpn)
        if how == "JLC":
            jlc.setdefault((p["val"], fpn, c), []).append(r)
            pos = fp.GetPosition()
            cpl.append([r, f"{pcbnew.ToMM(pos.x):.3f}mm", f"{-pcbnew.ToMM(pos.y):.3f}mm", "Bottom" if fp.IsFlipped() else "Top", f"{fp.GetOrientationDegrees():.1f}"])
        elif how == "HAND": hand.setdefault((p["val"], fpn, c), []).append(r)
        elif how == "?": unk.append((r, p["val"], fpn))
    with open(f"{out}/BOM-JLCPCB.csv", "w", newline="") as fh:
        w = csv.writer(fh); w.writerow(["Comment", "Designator", "Footprint", "LCSC Part #", "MPN", "Library"])
        for (val, fpn, c), refs in jlc.items():
            rr = BYC.get(c); w.writerow([val, ",".join(refs), fpn, c, rr["mfr"] if rr else "", rr["a"].get("Basic/Extended", "") if rr else ""])
    with open(f"{out}/CPL-JLCPCB.csv", "w", newline="") as fh:
        w = csv.writer(fh); w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"]); w.writerows(cpl)
    with open(f"{out}/A-SOUDER-SOI-MEME.csv", "w", newline="") as fh:
        w = csv.writer(fh); w.writerow(["Valeur", "Reperes", "Qte", "Empreinte", "Piece a acheter"])
        for (val, fpn, c), refs in hand.items(): w.writerow([val, ",".join(refs), len(refs), fpn, c])
    nj = sum(len(v) for v in jlc.values()); nh = sum(len(v) for v in hand.values())
    ext = len({c for (_, _, c) in jlc if BYC.get(c) and BYC[c]["a"].get("Basic/Extended") == "Extended"})
    TOTAL |= {c for (_, _, c) in jlc if BYC.get(c) and BYC[c]["a"].get("Basic/Extended") == "Extended"}
    print(name, "JLC parts", nj, "lines", len(jlc), "extended types", ext, "| hand", nh, "| unknown", unk)
    low = [(c, BYC[c]["stock"], len(refs)) for (_, _, c), refs in jlc.items() if BYC.get(c) and BYC[c]["stock"] < 20 * len(refs)]
    print("  low stock (<20 boards):", low)

print("distinct Extended types over both boards:", len(TOTAL))
