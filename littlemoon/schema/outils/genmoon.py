# ocTavio LITTLE MOON - main board schematic generator.
# Reuses the ocTavio Eurorack circuits (VCO rev 0.4, VCF rev 0.3, ADSR rev 0.1, MIX rev 0.3, VCA rev 0.7)
# read straight from their .kicad_pcb netlists, strips the jacks / unused features, renames the nets
# per instance and adds the Little Moon blocks (noise, RP2040 MIDI-to-CV, DACs, gate, USB-C power, outputs).
import re, sys, os, json, csv, uuid
EUR = "/home/claude/jbpaudio-rgb/eurorack"
OUT = sys.argv[1] if len(sys.argv) > 1 else "/home/claude/moon/out"
PROJ = "octavio-little-moon"
os.makedirs(OUT, exist_ok=True)
GLOBAL = {"GND", "+12V", "-12V"}

def load(mod):
    s = open(f"{EUR}/{mod}/" + [x for x in os.listdir(f"{EUR}/{mod}") if x.endswith(".kicad_pcb")][0]).read()
    parts = {}
    for m in re.finditer(r'\(footprint "([^"]+)"(.*?)\n  \)\n', s, re.S):
        fp, b = m.group(1), m.group(2)
        ref = re.search(r'\(property "Reference" "([^"]+)"', b).group(1)
        val = re.search(r'\(property "Value" "([^"]+)"', b).group(1)
        mpn = re.search(r'\(property "(?:MPN|Description)" "([^"]*)"', b)
        pins = {}
        chunks = re.split(r'\n\s*\(pad ', b)[1:]
        for ch in chunks:
            num = re.match(r'"([^"]*)"', ch).group(1)
            nm = re.search(r'\(net \d+ "([^"]*)"\)', ch)
            if num: pins[num] = nm.group(1) if nm else ""
        parts[ref] = dict(ref=ref, val=val, fp=fp, mpn=mpn.group(1) if mpn else "", pins=pins)
    return parts

P = []          # final parts: dict(ref, val, kind, fp, mpn, pins, sec, panel)
SEC = ["?"]
def kind_of(ref, val, fp):
    if ref.startswith("RV"): return "TRIM" if ("Trim" in fp or "3362" in fp) else "POT"
    if ref.startswith("R"): return "R"
    if ref.startswith("C"): return "C"
    if val == "BAT54S": return "BAT54S"
    if ref.startswith(("D", "Z")): return "D"
    if val == "BC847DS": return "DUALNPN"
    if val == "MMBFJ112": return "JFET"
    if ref.startswith("Q"): return "NPN"
    if ref.startswith("SW") and "Rotary" in fp: return "RANGE"
    if val in ("TL074", "TL072", "LM13700", "CD4013", "CD4066"): return val
    if val == "TL064": return "TL074"
    if val == "TL062": return "TL072"
    raise ValueError((ref, val, fp))

def instance(mod, pre, title, drop=(), netmap=None, edit=None, panel=None):
    """Copy a module, prefix its nets, drop refs, map nets, then let edit() patch it."""
    src = load(mod)
    netmap = netmap or {}
    drop = set(drop) | {r for r in src if r.startswith("J")} | {"D1", "D2", "C1", "C2"}  # jacks + Eurorack power entry
    loc = {}
    for r, p in src.items():
        if r in drop: continue
        q = dict(p); q["pins"] = {}
        for pin, n in p["pins"].items():
            if n == "" : q["pins"][pin] = None; continue
            n = netmap.get(n, n)
            q["pins"][pin] = n if (n in GLOBAL or n.startswith("@")) else pre + n
        q["pins"] = {k: (v[1:] if v and v.startswith("@") else v) for k, v in q["pins"].items()}
        loc[r] = q
    if edit: edit(loc, pre)
    SEC[0] = title
    for r in sorted(loc, key=lambda r: (re.sub(r"\d", "", r), int(re.sub(r"\D", "", r) or 0))):
        p = loc[r]
        P.append(dict(ref=r, val=p["val"], kind=p.get("kind") or kind_of(r, p["val"], p["fp"]), fp=p["fp"], mpn=p["mpn"],
                      pins=p["pins"], sec=title, panel=(panel or {}).get(r), orig=f"{mod} {r}", board="MAIN"))

def setpin(loc, ref, pin, net): loc[ref]["pins"][pin] = net
def lowpower(L, *refs):   # same pinout, ~6x less supply current; only on CV / slow stages
    for r in refs:
        v = L[r]["val"]; L[r]["val"] = {"TL074": "TL064", "TL072": "TL062"}[v]; L[r]["mpn"] = L[r]["val"] + "CDT basse consommation (CV seulement)"
def newpart(loc, ref, val, kind, fp, pins, mpn=""):
    loc[ref] = dict(ref=ref, val=val, kind=kind, fp=fp, mpn=mpn, pins=pins)

