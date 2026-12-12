"""Polycraft main board: Teensy 4.1, audio DACs (one output per voice), CV DACs, stereo mix with SPREAD
and master volume (SSI2164), line and headphone outputs, MIDI, sustain, power from a 12 V adapter.

Coordinates are board millimetres, origin top-left, y down. The rear panel is the top edge (y = 0):
the 12 V jack, the four 6.35 mm jacks and the Teensy's USB face it. The two DIN MIDI sockets are
screwed to the rear panel and wired to JST connectors. The three ribbons to the voice cards and the
connectors to the front panel and keyboard boards sit along the bottom edge.
"""

OFFSET = (20.0, 20.0)
LIB = "/home/claude/lib"
ENC_C = []
PLANES = ("GND", "+12V")          # In1.Cu = GND, In2.Cu = +12V
POWER_NETS = ("-12V", "+5V", "+15V", "-15V", "+12RAW", "+12F", "+12IN", "+3V3A", "+3V3D")
MID_NETS = ()
TEXT_POS = (100, 106)

L = LIB + "/fp/"
FP = {
    "R0603": L + "Resistor_SMD.pretty/R_0603_1608Metric.kicad_mod",
    "C0603": L + "Capacitor_SMD.pretty/C_0603_1608Metric.kicad_mod",
    "C0805": L + "Capacitor_SMD.pretty/C_0805_2012Metric.kicad_mod",
    "C1206": L + "Capacitor_SMD.pretty/C_1206_3216Metric.kicad_mod",
    "SOIC8": L + "Package_SO.pretty/SOIC-8_3.9x4.9mm_P1.27mm.kicad_mod",
    "SOIC14": L + "Package_SO.pretty/SOIC-14_3.9x8.7mm_P1.27mm.kicad_mod",
    "SOIC16": L + "Package_SO.pretty/SOIC-16_3.9x9.9mm_P1.27mm.kicad_mod",
    "TSSOP16": L + "Package_SO.pretty/TSSOP-16_4.4x5mm_P0.65mm.kicad_mod",
    "TSSOP20": L + "Package_SO.pretty/TSSOP-20_4.4x6.5mm_P0.65mm.kicad_mod",
    "SOT23": L + "Package_TO_SOT_SMD.pretty/SOT-23.kicad_mod",
    "SOT353": L + "Package_TO_SOT_SMD.pretty/SOT-353_SC-70-5.kicad_mod",
    "TO263": L + "Package_TO_SOT_SMD.pretty/TO-263-2.kicad_mod",
    "SMDIP6": L + "Package_DIP.pretty/SMDIP-6_W9.53mm.kicad_mod",
    "SOD123": L + "Diode_SMD.pretty/D_SOD-123.kicad_mod",
    "SMA": L + "Diode_SMD.pretty/D_SMA.kicad_mod",
    "F1812": L + "Fuse.pretty/Fuse_1812_4532Metric.kicad_mod",
    "IDC20": L + "Connector_IDC.pretty/IDC-Header_2x10_P2.54mm_Vertical.kicad_mod",
    "JSTPH3V": L + "Connector_JST.pretty/JST_PH_B3B-PH-K_1x03_P2.00mm_Vertical.kicad_mod",
    "JSTPH4V": L + "Connector_JST.pretty/JST_PH_B4B-PH-K_1x04_P2.00mm_Vertical.kicad_mod",
    "SOCK24": L + "Connector_PinSocket_2.54mm.pretty/PinSocket_1x24_P2.54mm_Vertical.kicad_mod",
    "JACK635": L + "Connector_Audio.pretty/Jack_6.35mm_Neutrik_NMJ6HCD2_Horizontal.kicad_mod",
    "DCJACK": L + "Connector_BarrelJack.pretty/BarrelJack_CUI_PJ-102AH_Horizontal.kicad_mod",
    "TEN10": L + "Converter_DCDC.pretty/Converter_DCDC_TRACO_TEN10-xxxx_Dual_THT.kicad_mod",
    "SIP3": L + "Converter_DCDC.pretty/Converter_DCDC_RECOM_R-78E-0.5_THT.kicad_mod",
    "HOLE": L + "MountingHole.pretty/MountingHole_3.2mm_M3.kicad_mod",
}
FPNAME = {k: v.split("/fp/")[1].replace(".pretty/", ":").replace(".kicad_mod", "") for k, v in FP.items()}

