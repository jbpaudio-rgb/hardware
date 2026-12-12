"""Polycraft front panel, right board: VCF, ENV and MASTER sections and the 6 voice LEDs.

No processor here: the RP2040 on the left board reads this board through a 14-way ribbon.
  - 12 pots -> 74HC4067 (select lines shared with the left board's mux) -> MUXR -> RC filter + ADC1 on the left board
  - 3 toggles (filter type, poly/uni, keyboard octave) -> 74HC165 (10k pull-ups, contacts to GND)
  - 6 voice LEDs <- 74HC595 (330 R each)
The '165 and the '595 share the clock: the firmware shifts the LED byte in and reads the switch byte in the
same 8 clocks, then pulses LED_RCLK.

Coordinates are board millimetres, origin top-left, y down. This board's origin sits at x = 300, y = 12 mm on
the panel. Knob and switch positions come from the Polycraft simulator layout at 0.44 mm per pixel.
"""

OFFSET = (20.0, 20.0)
LIB = "/home/claude/lib"
ENC_C = []
PLANES = ("GND", "+3V3")
POWER_NETS = ()
MID_NETS = ()
TEXT_POS = (40, 110)

L = LIB + "/fp/"
FP = {
    "R0603": L + "Resistor_SMD.pretty/R_0603_1608Metric.kicad_mod",
    "C0603": L + "Capacitor_SMD.pretty/C_0603_1608Metric.kicad_mod",
    "C0805": L + "Capacitor_SMD.pretty/C_0805_2012Metric.kicad_mod",
    "SOIC16": L + "Package_SO.pretty/SOIC-16_3.9x9.9mm_P1.27mm.kicad_mod",
    "SOIC24W": L + "Package_SO.pretty/SOIC-24W_7.5x15.4mm_P1.27mm.kicad_mod",
    "POT": L + "Potentiometer_THT.pretty/Potentiometer_Alpha_RD901F-40-00D_Single_Vertical.kicad_mod",
    "TOGGLE": L + "Button_Switch_THT.pretty/SW_NKK_G1xJP.kicad_mod",
    "LED": L + "LED_THT.pretty/LED_D3.0mm.kicad_mod",
    "IDC14": L + "Connector_IDC.pretty/IDC-Header_2x07_P2.54mm_Vertical.kicad_mod",
    "HOLE": L + "MountingHole.pretty/MountingHole_3.2mm_M3.kicad_mod",
}
FPNAME = {k: v.split("/fp/")[1].replace(".pretty/", ":").replace(".kicad_mod", "") for k, v in FP.items()}

LCSC = {"10k": "C25744", "100nF": "C1525", "10uF": "C19702", "330R": "C23138",
        "74HC165D": "C5613", "74HC595D": "C5947"}

parts = []


def add(ref, fp, value, x, y, rot=0, pads=None, sym=None, dnp=False, lcsc=None):
    parts.append(dict(ref=ref, fp=fp, value=value, x=x, y=y, rot=rot, pads=pads or {}, sym=sym,
                      dnp=dnp, lcsc=lcsc if lcsc is not None else LCSC.get(value, "")))


_n = {"R": 0, "C": 0}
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


PIN_NAMES = {}
KNOBS = [("RV1", "VCF CUTOFF", 21.2, 20.3), ("RV2", "VCF RES", 51.1, 20.3), ("RV3", "VCF ENV AMT", 51.1, 53.8),
         ("RV4", "VCF ATTACK", 21.2, 87.2), ("RV5", "VCF DECAY", 51.1, 87.2), ("RV6", "ENV A", 89.8, 28.9),
         ("RV7", "ENV D", 123.3, 28.9), ("RV8", "ENV S", 89.8, 79.5), ("RV9", "ENV R", 123.3, 79.5),
         ("RV10", "VOLUME", 162.0, 28.9), ("RV11", "DRIFT", 195.4, 28.9), ("RV12", "SPREAD", 228.9, 28.9)]
TOGGLES = [("SW1", "VCF type (LP/BP/HP)", 21.2, 57.5, "FTYPE"), ("SW2", "POLY / UNI", 162.0, 83.3, "POLY"),
           ("SW3", "Octave clavier", 195.4, 79.5, "OCT")]
for i, (ref, name, x, y) in enumerate(KNOBS):
    add(ref, "POT", "RD901F 10k B", x - 7.5, y - 2.5, 0, {"1": "GND", "2": f"POT_X{i}", "3": "+3V3"},
        sym=(name, ["1", "2", "3"]), dnp=True, lcsc="")
for ref, name, x, y, sig in TOGGLES:
    add(ref, "TOGGLE", "ON-OFF-ON", x - 1.27, y - 2.54, 0, {"1": sig + "_A", "2": "GND", "3": sig + "_B"},
        sym=(name, ["1", "2", "3"]), dnp=True, lcsc="")

RIB = {1: "+3V3", 2: "GND", 3: "MUX_S0", 4: "MUX_S1", 5: "MUX_S2", 6: "MUX_S3", 7: "MUXR", 8: "GND",
       9: "SR_CLK", 10: "SR_PL", 11: "SR_QH", 12: "LED_SER", 13: "LED_RCLK", 14: "GND"}