R0603 = "Resistor_SMD:R_0603_1608Metric"; C0603 = "Capacitor_SMD:C_0603_1608Metric"; C1206 = "Capacitor_SMD:C_1206_3216Metric"
POTFP = "octavio_mu:Pot_Alpha_9mm_Vertical"; TOGFP = "octavio_mu:Toggle_SPDT_Dailywell_2MS1"
BOARD = ["MAIN"]
cnt = {}
def add(pfx, val, kind, fp, pins, mpn="", panel=None):
    cnt[pfx] = cnt.get(pfx, 0) + 1
    P.append(dict(ref=f"N{pfx}{cnt[pfx]}", val=val, kind=kind, fp=fp, mpn=mpn, pins=pins, sec=SEC[0], panel=panel, orig="new", board=BOARD[0]))
def R(v, a, b, mpn=""): add("R", v, "R", R0603, {"1": a, "2": b}, mpn)
def C(v, a, b, mpn="", fp=None): add("C", v, "C", fp or C0603, {"1": a, "2": b}, mpn)

# ================================================================== VCOs
def vco_edit(n):
    def e(L, pre):
        for r in ("C12", "RV4", "R8", "RV5", "R40", "R44",               # sync cap, FM, PWM, sine out
                  "U4", "U5", "U6", "U7", "Z1", "Z2", "Z3", "D6", "D7", "D8", "RV6", "R54", "C13",
                  *[f"R{i}" for i in range(55, 96)], *[f"C{i}" for i in range(14, 22)]):  # BLEND section
            L.pop(r, None)
        # WIDTH knob -> fixed 50 % square
        L.pop("RV3"); newpart(L, "R96", "5k1", "R", R0603, {"1": pre + "KWA", "2": pre + "KW_W"}); newpart(L, "R97", "5k1", "R", R0603, {"1": pre + "KW_W", "2": pre + "KWB"})
        if n == 1:
            L["RV2"]["kind"] = "TRIM"; L["RV2"]["fp"] = "octavio_mu:Trim_SMD_Bourns_3314J"; L["RV2"]["val"] = "10k"; L["RV2"]["mpn"] = "Bourns 3314J-1-103E (TUNE VCO 1, interne)"
        if n == 3:  # no RANGE switch: fixed 8' tap, octave over MIDI CC (pitch DAC)
            L.pop("SW2"); newpart(L, "R98", "0", "R", R0603, {"1": pre + "RNGC", "2": pre + "N0"}, "0 ohm (VCO 3 fixe sur 8')")
    return e
for n in (1, 2, 3):
    pan = {"SW2": f"RANGE {n}"} if n < 3 else {}
    if n > 1: pan["RV2"] = f"DETUNE {n}"
    instance("VCO", f"V{n}_", f"VCO {n} (ocTavio VCO 921 rev 0.4, sans FM/PWM/BLEND)",
             netmap={"VOCTJ": f"@PITCH{n}"}, edit=vco_edit(n), panel=pan)

# ================================================================== NOISE + waveform / osc 3 selection
SEC[0] = "NOISE (ocTavio NOISE TOOLS, bruit blanc)"
add("Q", "BC847B", "NPN", "Package_TO_SOT_SMD:SOT-23", {"1": "GND", "2": "NZ", "3": None}, "BC847B (jonction base-emetteur en avalanche)")
R("100k", "+12V", "NZ"); C("1u", "NZ", "NA"); R("100k", "NA", "GND")
add("RV", "200k", "TRIM", "octavio_mu:Trim_SMD_Bourns_3314J", {"1": "WN", "2": "NG", "3": "NG"}, "Bourns 3314J-1-204E (niveau du bruit)")
R("1k", "NG", "NGC"); C("10u 25V", "NGC", "GND", "X5R/X7R 1206", C1206); C("22p", "WN", "NG"); R("1k", "WN", "NOISE")
SEC[0] = "WAVE SWITCHES + OSC 3 / NOISE"
TOG3 = "Dailywell 2MD6T1B1M2QES mini toggle DPDT ON-ON-ON, cable en SP3T (pont 3-5, verifie)"
for n in (1, 2, 3):
    add("SW", f"WAVE {n}", "TOG3", "octavio_mu:Toggle_DPDT_ONONON", {"C": f"V{n}W", "1": f"V{n}_SAWJ", "2": f"V{n}_TRIJ", "3": f"V{n}_PULJ"}, TOG3, panel=f"WAVE {n}")
add("SW", "OSC 3", "SPDT", TOGFP, {"2": "O3SEL", "1": "V3W", "3": "NOISE"}, "Dailywell 2MS1T1B1M2QES (SPDT ON-ON)", panel="OSC 3")