LCSC = {"TL074CDR": "C12594", "SSI2164": "C9900088938?", "PCM5102APWR": "C107671", "DAC8568ICPWR": "C524819",
        "H11L1SR2M": "C20082", "74AHCT1G125": "C12495", "XC6206P332MR": "C5446", "B3B-PH-K-S": "C131339"}

parts = []


def add(ref, fp, value, x, y, rot=0, pads=None, sym=None, dnp=False, lcsc=None):
    parts.append(dict(ref=ref, fp=fp, value=value, x=x, y=y, rot=rot, pads=pads or {}, sym=sym,
                      dnp=dnp, lcsc=lcsc if lcsc is not None else LCSC.get(value, "")))


_n = {"R": 0, "C": 0, "D": 0, "U": 0, "J": 0}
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


def U(fp, value, x, y, pads, names, rot=0, title=None, **kw):
    _n["U"] += 1
    ref = f"U{_n['U']}"
    add(ref, fp, value, x, y, rot, pads, sym=(title or value, list(names)), **kw)
    PIN_NAMES[ref] = names
    return ref


def J(fp, value, x, y, pads, title, rot=0, names=None, **kw):
    _n["J"] += 1
    ref = f"J{_n['J']}"
    add(ref, fp, value, x, y, rot, pads, sym=(title, list(names or pads)), **kw)
    if names:
        PIN_NAMES[ref] = names
    return ref


PIN_NAMES = {}
TL = {"1": "OUT1", "2": "IN1-", "3": "IN1+", "4": "V+", "5": "IN2+", "6": "IN2-", "7": "OUT2", "8": "OUT3",
      "9": "IN3-", "10": "IN3+", "11": "V-", "12": "IN4+", "13": "IN4-", "14": "OUT4"}

# ======================= rear panel (top edge) =======================
# 12 V adapter: centre pin positive. Jack opening flush with the rear edge.
J("DCJACK", "PJ-102AH", 8.0, 13.7, {"1": "+12RAW", "2": "GND", "3": "GND"}, "Entree 12 V", rot=180,
  names={"1": "+", "2": "-", "3": "SW"})
cluster("PIN", 18.0, 5.0, 2, dx=7.0, dy=4.6)
_x, _y = slot("PIN")
add("F1", "F1812", "1.5A polyfuse", _x, _y, 0, {"1": "+12RAW", "2": "+12F"}, sym=("Fusible", ["1", "2"]))
_x, _y = slot("PIN")
add("D1", "SMA", "SS34", _x, _y, 0, {"1": "+12IN", "2": "+12F"}, sym=("D", ["1", "2"]))   # reverse polarity
C("22uF", "+12IN", "GND", "PIN", fp="C1206")
C("22uF", "+12IN", "GND", "PIN", fp="C1206")

# 6.35 mm jacks (Neutrik NMJ6HCD2): ferrule flush with the rear edge
JACK_NAMES = {"T": "T", "R": "R", "S": "S", "TN": "TN", "RN": "RN", "SN": "SN"}
J("JACK635", "NMJ6HCD2", 72.0, 19.7, {"T": "SUS_T", "S": "GND"}, "Pedale de sustain", rot=90, dnp=True)
J("JACK635", "NMJ6HCD2", 95.0, 19.7, {"T": "HP_L", "R": "HP_R", "S": "GND"}, "Casque", rot=90, dnp=True)
J("JACK635", "NMJ6HCD2", 118.0, 19.7, {"T": "LINE_L", "S": "GND"}, "Sortie L", rot=90, dnp=True)
J("JACK635", "NMJ6HCD2", 141.0, 19.7, {"T": "LINE_R", "S": "GND"}, "Sortie R", rot=90, dnp=True)

