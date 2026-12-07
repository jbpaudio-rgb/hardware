"""Polycraft voice card: two voices per board (three identical boards make the six voices).

Each voice: a 12 dB/oct KHN state-variable filter built on one SSI2164 (cells 1 and 2 = integrators,
cell 3 = damping / resonance, cell 4 = the voice VCA), a DG419 that picks LP or BP, and the CV scalers
that turn the main board's 0-5 V DAC outputs into SSI2164 control voltages (-33 mV/dB).

Coordinates are board millimetres, origin top-left, y down. The KiCad board adds OFFSET.
Voice A occupies the top half, voice B the bottom half; the ribbon connector J1 is on the left edge.
"""

OFFSET = (20.0, 20.0)
LIB = "/home/claude/lib"
ENC_C = []
PLANES = ("GND", "+12V")          # In1.Cu = GND, In2.Cu = +12V
POWER_NETS = ("-12V", "+5V")
MID_NETS = ()
TEXT_POS = (60, 77)

FP = {
    "R0603": f"{LIB}/fp/Resistor_SMD.pretty/R_0603_1608Metric.kicad_mod",
    "C0603": f"{LIB}/fp/Capacitor_SMD.pretty/C_0603_1608Metric.kicad_mod",
    "C0805": f"{LIB}/fp/Capacitor_SMD.pretty/C_0805_2012Metric.kicad_mod",
    "SOIC8": f"{LIB}/fp/Package_SO.pretty/SOIC-8_3.9x4.9mm_P1.27mm.kicad_mod",
    "SOIC14": f"{LIB}/fp/Package_SO.pretty/SOIC-14_3.9x8.7mm_P1.27mm.kicad_mod",
    "SOIC16": f"{LIB}/fp/Package_SO.pretty/SOIC-16_3.9x9.9mm_P1.27mm.kicad_mod",
    "SOD123": f"{LIB}/fp/Diode_SMD.pretty/D_SOD-123.kicad_mod",
    "IDC20": f"{LIB}/fp/Connector_IDC.pretty/IDC-Header_2x10_P2.54mm_Vertical.kicad_mod",
    "HOLE": f"{LIB}/fp/MountingHole.pretty/MountingHole_3.2mm_M3.kicad_mod",
}
FPNAME = {
    "R0603": "Resistor_SMD:R_0603_1608Metric", "C0603": "Capacitor_SMD:C_0603_1608Metric",
    "C0805": "Capacitor_SMD:C_0805_2012Metric",
    "SOIC8": "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", "SOIC14": "Package_SO:SOIC-14_3.9x8.7mm_P1.27mm",
    "SOIC16": "Package_SO:SOIC-16_3.9x9.9mm_P1.27mm", "SOD123": "Diode_SMD:D_SOD-123",
    "IDC20": "Connector_IDC:IDC-Header_2x10_P2.54mm_Vertical", "HOLE": "MountingHole:MountingHole_3.2mm_M3",
}

# ICs are pinned to known LCSC parts. Passives are left blank on purpose: JLCPCB's BOM tool matches
# 1 % 0603 resistors and C0G / X7R capacitors by value and footprint. "?" = to confirm in the JLCPCB account.
LCSC = {"TL074CDR": "C12594", "DG419DY-T1-E3": "C6581", "SSI2164": "C9900088938?"}

parts = []


def add(ref, fp, value, x, y, rot=0, pads=None, sym=None, dnp=False, lcsc=None):
    parts.append(dict(ref=ref, fp=fp, value=value, x=x, y=y, rot=rot, pads=pads or {}, sym=sym,
                      dnp=dnp, lcsc=lcsc if lcsc is not None else LCSC.get(value, "")))


_n = {"R": 0, "C": 0, "D": 0}

# ---- passive packing: each cluster is a small grid of 0603 slots next to the IC it serves ----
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


def Z(value, k, a, where):
    _n["D"] += 1
    x, y = slot(where)
    add(f"D{_n['D']}", "SOD123", value, x, y, 0, {"1": k, "2": a}, sym=("Zener", ["1", "2"]))


# ---------------- ribbon connector to the main board ----------------
# 2x10 IDC: power, both voices' audio and control voltages, the two voice outputs
J1_PINS = {1: "+12V", 2: "+12V", 3: "GND", 4: "GND", 5: "-12V", 6: "-12V", 7: "+5V", 8: "GND",
           9: "AUD_A", 10: "GND", 11: "AUD_B", 12: "GND", 13: "CUT_A", 14: "CUT_B", 15: "VCA_A", 16: "VCA_B",
           17: "RES", 18: "LPBP", 19: "OUT_A", 20: "OUT_B"}
add("J1", "IDC20", "IDC 2x10", 6.0, 28.6, 0, {str(k): v for k, v in J1_PINS.items()},
    sym=("Nappe vers la carte principale", [str(k) for k in range(1, 21)]), lcsc="")