# ================================================================== MIXER
def mix_edit(L, pre):
    for r in ("R6", "R7", "R9", "C6", "RV5"): L.pop(r)
    newpart(L, "R13", "47k", "R", R0603, {"1": pre + "DF", "2": pre + "POUT"}, "MASTER GAIN fixe (saturation douce du mixer)")
    p = L["U1"]["pins"]; p["6"] = pre + "U1B"; p["7"] = pre + "U1B"
    # FEEDBACK "BRASS" loop (rev 0.4), after the Maestro Brass Master, one knob :
    # FEEDBACK pot (before the fuzz) -> fuzz (U1D x22 + asymmetric diode clip) -> octave up (precision full-wave
    # rectifier U2A/U2B) -> brass formant (MFB band-pass 750 Hz, Q 1.8, U2C) -> sum with a little octave (U2D) -> IN 4
    L["RV4"]["pins"]["3"] = "VCA_OUT"; L["RV4"]["mpn"] = "Alpha 9 mm B100k : dose le fuzz ET le retour"
    p["12"] = "GND"; p["13"] = pre + "FZN"; p["14"] = pre + "FZO"
    def nr(ref, v, a, b, mpn=""): newpart(L, ref, v, "R", R0603, {"1": a, "2": b}, mpn)
    def nc(ref, v, a, b, mpn="C0G/NP0 0603"): newpart(L, ref, v, "C", C0603, {"1": a, "2": b}, mpn)
    def nd(ref, an, k): newpart(L, ref, "1N4148W", "D", "Diode_SMD:D_SOD-123", {"1": k, "2": an}, "1N4148W")
    X = lambda n: pre + n
    nr("R14", "10k", X("W4"), X("FZN"), "entree du fuzz"); nr("R15", "220k", X("FZN"), X("FZO"), "gain du fuzz x22")
    nr("R16", "2k2", X("FZO"), X("FZ"))
    nd("D3", X("FZ"), "GND"); nd("D4", "GND", X("FZX")); nd("D5", X("FZX"), X("FZ"))     # +0,6 V / -1,2 V : ecretage asymetrique
    newpart(L, "U2", "TL074", "TL074", "Package_SO:SOIC-14_3.9x8.7mm_P1.27mm",
            {"3": "GND", "2": X("RN1"), "1": X("ROA"), "5": "GND", "6": X("RN2"), "7": X("OCT"),
             "10": "GND", "9": X("BPN"), "8": X("BPO"), "12": "GND", "13": X("BSN"), "14": X("BRO"), "4": "+12V", "11": "-12V"},
            "TL074CDR (octave + filtre cuivre + somme)")
    nc("C10", "100n", "+12V", "GND", ""); nc("C11", "100n", "GND", "-12V", "")
    # octave up : precision full-wave rectifier
    nr("R17", "10k", X("FZ"), X("RN1")); nd("D6", X("ROA"), X("RN1")); nd("D7", X("HW"), X("ROA")); nr("R18", "10k", X("HW"), X("RN1"))
    nr("R19", "20k", X("FZ"), X("RN2")); nr("R20", "10k", X("HW"), X("RN2")); nr("R21", "20k", X("RN2"), X("OCT"))
    newpart(L, "C12", "1u", "C", C0603, {"1": X("OCT"), "2": X("OCTAC")}, "X7R 0603 25 V"); nr("R22", "100k", X("OCTAC"), "GND")
    # brass formant : multiple-feedback band-pass, f0 750 Hz, Q 1.8, gain 2 (like BRASS 2)
    nr("R23", "18k", X("OCTAC"), X("BPA"), "octave -> formant"); nr("R24", "51k", X("FZ"), X("BPA"), "fuzz -> formant (x0,35)")
    nr("R25", "820", X("BPA"), "GND"); nc("C13", "10n", X("BPA"), X("BPN")); nc("C14", "10n", X("BPA"), X("BPO"))
    nr("R26", "75k", X("BPO"), X("BPN"))
    # output sum : formant x2,2 + octave x0,24
    nr("R27", "10k", X("BPO"), X("BSN")); nr("R28", "91k", X("OCTAC"), X("BSN")); nr("R29", "22k", X("BSN"), X("BRO"))
    nr("R30", "1k", X("BRO"), X("BRASS"))
    L["R4"]["pins"]["1"] = X("BRASS"); L["R4"]["val"] = "47k"; L["R4"]["mpn"] = "retour BRASS dans la somme du mixer"
instance("MIX", "M_", "MIXER (ocTavio MIX CP3 rev 0.3) + FEEDBACK",
         netmap={"IN1": "@V1W", "IN2": "@V2W", "IN3": "@O3SEL", "IN4": "@VCA_OUT", "OUTJ": "@MIX_OUT"}, edit=mix_edit,
         panel={"RV1": "VCO 1", "RV2": "VCO 2", "RV3": "VCO 3 / NOISE", "RV4": "FEEDBACK"})

# ================================================================== VCF
def vcf_edit(L, pre):
    for r in ("R62", "RV4", "RV5", "R54", "RV6", "R73"): L.pop(r)
    p = L["R42"]["pins"]; p["1"] = "FCV"            # FREQ CV now comes from the RP2040 (keytrack, LFO, velocity)
    p = L["R74"]["pins"]; p["1"] = "GND"            # mode knob held at LP 24 dB
    lowpower(L, "U3", "U6")                          # U3 = CV sum + expo reference, U6 = mode CV (fixed)
