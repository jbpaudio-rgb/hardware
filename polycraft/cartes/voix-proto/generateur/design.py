"""Polycraft v2 - carte voix prototype (1 voix entièrement analogique).

Une voix complète du Polycraft v2, pour valider le circuit avant la carte voix v2 (2 voix par carte) :
  VCO AS3340 (circuit Polymoon) -> mélangeur SSI2164 (SAW / TRI / PULSE) -> filtre KHN SSI2164 LP/BP
  (repris tel quel de la carte voix v1) -> VCA (cellule 4 de la même SSI2164) -> sortie.
  Deux AS3310 : ENV MOD (filtre, dosée par la cellule 4 de la SSI2164 du mélangeur) et ENV (ampli).

Toutes les tensions de contrôle arrivent sur la nappe J1 (2x20, brochage prévu pour la v2), en 0 à 5 V.
Chacune a une valeur par défaut (résistances de 10k vers +5 V ou GND) : sans nappe, avec seulement
une alimentation Eurorack (J2) et les jacks PITCH / GATE / OUT, la voix joue un son de dent de scie filtré.

Coordonnées en mm sur la carte, origine en haut à gauche, y vers le bas. La carte KiCad ajoute OFFSET.
"""

NAME = "polycraft-voix-proto"
TITLE = "ocTavio Polycraft v2 - voix prototype"
OFFSET = (20.0, 20.0)
LIB = "/home/claude/lib"
ENC_C = []
PLANES = ("GND", "+12V")          # In1.Cu = GND, In2.Cu = +12V
POWER_NETS = ("-12V", "-5V", "+5VL", "EUR12P", "EUR12N")
MID_NETS = ()
TEXT_POS = (95, 90)
W, H = 142.0, 97.0

FP = {
    "R0603": f"{LIB}/fp/Resistor_SMD.pretty/R_0603_1608Metric.kicad_mod",
    "C0603": f"{LIB}/fp/Capacitor_SMD.pretty/C_0603_1608Metric.kicad_mod",
    "C0805": f"{LIB}/fp/Capacitor_SMD.pretty/C_0805_2012Metric.kicad_mod",
    "C1206": f"{LIB}/fp/Capacitor_SMD.pretty/C_1206_3216Metric.kicad_mod",
    "SOIC8": f"{LIB}/fp/Package_SO.pretty/SOIC-8_3.9x4.9mm_P1.27mm.kicad_mod",
    "SOIC14": f"{LIB}/fp/Package_SO.pretty/SOIC-14_3.9x8.7mm_P1.27mm.kicad_mod",
    "SOIC16": f"{LIB}/fp/Package_SO.pretty/SOIC-16_3.9x9.9mm_P1.27mm.kicad_mod",
    "SOD123": f"{LIB}/fp/Diode_SMD.pretty/D_SOD-123.kicad_mod",
    "SMA": f"{LIB}/fp/Diode_SMD.pretty/D_SMA.kicad_mod",
    "SOT89": f"{LIB}/fp/Package_TO_SOT_SMD.pretty/SOT-89-3.kicad_mod",
    "IDC40": f"{LIB}/fp/Connector_IDC.pretty/IDC-Header_2x20_P2.54mm_Vertical.kicad_mod",
    "IDC10": f"{LIB}/fp/Connector_IDC.pretty/IDC-Header_2x05_P2.54mm_Vertical.kicad_mod",
    "JACK": f"{LIB}/fp/Connector_Audio.pretty/Jack_3.5mm_QingPu_WQP-PJ398SM_Vertical_CircularHoles.kicad_mod",
    "TRIM": f"{LIB}/fp/Potentiometer_THT.pretty/Potentiometer_Bourns_3296W_Vertical.kicad_mod",
    "HOLE": f"{LIB}/fp/MountingHole.pretty/MountingHole_3.2mm_M3.kicad_mod",
}
FPNAME = {
    "R0603": "Resistor_SMD:R_0603_1608Metric", "C0603": "Capacitor_SMD:C_0603_1608Metric",
    "C0805": "Capacitor_SMD:C_0805_2012Metric", "C1206": "Capacitor_SMD:C_1206_3216Metric",
    "SOIC8": "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", "SOIC14": "Package_SO:SOIC-14_3.9x8.7mm_P1.27mm",
    "SOIC16": "Package_SO:SOIC-16_3.9x9.9mm_P1.27mm", "SOD123": "Diode_SMD:D_SOD-123",
    "SMA": "Diode_SMD:D_SMA", "SOT89": "Package_TO_SOT_SMD:SOT-89-3",
    "IDC40": "Connector_IDC:IDC-Header_2x20_P2.54mm_Vertical",
    "IDC10": "Connector_IDC:IDC-Header_2x05_P2.54mm_Vertical",
    "JACK": "Connector_Audio:Jack_3.5mm_QingPu_WQP-PJ398SM_Vertical_CircularHoles",
    "TRIM": "Potentiometer_THT:Potentiometer_Bourns_3296W_Vertical",
    "HOLE": "MountingHole:MountingHole_3.2mm_M3",
}