# MIDI: DIN sockets screwed to the rear panel, wired to these JST PH connectors
J("JSTPH3V", "B3B-PH-K-S", 55.0, 4.0, {"1": "MIDI_IN4", "2": "MIDI_IN5"}, "MIDI IN (DIN broches 4, 5)",
  names={"1": "DIN4", "2": "DIN5", "3": "NC"})
J("JSTPH3V", "B3B-PH-K-S", 55.0, 10.5, {"1": "MIDI_OUT4", "2": "MIDI_OUT5", "3": "GND"},
  "MIDI OUT (DIN broches 4, 5, 2)", names={"1": "DIN4", "2": "DIN5", "3": "DIN2"})
U("SMDIP6", "H11L1SR2M", 60.0, 22.0, {"1": "MIDI_A", "2": "MIDI_IN5", "4": "MIDI_RX", "5": "GND", "6": "+3V3D"},
  {"1": "A", "2": "K", "3": "NC", "4": "VO", "5": "GND", "6": "VCC"}, title="H11L1")
U("SOT353", "74AHCT1G125", 66.5, 13.0, {"1": "GND", "2": "MIDI_TX", "3": "GND", "4": "MIDI_TXB", "5": "+5V"},
  {"1": "/OE", "2": "A", "3": "GND", "4": "Y", "5": "VCC"})
cluster("MIDI", 53.5, 29.0, 4)
R("220R", "MIDI_IN4", "MIDI_A", "MIDI")
R("1k", "MIDI_RX", "+3V3D", "MIDI")
C("100nF", "+3V3D", "GND", "MIDI")
C("100nF", "+5V", "GND", "MIDI")
R("220R", "MIDI_TXB", "MIDI_OUT5", "MIDI")
R("220R", "+5V", "MIDI_OUT4", "MIDI")
add("D2", "SOD123", "1N4148W", 68.5, 33.0, 0, {"1": "MIDI_A", "2": "MIDI_IN5"}, sym=("D", ["1", "2"]),
    lcsc="C81598")
# sustain: tip to a pulled-up input, either pedal polarity (the firmware learns it at power-up)
R("1k", "SUS_T", "SUSTAIN", "MIDI")
R("10k", "SUSTAIN", "+3V3D", "MIDI")
C("100nF", "SUSTAIN", "GND", "MIDI")

# ======================= Teensy 4.1 (on two 1x24 sockets, USB towards the rear) =======================
T_LEFT = ["GND", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "3V3",
          "24", "25", "26", "27", "28", "29", "30", "31", "32"]
T_RIGHT = ["VIN", "GND", "3V3", "23", "22", "21", "20", "19", "18", "17", "16", "15", "14", "13", "GND",
           "41", "40", "39", "38", "37", "36", "35", "34", "33"]
T_NET = {"GND": "GND", "3V3": "+3V3D", "VIN": "+5V", "0": "MIDI_RX", "1": "MIDI_TX", "2": "LPBP", "3": "SUSTAIN",
         "7": "I2S_D1", "32": "I2S_D2", "9": "I2S_D3", "20": "I2S_LRCK", "21": "I2S_BCK",
         "10": "T_CS1", "37": "T_CS2", "11": "T_MOSI", "13": "T_SCK",
         "14": "PANEL_TXD", "15": "PANEL_RXD", "17": "KB_TXD", "16": "KB_RXD"}
TX = 34.0
for ref_x, row, title in ((TX, T_LEFT, "Teensy 4.1 cote gauche"), (TX + 15.24, T_RIGHT, "Teensy 4.1 cote droit")):
    pads = {str(i + 1): T_NET[n] for i, n in enumerate(row) if n in T_NET}
    J("SOCK24", "1x24 female 2.54", ref_x, 6.0, pads, title, names={str(i + 1): n for i, n in enumerate(row)},
      dnp=True)