instance("VCF", "F_", "VCF ladder 24 dB (ocTavio VCF rev 0.3, fixe en LP)",
         netmap={"INJ": "@MIX_OUT", "FMJ": "@FENV", "OUTJ": "@VCF_OUT"}, edit=vcf_edit,
         panel={"RV1": "CUTOFF", "RV2": "EMPHASIS", "RV3": "CONTOUR"})

# ================================================================== ADSR x2 (Model D style ADS, DECAY switch)
def adsr_edit(pole):
    def e(L, pre):
        for r in ("D8", "R21", "R17", "R18", "R20", "RV4"): L.pop(r)
        p = L["U2"]["pins"]; p["1"] = pre + "U2A"; p["2"] = pre + "U2A"
        newpart(L, "R22", "1k5", "R", R0603, {"1": pre + "VC", "2": pre + "RSH"}, "release court quand DECAY = OFF")
        lowpower(L, "U1", "U2")
    return e
for i, (pre, title, out) in enumerate((("FE_", "FILTER CONTOUR (ocTavio ADSR 911 rev 0.1, en ADS)", "FENV"),
                                        ("AE_", "LOUDNESS CONTOUR (ocTavio ADSR 911 rev 0.1, en ADS)", "AENV"))):
    instance("ADSR", pre, title, netmap={"GATEJ": "@GATE", "OUTJ": "@" + out}, edit=adsr_edit(i),
             panel={"RV1": "ATTACK", "RV2": "DECAY", "RV3": "SUSTAIN"})
SEC[0] = "DECAY SWITCH (release = decay, comme le Model D)"
add("SW", "DECAY", "DPDT", "octavio_mu:Toggle_DPDT_Dailywell_2MD1", {"2": "FE_RLR", "1": "FE_RSH", "3": "FE_DCR", "5": "AE_RLR", "4": "AE_RSH", "6": "AE_DCR"},
    "Dailywell 2MD1T1B1M2QES (DPDT ON-ON) : bas = OFF (release court), haut = ON (release = decay)", panel="DECAY")

# ================================================================== VCA
def vca_edit(L, pre):
    for r in ("RV1", "R6", "RV4", "RV5", "R34"): L.pop(r)
    L["R1"]["pins"]["1"] = "GND"
    L["R2"]["pins"]["1"] = pre + "CVSUM"
    L["R3"]["val"] = "200k"; L["R3"]["mpn"] = "AENV 10 V -> 6 V de commande (gain x2 du 902)"
    newpart(L, "R43", "4k7", "R", R0603, {"1": pre + "VLIN", "2": pre + "SHW"}, "RESPONSE fixe a mi-course LIN/EXP")
    newpart(L, "R44", "4k7", "R", R0603, {"1": pre + "SHW", "2": pre + "VEXP"})
    lowpower(L, "U1", "U5")                          # U1 = CV converters LIN / EXP, U5 = tail-current driver (U2 audio stays TL074)
instance("VCA", "A_", "VCA (ocTavio 902 rev 0.7)",
         netmap={"IN1": "@VCF_OUT", "IN2": "@GND", "CV1": "@AENV", "CV2": "@GND", "CV3": "@GND", "OUTP": "@VCA_OUT"}, edit=vca_edit)

# ================================================================== OUTPUTS
SEC[0] = "OUTPUT : VOLUME, LINE OUT"
add("RV", "10k A", "POT", POTFP, {"1": "GND", "2": "VOLW", "3": "VCA_OUT"}, "Alpha 9 mm vertical A10k", panel="VOLUME")
add("U", "NE5532", "TL072", "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", {"3": "VOLW", "2": "LO_O", "1": "LO_O", "5": "VOLW", "6": "HP_O", "7": "HP_O", "8": "+12V", "4": "-12V"}, "NE5532DR (double, pilote 600 ohms, en stock JLCPCB)")
C("100n", "+12V", "GND"); C("100n", "GND", "-12V")
R("100", "LO_O", "LO_R"); C("10u", "LO_R", "LINEJ", "electrolytique bipolaire 25 V", "Capacitor_SMD:CP_Elec_5x5.4"); R("100k", "LINEJ", "GND")
R("47", "HP_O", "HPL_R"); R("47", "HP_O", "HPR_R")
C("220u", "HPL_R", "PHL", "electrolytique bipolaire 16 V", "Capacitor_SMD:CP_Elec_8x10"); C("220u", "HPR_R", "PHR", "electrolytique bipolaire 16 V", "Capacitor_SMD:CP_Elec_8x10")
R("10k", "PHL", "GND"); R("10k", "PHR", "GND")
for _p in P[-6:]: _p["removed"] = True          # rev 0.6 : sortie casque retiree (references gardees pour ne pas decaler la numerotation)