# "?" = numéro LCSC à confirmer dans le compte JLCPCB. Passifs sans numéro : l'outil BOM de JLCPCB
# les associe par valeur et boîtier.
LCSC = {"TL074CDR": "C12594", "DG419DY-T1-E3": "C6581", "SSI2164": "C9900088938?",
        "SS14": "C2480", "B5819W": "C8598?", "78L05 (SOT-89)": "C71136?", "79L05 (SOT-89)": "C155612?",
        "BZT52C2V7": "C173398?"}

parts = []


def add(ref, fp, value, x, y, rot=0, pads=None, sym=None, dnp=False, lcsc=None, hand=False):
    parts.append(dict(ref=ref, fp=fp, value=value, x=x, y=y, rot=rot, pads=pads or {}, sym=sym,
                      dnp=dnp, hand=hand, lcsc=lcsc if lcsc is not None else LCSC.get(value, "")))


_n = {"R": 0, "C": 0, "D": 0}
CLUSTERS = {}


def cluster(name, x0, y0, cols, dx=3.6, dy=2.4):
    CLUSTERS[name] = dict(x0=x0, y0=y0, cols=cols, dx=dx, dy=dy, i=0)


def slot(name):
    c = CLUSTERS[name]
    k = c["i"]
    c["i"] += 1
    return c["x0"] + (k % c["cols"]) * c["dx"], c["y0"] + (k // c["cols"]) * c["dy"]


def R(value, a, b, where):
    _n["R"] += 1
    x, y = slot(where)
    add(f"R{_n['R']}", "R0603", value, x, y, 0, {"1": a, "2": b}, sym=("R", ["1", "2"]))


def C(value, a, b, where, fp="C0603"):
    _n["C"] += 1
    x, y = slot(where)
    add(f"C{_n['C']}", fp, value, x, y, 0, {"1": a, "2": b}, sym=("C", ["1", "2"]))


def Dd(value, k, a, where):
    """Diode SOD-123 : pad 1 = cathode, pad 2 = anode."""
    _n["D"] += 1
    x, y = slot(where)
    add(f"D{_n['D']}", "SOD123", value, x, y, 0, {"1": k, "2": a}, sym=(value, ["1", "2"]))


TL = {"1": "OUT1", "2": "IN1-", "3": "IN1+", "4": "V+", "5": "IN2+", "6": "IN2-", "7": "OUT2", "8": "OUT3",
      "9": "IN3-", "10": "IN3+", "11": "V-", "12": "IN4+", "13": "IN4-", "14": "OUT4"}
SSI = {"1": "MODE", "2": "IIN1", "3": "VC1", "4": "IOUT1", "5": "IOUT2", "6": "VC2", "7": "IIN2", "8": "GND",
       "9": "V-", "10": "IIN3", "11": "VC3", "12": "IOUT3", "13": "IOUT4", "14": "VC4", "15": "IIN4", "16": "V+"}
DG = {"1": "D", "2": "S1", "3": "GND", "4": "V+", "5": "VL", "6": "IN", "7": "V-", "8": "S2"}
VCO = {"1": "SCALE1", "2": "SCALE2", "3": "VEE", "4": "PULSE", "5": "PWM", "6": "HSYNC", "7": "HFTRK",
       "8": "SAW", "9": "SSYNC", "10": "TRI", "11": "CAP", "12": "GND", "13": "LINFM", "14": "SCALE",
       "15": "FREQCV", "16": "VCC"}
EG = {"1": "CAP", "2": "ENVOUT", "3": "VP", "4": "GATE", "5": "TRIG", "6": "VEE", "7": "PWRGND", "8": "CCOMP",
      "9": "SUS", "10": "IIN", "11": "VCC", "12": "DEC", "13": "REL", "14": "GND", "15": "ATK", "16": "ATKOUT"}
PIN_NAMES = {}

# ================= connecteurs =================
# J1 : nappe 2x20 vers la future carte principale v2 (brochage de la carte voix v2, une voix)
J1_PINS = {1: "+12V", 2: "+12V", 3: "GND", 4: "GND", 5: "-12V", 6: "-12V", 7: "GND", 8: "GND",
           9: "PITCH", 10: "GND", 11: "GATE", 12: "GND", 13: "CUT", 14: "VEL", 15: "TUNE", 16: "OUT",
           17: "RES", 18: "LPBP", 19: "MSAW", 20: "MTRI", 21: "MPUL", 22: "PWM", 23: "EAMT", 24: "GND",
           25: "AA", 26: "AD", 27: "AS", 28: "AR", 29: "FA", 30: "FD", 31: "FS", 32: "FR"}
for k in range(33, 41):
    J1_PINS[k] = "GND"
add("J1", "IDC40", "IDC 2x20", 6.0, 12.7, 0, {str(k): v for k, v in J1_PINS.items()},
    sym=("Nappe vers la carte principale v2", [str(k) for k in range(1, 41)]), lcsc="", hand=True)
PIN_NAMES["J1"] = {str(k): v for k, v in J1_PINS.items()}

# J2 : alimentation Eurorack 2x5 pour le banc d'essai (diodes contre l'inversion)
J2_PINS = {1: "EUR12N", 2: "EUR12N", 3: "GND", 4: "GND", 5: "GND", 6: "GND", 7: "GND", 8: "GND",
           9: "EUR12P", 10: "EUR12P"}
add("J2", "IDC10", "Eurorack 2x5", 8.0, 73.0, 0, {str(k): v for k, v in J2_PINS.items()},
    sym=("Alim Eurorack (banc)", [str(k) for k in range(1, 11)]), lcsc="", hand=True)
PIN_NAMES["J2"] = {"1": "-12V", "2": "-12V", "9": "+12V", "10": "+12V"}

# Jacks de banc : PITCH (1V/oct), GATE, OUT. TN = contact de repos de la pointe.
add("J3", "JACK", "PJ398SM", 134.0, 6.0, 0, {"S": "GND", "TN": "GND", "T": "JPITCH"},
    sym=("Jack PITCH 1V/oct", ["T", "S", "TN"]), lcsc="", hand=True)
add("J4", "JACK", "PJ398SM", 134.0, 28.0, 0, {"S": "GND", "TN": "GND", "T": "JGATE"},
    sym=("Jack GATE", ["T", "S", "TN"]), lcsc="", hand=True)
add("J5", "JACK", "PJ398SM", 134.0, 50.0, 0, {"S": "GND", "T": "JOUT"},
    sym=("Jack OUT", ["T", "S", "TN"]), lcsc="", hand=True)
for i, (hx, hy) in enumerate([(3.5, 3.5), (W - 3.5, H - 3.5), (3.5, H - 3.5), (125.5, 3.5)]):
    add(f"H{i + 1}", "HOLE", "M3", hx, hy, 0, {}, sym=None, dnp=True, lcsc="")

# ================= alimentation =================
cluster("PW", 16.0, 70.0, 3, dx=4.2, dy=3.0)
add("D1", "SMA", "SS14", 30.0, 70.5, 0, {"1": "+12V", "2": "EUR12P"}, sym=("SS14", ["1", "2"]))
add("D2", "SMA", "SS14", 30.0, 76.5, 0, {"1": "EUR12N", "2": "-12V"}, sym=("SS14", ["1", "2"]))
_n["D"] = 2
C("10uF", "+12V", "GND", "PW", fp="C0805")
C("10uF", "GND", "-12V", "PW", fp="C0805")
C("100nF", "+12V", "GND", "PW")
C("100nF", "GND", "-12V", "PW")
# 78L05 : 1 = OUT, 2 = GND (languette), 3 = IN.  79L05 : 1 = GND, 2 = IN (languette), 3 = OUT.
add("U11", "SOT89", "78L05 (SOT-89)", 18.0, 86.0, 0, {"1": "+5VL", "2": "GND", "3": "+12V"},
    sym=("78L05", ["1", "2", "3"]))
add("U12", "SOT89", "79L05 (SOT-89)", 28.0, 86.0, 0, {"1": "GND", "2": "-12V", "3": "-5V"},
    sym=("79L05", ["1", "2", "3"]))
PIN_NAMES["U11"] = {"1": "OUT", "2": "GND", "3": "IN"}
PIN_NAMES["U12"] = {"1": "GND", "2": "IN", "3": "OUT"}
cluster("RG", 33.0, 82.0, 2, dx=3.6, dy=2.4)
C("100nF", "+12V", "GND", "RG")
C("1uF", "+5VL", "GND", "RG")
C("100nF", "GND", "-12V", "RG")
C("1uF", "GND", "-5V", "RG")

# ================= valeurs par défaut des tensions de contrôle (10k) =================
cluster("DEF", 13.8, 30.0, 4)
UP, DN, MID = "up", "dn", "mid"
DEFAULTS = [("PITCH", DN), ("CUT", MID), ("VEL", UP), ("RES", UP), ("MSAW", UP), ("MTRI", DN), ("MPUL", DN),
            ("PWM", MID), ("EAMT", MID), ("AA", UP), ("AD", MID), ("AS", MID), ("AR", MID), ("FA", UP),
            ("FD", MID), ("FS", MID), ("FR", MID)]
for net, kind in DEFAULTS:
    if kind in (UP, MID):
        R("10k", "+5VL", net, "DEF")
    if kind in (DN, MID):
        R("10k", net, "GND", "DEF")
R("100k", "LPBP", "GND", "DEF")
R("100k", "GATE", "GND", "DEF")

# ================= VCO : U1 AS3340 en +12 V / -5 V =================
add("U1", "SOIC16", "AS3340", 38.0, 17.0, 0,
    {"1": "SC1", "2": "SC2", "3": "-5V", "4": "PULSE", "5": "PWMP", "7": "HFT", "8": "SAW", "9": "SSY",
     "10": "TRI", "11": "VCAP", "12": "GND", "13": "LFM", "14": "SCL", "15": "FCV", "16": "+12V"},
    sym=("AS3340", list(VCO)), lcsc="", hand=True)
PIN_NAMES["U1"] = VCO
cluster("VL", 14.0, 6.0, 4)
cluster("VR", 45.0, 6.0, 3)
R("24k", "SC1", "SC1T", "VL")
R("5k6", "SC2", "-5V", "VL")
R("1k8", "SCL", "GND", "VL")
C("1nF", "VCAP", "GND", "VL", fp="C0805")      # condensateur de timing : C0G
C("1nF", "SSY", "GND", "VL")
R("1M5", "+12V", "LFM", "VL")
R("470", "LFM", "LFMB", "VL")
C("10nF", "LFMB", "GND", "VL")
C("100nF", "GND", "-5V", "VL")
R("1k", "PWM", "PWMP", "VL")
C("10nF", "PWMP", "GND", "VL")
R("10k", "PULSE", "GND", "VL")
# sommateur de fréquence (broche 15)
R("100k", "PITCH", "FCV", "VR")
R("100k", "JPITCH", "FCV", "VR")
R("100k", "TUNEW", "FCV", "VR")
R("360k", "+12V", "FCV", "VR")
R("470", "FCV", "FCVB", "VR")
C("10nF", "FCVB", "GND", "VR")
R("560k", "HFW", "FCV", "VR")
C("100nF", "+12V", "GND", "VR")
# accordage automatique : pulse 0 à 10,7 V -> 0 à 3 V vers le Teensy
R("100k", "PULSE", "TUNE", "VR")
R("39k", "TUNE", "GND", "VR")
# trimmers multitours 3296W : pad 1 et 3 = extrémités, pad 2 = curseur
add("RV1", "TRIM", "10k (ECHELLE)", 34.0, 36.0, 0, {"1": "SC1T", "2": "-5V", "3": "-5V"},
    sym=("Trimmer ECHELLE 1V/oct", ["1", "2", "3"]), lcsc="", hand=True)
add("RV2", "TRIM", "10k (HF)", 46.0, 36.0, 0, {"1": "HFT", "2": "HFW", "3": "GND"},
    sym=("Trimmer HF", ["1", "2", "3"]), lcsc="", hand=True)
add("RV3", "TRIM", "100k (ACCORD)", 58.0, 36.0, 0, {"1": "+5VL", "2": "TUNEW", "3": "GND"},
    sym=("Trimmer ACCORD", ["1", "2", "3"]), lcsc="", hand=True)

# ================= mélangeur : U2 SSI2164 (SAW, TRI, PULSE, ENV AMT) + U9 TL074 =================
cluster("MX", 55.5, 5.0, 1, dy=2.6)
C("10uF", "SAW", "SAWAC", "MX", fp="C0805")
R("10k", "SAWAC", "GND", "MX")
C("10uF", "TRI", "TRIAC", "MX", fp="C0805")
R("10k", "TRIAC", "GND", "MX")
C("10uF", "PULSE", "PULAC", "MX", fp="C0805")
R("10k", "PULAC", "GND", "MX")
add("U2", "SOIC16", "SSI2164", 64.0, 17.0, 0,
    {"1": "MMODE", "2": "MIN1", "3": "MVC1", "4": "MIXSUM", "5": "MIXSUM", "6": "MVC2", "7": "MIN2",
     "8": "GND", "9": "-12V", "10": "MIN3", "11": "MVC3", "12": "MIXSUM", "13": "CS", "14": "MVC4",
     "15": "MIN4", "16": "+12V"}, sym=("SSI2164 (melangeur)", list(SSI)))
PIN_NAMES["U2"] = SSI
cluster("MR", 70.0, 7.0, 3)
R("100k", "SAWAC", "MIN1", "MR")       # dent de scie ±4 V   -> ±40 µA
R("51k", "TRIAC", "MIN2", "MR")        # triangle ±2 V       -> ±39 µA
R("130k", "PULAC", "MIN3", "MR")       # pulse ±5,3 V        -> ±41 µA
R("100k", "FENV", "MIN4", "MR")        # ENV MOD 0 à 5 V vers le sommateur de cutoff (CS)
R("11k", "+12V", "MMODE", "MR")        # classe A
C("100nF", "+12V", "GND", "MR")
C("100nF", "GND", "-12V", "MR")
for i, cvn in ((1, "CVSAW"), (2, "CVTRI"), (3, "CVPUL"), (4, "CVEAMT")):
    R("1k", cvn, f"MVC{i}", "MR")
    C("10nF", f"MVC{i}", "GND", "MR")
# U9 : A = convertisseur courant-tension du mélange, B/C/D = mises à l'échelle SAW/TRI/PULSE
add("U9", "SOIC14", "TL074CDR", 84.0, 17.0, 0,
    {"1": "AUD", "2": "MIXSUM", "3": "GND", "4": "+12V", "5": "GND", "6": "SS_SAW", "7": "CVSAW",
     "8": "CVTRI", "9": "SS_TRI", "10": "GND", "11": "-12V", "12": "GND", "13": "SS_PUL", "14": "CVPUL"},
    sym=("TL074 (melange)", list(TL)))
PIN_NAMES["U9"] = TL
cluster("U9", 89.5, 7.0, 3)
R("47k", "MIXSUM", "AUD", "U9")
C("100pF", "MIXSUM", "AUD", "U9")
# échelle VCA (comme la carte voix v1) : Vc = 3,3 - 0,665 x V  (5 V = 0 dB, 0 V = coupé)
for src, ss, cv in (("MSAW", "SS_SAW", "CVSAW"), ("MTRI", "SS_TRI", "CVTRI"), ("MPUL", "SS_PUL", "CVPUL")):
    R("100k", src, ss, "U9")
    R("66.5k", ss, cv, "U9")
    R("243k", "-12V", ss, "U9")
C("100nF", "+12V", "GND", "U9")
C("100nF", "GND", "-12V", "U9")

# ================= filtre KHN + VCA : U5 TL074, U6 SSI2164, U7 DG419 (carte voix v1) =================
add("U5", "SOIC14", "TL074CDR", 102.0, 17.0, 0,
    {"1": "HP", "2": "SUM", "3": "GND", "4": "+12V", "5": "GND", "6": "INT1", "7": "BP",
     "8": "LP", "9": "INT2", "10": "GND", "11": "-12V", "12": "GND", "13": "INV", "14": "BPI"},
    sym=("TL074 (filtre)", list(TL)))
PIN_NAMES["U5"] = TL
add("U6", "SOIC16", "SSI2164", 120.0, 17.0, 0,
    {"1": "FMODE", "2": "IIN1", "3": "VCF", "4": "INT1", "5": "INT2", "6": "VCF", "7": "IIN2", "8": "GND",
     "9": "-12V", "10": "IIN3", "11": "VRES", "12": "SUM", "13": "OIV", "14": "VVCA", "15": "IIN4",
     "16": "+12V"}, sym=("SSI2164 (filtre + VCA)", list(SSI)))
PIN_NAMES["U6"] = SSI
cluster("FL", 107.3, 7.0, 3)
cluster("FR", 125.6, 10.0, 1)
cluster("FZ", 96.0, 28.0, 3, dx=5.0)
R("62k", "AUD", "SUM", "FL")
R("30k", "LP", "SUM", "FL")
R("30k", "SUM", "HP", "FL")
C("100pF", "SUM", "HP", "FL")
R("30k", "HP", "IIN1", "FL")
R("30k", "BP", "INV", "FL")
R("30k", "INV", "BPI", "FL")
C("2.7nF", "INT1", "BP", "FL")
C("2.7nF", "INT2", "LP", "FL")
R("30k", "BP", "IIN2", "FL")
R("30k", "BPI", "IIN3", "FL")
C("100nF", "+12V", "GND", "FL")
C("100nF", "GND", "-12V", "FL")
Dd("BZT52C2V7", "SUM", "ZM", "FZ")      # zeners tête-bêche : limitent l'auto-oscillation
Dd("BZT52C2V7", "HP", "ZM", "FZ")
R("11k", "+12V", "FMODE", "FR")
C("100nF", "+12V", "GND", "FR")
C("100nF", "GND", "-12V", "FR")
R("30k", "SEL", "IIN4", "FR")
cluster("FC", 108.0, 27.0, 3)
R("1k", "CVF", "VCF", "FC")
C("10nF", "VCF", "GND", "FC")
R("1k", "CVA", "VVCA", "FC")
C("10nF", "VVCA", "GND", "FC")
R("1k", "CVR", "VRES", "FC")
C("10nF", "VRES", "GND", "FC")
add("U7", "SOIC8", "DG419DY-T1-E3", 122.0, 40.0, 0,
    {"1": "SEL", "2": "LP", "3": "GND", "4": "+12V", "5": "+5VL", "6": "LPBP", "7": "-12V", "8": "BPI"},
    sym=("DG419 (LP/BP)", list(DG)))
PIN_NAMES["U7"] = DG
cluster("DG", 113.0, 36.0, 2)
C("100nF", "+12V", "GND", "DG")
C("100nF", "GND", "-12V", "DG")
C("100nF", "+5VL", "GND", "DG")

# ================= U10 : échelles ENV AMT, CUTOFF, VCA (+ vélocité), RESONANCE =================
add("U10", "SOIC14", "TL074CDR", 84.0, 47.0, 0,
    {"1": "CVEAMT", "2": "SS_EA", "3": "GND", "4": "+12V", "5": "GND", "6": "CS", "7": "CVF",
     "8": "CVA", "9": "VS", "10": "GND", "11": "-12V", "12": "GND", "13": "RS", "14": "CVR"},
    sym=("TL074 (echelles)", list(TL)))
PIN_NAMES["U10"] = TL
cluster("SL", 68.0, 40.0, 4)
cluster("SR", 89.5, 40.0, 3)
# ENV AMT : même échelle que les VCA du mélange
R("100k", "EAMT", "SS_EA", "SL")
R("66.5k", "SS_EA", "CVEAMT", "SL")
R("243k", "-12V", "SS_EA", "SL")
# CUTOFF (carte voix v1) : Vc = 1,35 - 0,40 x V ; le courant de l'ENV MOD (U2 broche 13) entre aussi dans CS
R("100k", "CUT", "CS", "SL")
R("40.2k", "CS", "CVF", "SL")
R("357k", "-12V", "CS", "SL")
C("100nF", "+12V", "GND", "SL")
C("100nF", "GND", "-12V", "SL")
# VCA : Vc = 3,99 - 0,665 x ENV - 0,133 x VEL  (ENV = VEL = 5 V -> 0 dB ; VEL = 0 -> -20 dB)
R("100k", "AENV", "VS", "SR")
R("499k", "VEL", "VS", "SR")
R("66.5k", "VS", "CVA", "SR")
R("200k", "-12V", "VS", "SR")
# RESONANCE (carte voix v1) : le Teensy envoie 5 V - RES
R("100k", "RES", "RS", "SR")
R("34k", "RS", "CVR", "SR")
R("274k", "-12V", "RS", "SR")

# ================= U8 : sortie (convertisseur courant-tension) =================
add("U8", "SOIC14", "TL074CDR", 104.0, 52.0, 0,
    {"1": "OUT", "2": "OIV", "3": "GND", "4": "+12V", "5": "GND", "6": "U8B", "7": "U8B",
     "8": "U8C", "9": "U8C", "10": "GND", "11": "-12V", "12": "GND", "13": "U8D", "14": "U8D"},
    sym=("TL074 (sortie)", list(TL)))
PIN_NAMES["U8"] = TL
cluster("OU", 109.5, 46.0, 3)
R("30k", "OIV", "OUT", "OU")
C("100pF", "OIV", "OUT", "OU")
R("1k", "OUT", "JOUT", "OU")
C("100nF", "+12V", "GND", "OU")
C("100nF", "GND", "-12V", "OU")

# ================= enveloppes : U3 = ENV MOD (filtre), U4 = ENV (ampli), AS3310 =================
# temps A, D, R : la broche attend 0 à -240 mV (0 = rapide). Réseau passif depuis 0 à 5 V :
#   entrée -> 18,7k -> broche ; -5 V -> 18,7k -> broche ; broche -> 1k -> GND
#   5 V -> 0 mV (rapide, ~1,4 ms) ; 0 V -> -241 mV (lent, ~13 s)
cluster("GT", 97.0, 64.0, 3, dx=5.2)
Dd("B5819W", "GATEN", "GATE", "GT")       # OU à diodes : nappe ou jack
Dd("B5819W", "GATEN", "JGATE", "GT")
R("100k", "GATEN", "GND", "GT")


def envelope(u, x, tag, out, a, d, s, r, cl_left, cl_right):
    add(u, "SOIC16", "AS3310", x, 74.0, 0,
        {"1": f"{tag}CAP", "2": out, "4": "GATEN", "5": f"{tag}TRIG", "6": f"{tag}VEE", "7": "GND",
         "8": f"{tag}CC", "9": f"{tag}SP", "10": f"{tag}IIN", "11": "+12V", "12": f"{tag}DP", "13": f"{tag}RP",
         "14": "GND", "15": f"{tag}AP"}, sym=(f"AS3310 ({tag})", list(EG)), lcsc="", hand=True)
    PIN_NAMES[u] = EG
    C("47nF", f"{tag}CAP", "GND", cl_left, fp="C0805")   # timing : C0G
    R("30k", out, f"{tag}IIN", cl_left)
    C("2.7nF", "GATEN", f"{tag}TRIG", cl_left)
    R("470", f"{tag}VEE", "-12V", cl_left)
    C("10nF", f"{tag}CC", "GND", cl_left)
    C("100nF", "+12V", "GND", cl_left)
    R("1k", s, f"{tag}SP", cl_left)
    for src, pin in ((a, f"{tag}AP"), (d, f"{tag}DP"), (r, f"{tag}RP")):
        R("18.7k", src, pin, cl_right)
        R("18.7k", "-5V", pin, cl_right)
        R("1k", pin, "GND", cl_right)


cluster("E1L", 25.0, 62.0, 3)
cluster("E1R", 45.6, 64.0, 3)
cluster("E2L", 57.0, 62.0, 3)
cluster("E2R", 77.6, 64.0, 3)
envelope("U3", 40.0, "F", "FENV", "FA", "FD", "FS", "FR", "E1L", "E1R")
envelope("U4", 72.0, "A", "AENV", "AA", "AD", "AS", "AR", "E2L", "E2R")

OUTLINE = [(0, 0), (W, 0), (W, H), (0, H)]
OUTLINE_IN = [(0.5, 0.5), (W - 0.5, 0.5), (W - 0.5, H - 0.5), (0.5, H - 0.5)]

if __name__ == "__main__":
    nets = sorted({n for p in parts for n in p["pads"].values()})
    print(len(parts), "parts,", len(nets), "nets")
    from collections import Counter
    cnt = Counter(n for p in parts for n in p["pads"].values())
    print("single-pin nets:", [n for n, k in cnt.items() if k < 2])
    for k, c in CLUSTERS.items():
        print(k, c["i"], "slots, last at", (round(c["x0"] + ((c["i"] - 1) % c["cols"]) * c["dx"], 1),
                                            round(c["y0"] + ((c["i"] - 1) // c["cols"]) * c["dy"], 1)))