# ======================= audio DACs: 3 x PCM5102A (6 voices) =======================
PCM = {"1": "CPVDD", "2": "CAPP", "3": "CPGND", "4": "CAPM", "5": "VNEG", "6": "OUTL", "7": "OUTR", "8": "AVDD",
       "9": "AGND", "10": "DEMP", "11": "FLT", "12": "SCK", "13": "BCK", "14": "DIN", "15": "LRCK", "16": "FMT",
       "17": "XSMT", "18": "LDOO", "19": "DGND", "20": "DVDD"}
for k, y in enumerate((40.0, 51.0, 62.0)):
    d = k + 1
    s = f"_{d}"
    U("TSSOP20", "PCM5102APWR", 62.0, y,
      {"1": "+3V3A", "2": "CAPP" + s, "3": "GND", "4": "CAPM" + s, "5": "VNEG" + s, "6": "DOUTL" + s,
       "7": "DOUTR" + s, "8": "+3V3A", "9": "GND", "10": "GND", "11": "GND", "12": "GND", "13": "I2S_BCK",
       "14": f"I2S_D{d}", "15": "I2S_LRCK", "16": "GND", "17": "XSMT" + s, "18": "LDOO" + s, "19": "GND",
       "20": "+3V3A"}, PCM, title="PCM5102A")
    cluster("P" + s, 68.5, y - 3.6, 3)
    C("2.2uF", "CAPP" + s, "CAPM" + s, "P" + s)
    C("2.2uF", "VNEG" + s, "GND", "P" + s)
    C("1uF", "LDOO" + s, "GND", "P" + s)
    C("100nF", "+3V3A", "GND", "P" + s)
    C("100nF", "+3V3A", "GND", "P" + s)
    R("10k", "XSMT" + s, "+3V3A", "P" + s)
    v1, v2 = 2 * k + 1, 2 * k + 2           # DAC d drives voices 2d-1 (left) and 2d (right)
    R("470R", "DOUTL" + s, f"AUD{v1}", "P" + s)
    R("470R", "DOUTR" + s, f"AUD{v2}", "P" + s)
    C("2.2nF", f"AUD{v1}", "GND", "P" + s)
    C("2.2nF", f"AUD{v2}", "GND", "P" + s)
    C("10uF", "+3V3A", "GND", "P" + s, fp="C0805")

# ======================= CV DACs: 2 x DAC8568 (0-5 V, internal reference) =======================
DACN = {"1": "LDAC", "2": "SYNC", "3": "AVDD", "4": "VOUTA", "5": "VOUTC", "6": "VOUTE", "7": "VOUTG",
        "8": "VREF", "9": "CLR", "10": "VOUTH", "11": "VOUTF", "12": "VOUTD", "13": "VOUTB", "14": "GND",
        "15": "DIN", "16": "SCLK"}
CVMAP = [("CUT1", "CUT2", "CUT3", "CUT4", "CUT5", "CUT6", "RESCV", "SPREADCV"),
         ("VCA1", "VCA2", "VCA3", "VCA4", "VCA5", "VCA6", "VOLCV", None)]
OUTPIN = {"A": "4", "B": "13", "C": "5", "D": "12", "E": "6", "F": "11", "G": "7", "H": "10"}
for k, y in enumerate((40.0, 56.0)):
    s = f"_{k + 1}"
    pads = {"1": "GND", "2": f"DSYNC{k + 1}", "3": "+5V", "8": "VREF" + s, "9": "+5V", "14": "GND",
            "15": "DDIN", "16": "DSCK"}
    for ch, net in zip("ABCDEFGH", CVMAP[k]):
        if net:
            pads[OUTPIN[ch]] = net
    U("TSSOP16", "DAC8568ICPWR", 86.0, y, pads, DACN, title="DAC8568")
    cluster("V" + s, 92.0, y - 2.4, 2)
    C("100nF", "VREF" + s, "GND", "V" + s)
    C("100nF", "+5V", "GND", "V" + s)
    C("10uF", "+5V", "GND", "V" + s, fp="C0805")