# ================================================================== RP2040 MIDI-to-CV
SEC[0] = "RP2040 (MIDI -> CV, LFO, GLIDE, AUTOTUNE)"
io = {"1": "3V3", "10": "3V3", "22": "3V3", "33": "3V3", "42": "3V3", "49": "3V3", "23": "1V1", "50": "1V1", "57": "GND", "19": "GND",
      "44": "3V3", "45": "1V1", "43": "3V3A", "48": "3V3", "20": "XIN", "21": "XOUT", "26": "RUN", "24": "SWCLK", "25": "SWDIO",
      "46": "USB_DM_C", "47": "USB_DP_C", "51": "QSD3", "52": "QSCK", "53": "QSD0", "54": "QSD2", "55": "QSD1", "56": "QSS",
      "3": "MIDI_RX", "4": "SCK", "5": "MOSI", "7": "CS_DAC1", "8": "CS_DAC2", "9": "LDAC", "11": "GATE_L", "12": "MODSW",
      "13": "LEARN", "14": "LED_MIDI", "15": "TUNE1", "16": "TUNE2", "17": "TUNE3", "38": "ADC_GLIDE", "39": "ADC_LFO", "40": "ADC_MOD", "41": "CC_SENSE"}
add("U", "RP2040", "RP2040", "Package_DFN_QFN:QFN-56-1EP_7x7mm_P0.4mm_EP3.2x3.2mm", io, "RP2040 (Raspberry Pi)")
for _ in range(6): C("100n", "3V3", "GND")
C("1u", "1V1", "GND"); C("100n", "1V1", "GND"); C("100n", "1V1", "GND")
add("U", "W25Q16JV", "FLASH", "Package_SO:SOIC-8_5.23x5.23mm_P1.27mm", {"1": "QSS", "2": "QSD1", "3": "QSD2", "4": "GND", "5": "QSD0", "6": "QSCK", "7": "QSD3", "8": "3V3"}, "W25Q16JVSSIQ")
C("100n", "3V3", "GND")
add("Y", "12MHz", "XTAL4", "Crystal:Crystal_SMD_3225-4Pin_3.2x2.5mm", {"1": "XIN", "2": "GND", "3": "XO_R", "4": "GND"}, "ABM8-272-T3 12 MHz")
R("1k", "XOUT", "XO_R"); C("15p", "XIN", "GND"); C("15p", "XO_R", "GND")
R("10k", "3V3", "RUN")
add("SW", "BOOT", "TACT", "Button_Switch_SMD:SW_SPST_TL3342", {"1": "QSS_B", "2": "GND", "3": None, "4": None}, "bouton BOOTSEL (interne) : pastilles 1 = QSS, 2 = masse")
R("1k", "QSS", "QSS_B")
add("J", "SWD", "CONN3", "Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical", {"1": "SWCLK", "2": "GND", "3": "SWDIO"}, "debug (non monte)")
SEC[0] = "USB (MIDI + alimentation, prise sur la carte arriere)"
R("100k", "CC1", "CC_SENSE"); R("100k", "CC2", "CC_SENSE"); C("100n", "CC_SENSE", "GND")   # = Vcc/2 : <0,31 V defaut, 0,35-0,58 V 1,5 A, >0,65 V 3 A
R("27", "USB_DP", "USB_DP_C"); R("27", "USB_DM", "USB_DM_C")

SEC[0] = "MIDI IN (jack 3,5 mm TRS type A sur la carte arriere)"
R("220", "MIDI_R", "OPTO_A")
add("D", "1N4148W", "D", "Diode_SMD:D_SOD-123", {"1": "OPTO_A", "2": "MIDI_T"}, "1N4148W")
add("U", "H11L1", "OPTO", "Package_DIP:SMDIP-6_W9.53mm", {"1": "OPTO_A", "2": "MIDI_T", "4": "MIDI_RX", "5": "GND", "6": "3V3"}, "H11L1S(TA) Everlight / H11L1SR2M (optocoupleur MIDI, 3,3 V)")
R("1k", "3V3", "MIDI_RX"); C("100n", "3V3", "GND")

SEC[0] = "DAC (2 x MCP4822) + TAMPONS 1 V/OCT"
for d, (a, b) in ((1, ("P1D", "P2D")), (2, ("P3D", "FCVD"))):
    add("U", "MCP4822", "MCP4822", "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", {"1": "3V3A", "2": f"CS_DAC{d}", "3": "SCK", "4": "MOSI", "5": "LDAC", "6": b, "7": "GND", "8": a}, "MCP4822-E/SN")
    C("100n", "3V3A", "GND")
dac = {"3": "P1D", "2": "P1N", "1": "PITCH1", "5": "P2D", "6": "P2N", "7": "PITCH2", "10": "P3D", "9": "P3N", "8": "PITCH3",
       "12": "FCVP", "13": "FCVN", "14": "FCV", "4": "+12V", "11": "-12V"}