for i, (hx, hy) in enumerate([(4, 4), (116, 4), (4, 76), (116, 76)]):
    add(f"H{i + 1}", "HOLE", "M3", hx, hy, 0, {}, sym=None, dnp=True, lcsc="")

cluster("PWR", 17.0, 35.0, 4, dx=3.8, dy=2.6)
C("10uF", "+12V", "GND", "PWR", fp="C0805")
C("10uF", "GND", "-12V", "PWR", fp="C0805")
C("10uF", "+5V", "GND", "PWR", fp="C0805")
C("100nF", "+5V", "GND", "PWR")

# ---------------- one voice ----------------
TL = {"1": "OUT1", "2": "IN1-", "3": "IN1+", "4": "V+", "5": "IN2+", "6": "IN2-", "7": "OUT2", "8": "OUT3",
      "9": "IN3-", "10": "IN3+", "11": "V-", "12": "IN4+", "13": "IN4-", "14": "OUT4"}
SSI = {"1": "MODE", "2": "IIN1", "3": "VC1", "4": "IOUT1", "5": "IOUT2", "6": "VC2", "7": "IIN2", "8": "GND",
       "9": "V-", "10": "IIN3", "11": "VC3", "12": "IOUT3", "13": "IOUT4", "14": "VC4", "15": "IIN4", "16": "V+"}
DG = {"1": "D", "2": "S1", "3": "GND", "4": "V+", "5": "VL", "6": "IN", "7": "V-", "8": "S2"}
PIN_NAMES = {"J1": {str(k): v for k, v in J1_PINS.items()}}


def voice(v, dy, u_op, u_vca, u_sw):
    s = "_" + v
    cluster("L" + v, 17.0, 8.0 + dy, 4)       # left of the filter op-amps
    cluster("M" + v, 42.5, 10.0 + dy, 3)      # between op-amps and SSI2164
    cluster("S" + v, 67.0, 10.0 + dy, 4)      # right of the SSI2164
    cluster("D" + v, 84.0, 21.0 + dy, 3)      # under the DG419
    cluster("Z" + v, 19.0, 19.0 + dy, 2, dx=5.6)  # the two zeners
    # U op-amp (TL074): A summer (HP), B integrator 1 (BP, inverted), C integrator 2 (LP), D BP inverter
    add(u_op, "SOIC14", "TL074CDR", 36.0, 18.0 + dy, 0,
        {"1": "HP" + s, "2": "SUM" + s, "3": "GND", "4": "+12V", "5": "GND", "6": "INT1" + s, "7": "BP" + s,
         "8": "LP" + s, "9": "INT2" + s, "10": "GND", "11": "-12V", "12": "GND", "13": "INV" + s,
         "14": "BPI" + s}, sym=("TL074", list(TL)))
    PIN_NAMES[u_op] = TL
    # SSI2164: 1 = integrator 1, 2 = integrator 2, 3 = damping, 4 = voice VCA. Class A (RM to V+).
    add(u_vca, "SOIC16", "SSI2164", 60.0, 18.0 + dy, 0,
        {"1": "MODE" + s, "2": "IIN1" + s, "3": "VCF" + s, "4": "INT1" + s, "5": "INT2" + s, "6": "VCF" + s,
         "7": "IIN2" + s, "8": "GND", "9": "-12V", "10": "IIN3" + s, "11": "VRES", "12": "SUM" + s,
         "13": "OIV" + s, "14": "VVCA" + s, "15": "IIN4" + s, "16": "+12V"}, sym=("SSI2164", list(SSI)))
    PIN_NAMES[u_vca] = SSI
    # DG419: logic 0 -> S1 (LP), logic 1 -> S2 (BP)
    add(u_sw, "SOIC8", "DG419DY-T1-E3", 88.0, 13.0 + dy, 0,
        {"1": "SEL" + s, "2": "LP" + s, "3": "GND", "4": "+12V", "5": "+5V", "6": "LPBP", "7": "-12V",
         "8": "BPI" + s}, sym=("DG419", list(DG)))
    PIN_NAMES[u_sw] = DG
    L, M, S_, D_ = "L" + v, "M" + v, "S" + v, "D" + v
    # summer: input halved (62k against 30k), LP fed back, damping current from SSI cell 3 (pin 12)
    R("62k", "AUD" + s, "SUM" + s, L)
    R("30k", "LP" + s, "SUM" + s, L)
    R("30k", "SUM" + s, "HP" + s, L)
    C("100pF", "SUM" + s, "HP" + s, L)
    Z("BZT52C2V7", "SUM" + s, "ZM" + s, "Z" + v)       # back-to-back 2V7 zeners limit self-oscillation
    Z("BZT52C2V7", "HP" + s, "ZM" + s, "Z" + v)
    R("30k", "HP" + s, "IIN1" + s, L)            # into SSI cell 1
    R("30k", "BP" + s, "INV" + s, L)             # BP inverter
    R("30k", "INV" + s, "BPI" + s, L)
    C("100nF", "+12V", "GND", L)                 # op-amp V+ (pin 4, left side)
    # integrator caps and the two SSI input resistors
    C("2.7nF", "INT1" + s, "BP" + s, M)
    C("2.7nF", "INT2" + s, "LP" + s, M)
    R("30k", "BP" + s, "IIN2" + s, M)            # into SSI cell 2
    R("30k", "BPI" + s, "IIN3" + s, M)           # damping: BP into SSI cell 3
    C("100nF", "GND", "-12V", M)                 # op-amp V- (pin 11, right side)
    # SSI2164 support: class A bias, decoupling, control-voltage RC filters, VCA input
    R("11k", "+12V", "MODE" + s, S_)
    C("100nF", "+12V", "GND", S_)
    C("100nF", "GND", "-12V", S_)
    R("1k", "CVF" + s, "VCF" + s, S_)
    C("10nF", "VCF" + s, "GND", S_)
    R("1k", "CVA" + s, "VVCA" + s, S_)
    C("10nF", "VVCA" + s, "GND", S_)
    R("30k", "SEL" + s, "IIN4" + s, S_)          # chosen output into the voice VCA (cell 4)
    # DG419 decoupling
    C("100nF", "+12V", "GND", D_)
    C("100nF", "GND", "-12V", D_)
    C("100nF", "+5V", "GND", D_)