add("J1", "IDC14", "IDC 2x7", 14.0, 108.0, 90, {str(k): v for k, v in RIB.items()},
    sym=("Facade gauche", [str(k) for k in range(1, 15)]), lcsc="")
for i, (hx, hy) in enumerate([(4, 4), (278, 4), (4, 110), (240, 110)]):
    add(f"H{i + 1}", "HOLE", "M3", hx, hy, 0, {}, sym=None, dnp=True, lcsc="")

# ---------------- 74HC4067: 12 pots -> MUXR ----------------
MUXN = {"1": "Z", "2": "Y7", "3": "Y6", "4": "Y5", "5": "Y4", "6": "Y3", "7": "Y2", "8": "Y1", "9": "Y0",
        "10": "S0", "11": "S1", "12": "GND", "13": "S3", "14": "S2", "15": "/E", "16": "Y15", "17": "Y14",
        "18": "Y13", "19": "Y12", "20": "Y11", "21": "Y10", "22": "Y9", "23": "Y8", "24": "VCC"}
YPIN = {0: "9", 1: "8", 2: "7", 3: "6", 4: "5", 5: "4", 6: "3", 7: "2", 8: "23", 9: "22", 10: "21", 11: "20",
        12: "19", 13: "18", 14: "17", 15: "16"}
mux = {"1": "MUXR", "10": "MUX_S0", "11": "MUX_S1", "12": "GND", "13": "MUX_S3", "14": "MUX_S2", "15": "GND",
       "24": "+3V3"}
for ch in range(16):
    mux[YPIN[ch]] = f"POT_X{ch}" if ch < 12 else "GND"
add("U1", "SOIC24W", "74HC4067D", 92.0, 104.0, 90, mux, sym=("74HC4067", list(MUXN)), lcsc="")
PIN_NAMES["U1"] = MUXN
cluster("MX", 104.0, 101.0, 2)
C("100nF", "+3V3", "GND", "MX")
C("10uF", "+3V3", "GND", "MX", fp="C0805")

# ---------------- 74HC165: switch inputs ----------------
SRN = {"1": "/PL", "2": "CP", "3": "D4", "4": "D5", "5": "D6", "6": "D7", "7": "/Q7", "8": "GND", "9": "Q7",
       "10": "DS", "11": "D0", "12": "D1", "13": "D2", "14": "D3", "15": "/CE", "16": "VCC"}
add("U2", "SOIC16", "74HC165D", 180.0, 104.0, 90,
    {"1": "SR_PL", "2": "SR_CLK", "3": "OCT_A", "4": "OCT_B", "5": "+3V3", "6": "+3V3", "9": "SR_QH",
     "10": "GND", "11": "FTYPE_A", "12": "FTYPE_B", "13": "POLY_A", "14": "POLY_B", "15": "GND", "16": "+3V3"},
    sym=("74HC165", list(SRN)))
PIN_NAMES["U2"] = SRN
cluster("SR", 168.0, 96.0, 4)
for sig in ("FTYPE_A", "FTYPE_B", "POLY_A", "POLY_B", "OCT_A", "OCT_B"):
    R("10k", sig, "+3V3", "SR")
C("100nF", "+3V3", "GND", "SR")

# ---------------- 74HC595: voice LEDs ----------------
LDN = {"1": "Q1", "2": "Q2", "3": "Q3", "4": "Q4", "5": "Q5", "6": "Q6", "7": "Q7", "8": "GND", "9": "Q7'",
       "10": "/MR", "11": "SHCP", "12": "STCP", "13": "/OE", "14": "DS", "15": "Q0", "16": "VCC"}
add("U3", "SOIC16", "74HC595D", 222.0, 104.0, 90,
    {"15": "LQ0", "1": "LQ1", "2": "LQ2", "3": "LQ3", "4": "LQ4", "5": "LQ5", "8": "GND", "10": "+3V3",
     "11": "SR_CLK", "12": "LED_RCLK", "13": "GND", "14": "LED_SER", "16": "+3V3"},
    sym=("74HC595", list(LDN)))
PIN_NAMES["U3"] = LDN
cluster("LD", 236.0, 97.0, 3)
for i in range(6):
    R("330R", f"LQ{i}", f"LA{i}", "LD")
C("100nF", "+3V3", "GND", "LD")
for i in range(6):
    cx = 247.1 + i * 5.72
    add(f"D{i + 1}", "LED", "LED 3mm orange", cx - 1.27, 108.3, 0, {"1": "GND", "2": f"LA{i}"},
        sym=(f"VOIX {i + 1}", ["1", "2"]), dnp=True, lcsc="")

OUTLINE = [(0, 0), (282, 0), (282, 114), (0, 114)]
OUTLINE_IN = [(0.5, 0.5), (281.5, 0.5), (281.5, 113.5), (0.5, 113.5)]

if __name__ == "__main__":
    nets = sorted({n for p in parts for n in p["pads"].values()})
    print(len(parts), "parts,", len(nets), "nets")
    from collections import Counter
    cnt = Counter(n for p in parts for n in p["pads"].values())
    print("single-pin nets:", [n for n, k in cnt.items() if k < 2])