add("U", "TL064", "TL074", "Package_SO:SOIC-14_3.9x8.7mm_P1.27mm", dac, "TL064CDT basse consommation (tampons DAC ; OPA4197 si on veut moins de derive)")
C("100n", "+12V", "GND"); C("100n", "GND", "-12V")
for k in (1, 2, 3):   # x2.5 : 0-2,048 V -> 0-5,12 V = 5 octaves, 1,25 mV (1,5 cent) par pas
    R("15k 0.1%", f"PITCH{k}", f"P{k}N"); R("10k 0.1%", f"P{k}N", "GND")
R("10k", "FCVD", "FCVP"); R("39k", "FCVP", "GND")          # FCV = 3,9 x (DAC - 1,03 V) = +-4 V
R("22k", "3V3A", "VB1"); R("10k", "VB1", "GND"); C("100n", "VB1", "GND")
R("10k", "VB1", "FCVN"); R("39k", "FCVN", "FCV")

SEC[0] = "GATE + AUTOTUNE + COMMANDES LUES PAR LE RP2040"
add("U", "TL072", "TL072", "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", {"3": "GATE_LR", "2": "GREF", "1": "GATE", "5": "NA", "6": "NG", "7": "WN", "8": "+12V", "4": "-12V"}, "TL072CDR (A = comparateur de gate, B = ampli du bruit blanc)")
C("100n", "+12V", "GND"); C("100n", "GND", "-12V")
R("1k", "GATE_L", "GATE_LR"); R("10k", "3V3", "GREF"); R("10k", "GREF", "GND")
for k in (1, 2, 3):
    R("100k", f"V{k}_PULO", f"TUNE{k}")
    add("D", "BAT54S", "BAT54S", "Package_TO_SOT_SMD:SOT-23", {"1": "GND", "2": "3V3", "3": f"TUNE{k}"}, "BAT54S (limite 0-3,3 V)")
for net, lab in (("ADC_GLIDE", "GLIDE"), ("ADC_LFO", "LFO RATE"), ("ADC_MOD", "MOD AMOUNT")):
    add("RV", "10k B", "POT", POTFP, {"1": "GND", "2": net, "3": "3V3A"}, "Alpha 9 mm vertical B10k", panel=lab)
    C("100n", net, "GND")
add("SW", "MOD TO", "SPDT", TOGFP, {"2": "MODSW", "1": "GND", "3": None}, "Dailywell 2MS1T1B1M2QES (bas = PITCH, haut = FILTER)", panel="MOD TO")
R("330", "LED_MIDI", "LED_A")
add("D", "LED MIDI", "D", "LED_THT:LED_D3.0mm", {"1": "GND", "2": "LED_A"}, "LED 3 mm orange", panel="MIDI LED")

# ================================================================== POWER (USB-C 5 V -> +-15 V -> +-12 V, 3,3 V)
SEC[0] = "ALIMENTATION : USB-C 5 V -> +-15 V -> +-12 V"
add("F", "1.5A", "FUSE", "Fuse:Fuse_1812_4532Metric", {"1": "VBUS", "2": "+5V"}, "polyfuse 1812 1,5 A")
C("10u 25V", "+5V", "GND", "X5R/X7R 1206", C1206); C("100n", "+5V", "GND")
add("U", "MT3608", "MT3608", "Package_TO_SOT_SMD:SOT-23-6", {"1": "SW5", "2": "GND", "3": "FB15", "4": "+5V", "5": "+5V", "6": None}, "MT3608 (boost 2 A, 1,2 MHz)")
add("L", "22u", "L", "Inductor_SMD:L_Bourns_SRN6045TA", {"1": "+5V", "2": "SW5"}, "SRN6045TA-220M (22 uH, 2,4 A)")
add("D", "SS34", "D", "Diode_SMD:D_SMA", {"1": "+15R", "2": "SW5"}, "SS34")
R("240k", "+15R", "FB15"); R("10k", "FB15", "GND")         # 0,6 V x (1 + 24) = 15 V
C("22u 25V", "+15R", "GND", "X5R 1206", C1206); C("22u 25V", "+15R", "GND", "X5R 1206", C1206)
C("2u2 50V", "SW5", "CPX", "X7R 1206", C1206)               # charge pump inverting from the switch node
add("D", "SS34", "D", "Diode_SMD:D_SMA", {"1": "GND", "2": "CPX"}, "SS34")
add("D", "SS34", "D", "Diode_SMD:D_SMA", {"1": "CPX", "2": "-15R"}, "SS34")
C("22u 25V", "GND", "-15R", "X5R 1206", C1206); C("22u 25V", "GND", "-15R", "X5R 1206", C1206)
add("U", "L78M12", "LDO", "Package_TO_SOT_SMD:TO-252-2", {"1": "+15R", "2": "GND", "3": "+12V"}, "L78M12CDT (TO-252) : 1 IN, 2 GND, 3 OUT")
add("U", "L79M12", "LDO79", "Package_TO_SOT_SMD:TO-252-2", {"1": "GND", "2": "-15R", "3": "-12V"}, "L79M12CDT (TO-252) : 1 GND, 2 IN, 3 OUT")
C("10u 25V", "+12V", "GND", "X5R/X7R 1206", C1206); C("10u 25V", "GND", "-12V", "X5R/X7R 1206", C1206)
C("100n", "+12V", "GND"); C("100n", "GND", "-12V")
SEC[0] = "ALIMENTATION : 3,3 V"
add("U", "AMS1117-3.3", "LDO3", "Package_TO_SOT_SMD:SOT-223-3_TabPin2", {"3": "+5V", "2": "3V3", "1": "GND"}, "AMS1117-3.3")
C("10u 25V", "3V3", "GND", "X5R/X7R 1206", C1206)
add("FB", "600R", "R", "Inductor_SMD:L_0603_1608Metric", {"1": "3V3", "2": "3V3A"}, "ferrite 600 ohms @ 100 MHz")
C("10u 25V", "3V3A", "GND", "X5R/X7R 1206", C1206); C("100n", "3V3A", "GND")