# 3.3 V -> 5 V logic for the DACs
U("SOIC14", "74AHCT125D", 102.0, 48.0,
  {"1": "GND", "2": "T_SCK", "3": "DSCK", "4": "GND", "5": "T_MOSI", "6": "DDIN", "7": "GND", "8": "DSYNC1",
   "9": "T_CS1", "10": "GND", "11": "DSYNC2", "12": "T_CS2", "13": "GND", "14": "+5V"},
  {"1": "1OE", "2": "1A", "3": "1Y", "4": "2OE", "5": "2A", "6": "2Y", "7": "GND", "8": "3Y", "9": "3A",
   "10": "3OE", "11": "4Y", "12": "4A", "13": "4OE", "14": "VCC"}, title="74AHCT125")
cluster("LS", 99.0, 54.5, 2)
C("100nF", "+5V", "GND", "LS")

# ======================= stereo mix, SPREAD and master volume =======================
# MN = -(V1+..+V6)/3 ; -S = (V1/3+V3/5+V5/10) - (V2/3+V4/5+V6/10) ; L = M/3 + kS ; R = M/3 - kS
# k (SPREAD) and the master volume are cells 1, 2 and 3 of one SSI2164.
cluster("X1", 110.0, 51.0, 5)
U("SOIC14", "TL074CDR", 118.0, 42.0,
  {"1": "MN", "2": "MSUM", "3": "GND", "4": "+12V", "5": "GND", "6": "SNS", "7": "SNN", "8": "SN2",
   "9": "SSS", "10": "GND", "11": "-12V", "12": "GND", "13": "SPI", "14": "KS"}, TL, title="TL074")
for v in range(1, 7):
    R("60k", f"VOUT{v}", "MSUM", "X1")
R("20k", "MSUM", "MN", "X1")
R("60k", "VOUT1", "SNS", "X1")
R("100k", "VOUT3", "SNS", "X1")
R("200k", "VOUT5", "SNS", "X1")
R("20k", "SNS", "SNN", "X1")
R("20k", "SNN", "SSS", "X1")
R("60k", "VOUT2", "SSS", "X1")
R("100k", "VOUT4", "SSS", "X1")
R("200k", "VOUT6", "SSS", "X1")
R("20k", "SSS", "SN2", "X1")
R("30k", "SPI", "KS", "X1")
C("100pF", "SPI", "KS", "X1")
C("100nF", "+12V", "GND", "X1")
C("100nF", "GND", "-12V", "X1")

cluster("X2", 134.0, 51.0, 5)
U("SOIC14", "TL074CDR", 142.0, 42.0,
  {"1": "KSN", "2": "KINV", "3": "GND", "4": "+12V", "5": "GND", "6": "LSUM", "7": "LPRE", "8": "RPRE",
   "9": "RSUM", "10": "GND", "11": "-12V", "12": "GND", "13": "VLN", "14": "LOUT"}, TL, title="TL074")
R("30k", "KS", "KINV", "X2")
R("30k", "KINV", "KSN", "X2")
R("20k", "MN", "LSUM", "X2")
R("20k", "KSN", "LSUM", "X2")
R("20k", "LSUM", "LPRE", "X2")
R("20k", "MN", "RSUM", "X2")
R("20k", "KS", "RSUM", "X2")
R("20k", "RSUM", "RPRE", "X2")
R("30k", "VLN", "LOUT", "X2")
C("100pF", "VLN", "LOUT", "X2")
C("100nF", "+12V", "GND", "X2")
C("100nF", "GND", "-12V", "X2")