voice("A", 0.0, "U1", "U5", "U7")
voice("B", 40.0, "U2", "U6", "U8")

# ---------------- U3: voice output I-V converters + cutoff scalers ----------------
# scaler: Vc = -(Rf/100k) * Vdac + 12 * Rf / Roff   (offset taken from -12 V)
cluster("U3", 105.5, 12.0, 3, dx=3.6, dy=2.4)
add("U3", "SOIC14", "TL074CDR", 99.0, 22.0, 0,
    {"1": "OUT_A", "2": "OIV_A", "3": "GND", "4": "+12V", "5": "GND", "6": "OIV_B", "7": "OUT_B",
     "8": "CVF_A", "9": "CS_A", "10": "GND", "11": "-12V", "12": "GND", "13": "CS_B", "14": "CVF_B"},
    sym=("TL074", list(TL)))
PIN_NAMES["U3"] = TL
for v in ("A", "B"):
    R("30k", "OIV_" + v, "OUT_" + v, "U3")
    C("100pF", "OIV_" + v, "OUT_" + v, "U3")
for v in ("A", "B"):
    R("100k", "CUT_" + v, "CS_" + v, "U3")
    R("40.2k", "CS_" + v, "CVF_" + v, "U3")
    R("357k", "-12V", "CS_" + v, "U3")
C("100nF", "+12V", "GND", "U3")
C("100nF", "GND", "-12V", "U3")

# ---------------- U4: VCA scalers + resonance scaler (shared by both voices) ----------------
cluster("U4", 105.5, 50.0, 3, dx=3.6, dy=2.4)
add("U4", "SOIC14", "TL074CDR", 99.0, 60.0, 0,
    {"1": "CVA_A", "2": "VS_A", "3": "GND", "4": "+12V", "5": "GND", "6": "VS_B", "7": "CVA_B",
     "8": "CVR", "9": "RS", "10": "GND", "11": "-12V", "12": "GND", "13": "U4D", "14": "U4D"},
    sym=("TL074", list(TL)))
PIN_NAMES["U4"] = TL
for v in ("A", "B"):
    R("100k", "VCA_" + v, "VS_" + v, "U4")
    R("66.5k", "VS_" + v, "CVA_" + v, "U4")
    R("243k", "-12V", "VS_" + v, "U4")
R("100k", "RES", "RS", "U4")        # the Teensy sends 5 V - RES
R("34k", "RS", "CVR", "U4")
R("274k", "-12V", "RS", "U4")
R("1k", "CVR", "VRES", "U4")
C("10nF", "VRES", "GND", "U4")
C("100nF", "+12V", "GND", "U4")
C("100nF", "GND", "-12V", "U4")

OUTLINE = [(0, 0), (120, 0), (120, 80), (0, 80)]
OUTLINE_IN = [(0.5, 0.5), (119.5, 0.5), (119.5, 79.5), (0.5, 79.5)]

if __name__ == "__main__":
    nets = sorted({n for p in parts for n in p["pads"].values()})
    print(len(parts), "parts,", len(nets), "nets")
    from collections import Counter
    cnt = Counter(n for p in parts for n in p["pads"].values())
    print("single-pin nets:", [n for n, k in cnt.items() if k < 2])