# ================================================================== RIBBON + REAR BOARD (rev 0.5)
RIB0 = {"1": "VBUS", "2": "VBUS", "3": "GND", "4": "GND", "5": "USB_DP", "6": "USB_DM", "7": "GND", "8": "CC1",
        "9": "CC2", "10": "MIDI_R", "11": "MIDI_T", "12": "LEARN", "13": "LINEJ", "14": None, "15": None, "16": "GND"}
# rev 0.7 : the main-board header moved to the bottom side (no room under the panel) -> its two rows are mirrored,
# so the ribbon pinout is RIB0 with each odd/even pair swapped (pins 13 and 16 free ; pin 16 cut = polarising key)
RIB = {str(k): RIB0[str(k + 1 if k % 2 else k - 1)] for k in range(1, 17)}
IDC = "Connector_IDC:IDC-Header_2x08_P2.54mm_Vertical"
PINH = "Connector_PinHeader_2.54mm:PinHeader_2x08_P2.54mm_Vertical"
SEC[0] = "NAPPE VERS LA CARTE ARRIERE"
add("J", "REAR", "IDC16", PINH, dict(RIB), "barrette 2x8 2,54 mm SOUS la carte (broche 16 coupee = detrompeur) + nappe IDC 16 fils ~12 cm")
BOARD[0] = "REAR"
SEC[0] = "CARTE ARRIERE : NAPPE"
add("J", "MAIN", "IDC16", IDC, dict(RIB), "embase 2x8 2,54 mm")
SEC[0] = "CARTE ARRIERE : USB-C"
add("J", "USB-C", "USBC", "Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12",
    {"A4": "VBUS", "A9": "VBUS", "B4": "VBUS", "B9": "VBUS", "A1": "GND", "A12": "GND", "B1": "GND", "B12": "GND", "S1": "GND",
     "A5": "CC1", "B5": "CC2", "A6": "USB_DP", "B6": "USB_DP", "A7": "USB_DM", "B7": "USB_DM", "A8": None, "B8": None}, "HRO TYPE-C-31-M-12")
R("5k1", "CC1", "GND"); R("5k1", "CC2", "GND")
add("D", "USBLC6-2SC6", "ESD", "Package_TO_SOT_SMD:SOT-23-6", {"1": "USB_DP", "3": "USB_DM", "2": "GND", "5": "VBUS"}, "USBLC6-2SC6 (protection ESD USB)")
C("10u 25V", "VBUS", "GND", "X5R/X7R 1206", C1206)
SEC[0] = "CARTE ARRIERE : PRISES ET LEARN"
add("J", "MIDI IN", "JACKTRS", "Connector_Audio:Jack_3.5mm_PJ320D_Horizontal", {"T": "MIDI_T", "R": "MIDI_R", "S": None}, "PJ-320D (TRS 3,5 mm, MIDI type A)")
add("J", "LINE OUT", "JACKTRS", "Connector_Audio:Jack_6.35mm_Neutrik_NMJ6HCD2_Horizontal", {"T": "LINEJ", "R": "GND", "S": "GND"}, "Neutrik NMJ6HCD2 (6,35 mm TRS, bague a la masse : sortie asymetrique)")
add("J", "PHONES", "JACKTRS", "Connector_Audio:Jack_6.35mm_Neutrik_NMJ4HCD2_Horizontal", {"T": "PHL", "R": "PHR", "S": "GND"}, "jack 6,35 mm stereo horizontal")
P[-1]["removed"] = True
add("SW", "LEARN", "TACT", "Button_Switch_THT:SW_Tactile_SPST_Angled_PTS645Vx39-2LFS", {"1": "LEARN", "2": "GND", "3": None, "4": None}, "C&K PTS645VK392LFS (angle droit, tige 3,85 mm, en stock JLCPCB)")
BOARD[0] = "MAIN"