cluster("X3", 158.0, 51.0, 5)
U("SOIC14", "TL074CDR", 166.0, 42.0,
  {"1": "ROUT", "2": "VRN", "3": "GND", "4": "+12V", "5": "GND", "6": "SPS", "7": "CVSP", "8": "CVVL",
   "9": "VLS", "10": "GND", "11": "-12V", "12": "GND", "13": "U_SPARE", "14": "U_SPARE"}, TL, title="TL074")
R("30k", "VRN", "ROUT", "X3")
C("100pF", "VRN", "ROUT", "X3")
R("100k", "SPREADCV", "SPS", "X3")         # SPREAD: 0 V = mono, 5 V = full width
R("66.5k", "SPS", "CVSP", "X3")
R("243k", "-12V", "SPS", "X3")
R("1k", "CVSP", "VSP", "X3")
C("10nF", "VSP", "GND", "X3")
R("100k", "VOLCV", "VLS", "X3")            # master volume: 0 V = off, 5 V = unity
R("66.5k", "VLS", "CVVL", "X3")
R("243k", "-12V", "VLS", "X3")
R("1k", "CVVL", "VVOL", "X3")
C("10nF", "VVOL", "GND", "X3")
C("100nF", "+12V", "GND", "X3")
C("100nF", "GND", "-12V", "X3")

SSI = {"1": "MODE", "2": "IIN1", "3": "VC1", "4": "IOUT1", "5": "IOUT2", "6": "VC2", "7": "IIN2", "8": "GND",
       "9": "V-", "10": "IIN3", "11": "VC3", "12": "IOUT3", "13": "IOUT4", "14": "VC4", "15": "IIN4", "16": "V+"}
U("SOIC16", "SSI2164", 188.0, 44.0,
  {"1": "MODE_M", "2": "IIN1_M", "3": "VSP", "4": "SPI", "5": "VLN", "6": "VVOL", "7": "IIN2_M", "8": "GND",
   "9": "-12V", "10": "IIN3_M", "11": "VVOL", "12": "VRN", "13": "GND", "14": "GND", "15": "GND", "16": "+12V"},
  SSI, title="SSI2164")
cluster("X4", 180.0, 53.0, 4)
R("11k", "+12V", "MODE_M", "X4")
R("30k", "SN2", "IIN1_M", "X4")
R("30k", "LPRE", "IIN2_M", "X4")
R("30k", "RPRE", "IIN3_M", "X4")
C("100nF", "+12V", "GND", "X4")
C("100nF", "GND", "-12V", "X4")

# outputs: line through 100R, headphones through an NJM4556 follower and 33R
U("SOIC8", "NJM4556AM", 104.0, 33.0,
  {"1": "HPAL", "2": "HPAL", "3": "LOUT", "4": "-12V", "5": "ROUT", "6": "HPAR", "7": "HPAR", "8": "+12V"},
  {"1": "OUTA", "2": "-A", "3": "+A", "4": "V-", "5": "+B", "6": "-B", "7": "OUTB", "8": "V+"}, title="NJM4556")
cluster("O", 110.0, 30.0, 4)
R("33R", "HPAL", "HP_L", "O")
R("33R", "HPAR", "HP_R", "O")
R("100R", "LOUT", "LINE_L", "O")
R("100R", "ROUT", "LINE_R", "O")
C("100nF", "+12V", "GND", "O")
C("100nF", "GND", "-12V", "O")

# ======================= power: 12 V -> +/-15 V (isolated) -> +/-12 V ; 12 V -> 5 V ; 5 V -> 3.3 V =======================
add("PS1", "TEN10", "TEN 10-1223", 18.0, 96.0, 90,
    {"1": "+12IN", "2": "GND", "3": "+15V", "4": "GND", "5": "-15V"},
    sym=("DC-DC 12 V -> +/-15 V", ["1", "2", "3", "4", "5"]), dnp=True, lcsc="")
PIN_NAMES["PS1"] = {"1": "+VIN", "2": "-VIN", "3": "+VOUT", "4": "COM", "5": "-VOUT"}
U("TO263", "L7812CD2T", 64.0, 86.0, {"1": "+15V", "2": "GND", "3": "+12V"}, {"1": "IN", "2": "GND", "3": "OUT"},
  title="7812")