# ================================================================== rev 0.9 : fixes found by the SPICE simulation
# (added at the end of the list so that every existing reference keeps its number)
C0G = "C0G/NP0 0603"
for n in (1, 2, 3):
    pre = f"V{n}_"; SEC[0] = f"VCO {n} (ocTavio VCO 921 rev 0.4, sans FM/PWM/BLEND)"; BOARD[0] = "MAIN"
    # 1) reset comparator : AC positive feedback -> clean one-shot (without it the ramp stalls at the threshold)
    R("10k", pre + "RAMP", pre + "CMPP", "rampe -> comparateur de remise a zero (rev 0.9)")
    C("100p", pre + "RSTQ", pre + "CMPP", C0G + " : reaction positive du comparateur (rev 0.9)")
    C("330p", pre + "CMPP", "GND", C0G + " : diviseur capacitif, garde l'entree entre les rails (rev 0.9)")
SEC[0] = "VCF ladder 24 dB (ocTavio VCF rev 0.3, fixe en LP)"
R("220k", "F_Q0RB", "GND", "equilibre la base droite de l'echelle (= R197 a gauche) : supprime l'offset DC (rev 0.9)")
for p in P:
    pins = p["pins"]
    if p["kind"] == "TL074" and str(pins.get("14", "")).endswith("_RSTQ") and str(pins.get("12", "")).endswith("_RAMP"):
        pins["12"] = pins["12"][:-4] + "CMPP"                         # comparator + input now behind 10k
    if p["kind"] == "JFET" and str(pins.get("1", "")).endswith("_RAMP"):
        pins["1"] = pins["1"][:-4] + "HFC"                           # JFET directly across the integration cap
    if p["kind"] == "R" and p["val"] == "10k" and pins.get("1") == "+12V" and str(pins.get("2", "")).endswith("_N2"):
        p["val"] = "14k"; p["mpn"] = "echelle RANGE decalee de -4 V : DAC 0 V = ~16 Hz en 8' (rev 0.9)"
    if p["kind"] == "R" and p["val"] == "4k99" and pins.get("2") == "-12V" and str(pins.get("1", "")).endswith("_NM7"):
        p["val"] = "1k"; p["mpn"] = "echelle RANGE decalee de -4 V (rev 0.9)"
    if p["kind"] == "R" and p["val"] == "100k" and pins.get("1") == "F_OC" and pins.get("2") == "GND":
        p["val"] = "1k"; p["mpn"] = "sortie VCF basse impedance : plus de DC a l'entree du VCA (rev 0.9)"
    if p["kind"] == "C" and p["val"] == "2u2" and pins.get("1") == "F_OBUF":
        p["val"] = "22u"; p["mpn"] = "X5R 25 V 1206 (coupure 7 Hz avec 1k) (rev 0.9)"
    # sine shaper : its output (SINO) goes nowhere in the Little Moon -> not fitted (saves 3 x 24 mA on the +-12 V)
    if p["sec"].startswith("VCO") and p["kind"] in ("TRIM", "R", "DUALNPN"):
        nets = [v for v in pins.values() if v]
        if any(v.endswith(("_SINT", "_SB1", "_SB2", "_SE")) for v in nets) and not any(v.endswith("_EN") for v in nets):
            p["dnp"] = True; p["mpn"] = "NON MONTE (sinus inutilise) " + p["mpn"]

# ================================================================== global renumbering
order = {"R": 0}
newref = {}
for p in P:
    pfx = re.match(r"N?([A-Z]+)", p["ref"]).group(1)
    pfx = {"Z": "D"}.get(pfx, pfx)
    if p["kind"] in ("DUALNPN", "NPN", "JFET") and pfx == "U": pfx = "Q"
    order[pfx] = order.get(pfx, 0) + 1
    p["ref"] = f"{pfx}{order[pfx]}"

# ================================================================== rev 0.8 : fewer JLCPCB "Extended" part types
for p in P:
    if p["val"] == "TL062":                       # TL072 is a JLCPCB Basic part, same pinout (+1 mA per amp)
        p["val"] = "TL072"; p["mpn"] = "TL072CDT (piece Basic JLCPCB)"
    elif p["val"] == "562": p["val"] = "560"      # -0.4 %
    elif p["val"] == "23k7": p["val"] = "24k"     # +1.3 %, VCA expo bias
    elif p["val"] in ("15k 0.1%", "10k 0.1%"):    # DAC x2.5 gain : calibrated in firmware, 1 % is enough
        p["val"] = p["val"].split()[0]; p["mpn"] = "1 % (gain du DAC calibre dans le firmware)"
    elif p["val"] == "14k" and p["fp"].endswith("R_0805_2012Metric"):
        p["fp"] = R0603                           # same part type as the VCO 14k
json.dump([p for p in P if not p.get("removed")], open(f"{OUT}/netlist.json", "w"), indent=0)
print(len(P), "parts")