U("TO263", "L7912CD2T", 64.0, 100.0, {"1": "GND", "2": "-15V", "3": "-12V"}, {"1": "GND", "2": "IN", "3": "OUT"},
  title="7912")
add("PS2", "SIP3", "K7805-500R3", 20.0, 75.0, 0, {"1": "+12IN", "2": "GND", "3": "+5V"},
    sym=("DC-DC 12 V -> 5 V", ["1", "2", "3"]), lcsc="")
PIN_NAMES["PS2"] = {"1": "VIN", "2": "GND", "3": "VOUT"}
U("SOT23", "XC6206P332MR", 61.0, 72.0, {"1": "GND", "2": "+3V3A", "3": "+5V"}, {"1": "GND", "2": "VOUT", "3": "VIN"},
  title="XC6206 3.3 V")
cluster("PWR", 32.0, 71.0, 6, dx=4.2, dy=3.4)
C("10uF", "+15V", "GND", "PWR", fp="C0805")
C("10uF", "GND", "-15V", "PWR", fp="C0805")
C("10uF", "+12V", "GND", "PWR", fp="C0805")
C("10uF", "GND", "-12V", "PWR", fp="C0805")
C("10uF", "+12IN", "GND", "PWR", fp="C0805")
C("10uF", "+5V", "GND", "PWR", fp="C0805")
C("1uF", "+5V", "GND", "PWR")
C("1uF", "+3V3A", "GND", "PWR")
C("100nF", "+3V3D", "GND", "PWR")

# ======================= bottom edge: voice cards, front panel, keyboard =======================
for k, x in enumerate((80.0, 115.0, 150.0)):
    a, b = 2 * k + 1, 2 * k + 2
    pins = {1: "+12V", 2: "+12V", 3: "GND", 4: "GND", 5: "-12V", 6: "-12V", 7: "+5V", 8: "GND",
            9: f"AUD{a}", 10: "GND", 11: f"AUD{b}", 12: "GND", 13: f"CUT{a}", 14: f"CUT{b}", 15: f"VCA{a}",
            16: f"VCA{b}", 17: "RESCV", 18: "LPBP", 19: f"VOUT{a}", 20: f"VOUT{b}"}
    J("IDC20", "IDC 2x10", x, 102.0, {str(p): n for p, n in pins.items()}, f"Carte voix {k + 1} (voix {a} et {b})",
      rot=90)
J("JSTPH4V", "B4B-PH-K-S", 183.0, 102.0, {"1": "+5V", "2": "GND", "3": "PANEL_TXD", "4": "PANEL_RXD"},
  "Facade (RP2040)", names={"1": "5V", "2": "GND", "3": "TX vers facade", "4": "RX depuis facade"})
J("JSTPH4V", "B4B-PH-K-S", 183.0, 93.0, {"1": "+5V", "2": "GND", "3": "KB_TXD", "4": "KB_RXD"},
  "Clavier (RP2040)", names={"1": "5V", "2": "GND", "3": "TX vers clavier", "4": "RX depuis clavier"})

for i, (hx, hy) in enumerate([(4, 24), (196, 4), (4, 66), (196, 106)]):
    add(f"H{i + 1}", "HOLE", "M3", hx, hy, 0, {}, sym=None, dnp=True, lcsc="")

OUTLINE = [(0, 0), (200, 0), (200, 110), (0, 110)]
OUTLINE_IN = [(0.5, 0.5), (199.5, 0.5), (199.5, 109.5), (0.5, 109.5)]

if __name__ == "__main__":
    nets = sorted({n for p in parts for n in p["pads"].values()})
    print(len(parts), "parts,", len(nets), "nets")
    from collections import Counter
    cnt = Counter(n for p in parts for n in p["pads"].values())
    print("single-pin nets:", [n for n, k in cnt.items() if k < 2])
