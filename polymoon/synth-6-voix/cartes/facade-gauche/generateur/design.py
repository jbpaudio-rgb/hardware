"""Polycraft front panel, left board: LFO, VCO and MIX sections, the RP2040 that reads the whole panel,
and the connectors to the wheels, the right panel board and the main board.

Coordinates are board millimetres, origin top-left, y down. This board's origin sits at x = 80, y = 12 mm
on the panel (panel origin = top-left of the black front panel). Knob and switch positions come from the
Polycraft simulator layout at 0.44 mm per pixel. The KiCad board adds OFFSET.

Reading: 10 pots + the two wheels through a 74HC4067 into ADC0; the right board's 12 pots through its own
74HC4067 into ADC1 (shared select lines); 7 three-position toggles straight on GPIO (internal pull-ups);
the right board's 4 switch inputs through a 74HC165 and its 6 voice LEDs through a 74HC595.
UART0 (GPIO0 = TX, GPIO1 = RX) talks to the Teensy (Serial3) at 1 Mbaud.
"""

OFFSET = (20.0, 20.0)
LIB = "/home/claude/lib"
OWN = "/home/claude/hardware/polymoon/synth-6-voix/cartes/footprints"
ENC_C = []
PLANES = ("GND", "+3V3")
POWER_NETS = ("+5V", "VBUS_C")
MID_NETS = ()
TEXT_POS = (40, 110)

L = LIB + "/fp/"
FP = {
    "R0603": L + "Resistor_SMD.pretty/R_0603_1608Metric.kicad_mod",
    "C0603": L + "Capacitor_SMD.pretty/C_0603_1608Metric.kicad_mod",
    "C0805": L + "Capacitor_SMD.pretty/C_0805_2012Metric.kicad_mod",
    "RP2040": OWN + "/RP2040-QFN-56.kicad_mod",
    "SOIC8W": L + "Package_SO.pretty/SOIC-8_5.23x5.23mm_P1.27mm.kicad_mod",
    "SOIC24W": L + "Package_SO.pretty/SOIC-24W_7.5x15.4mm_P1.27mm.kicad_mod",
    "SOT23": L + "Package_TO_SOT_SMD.pretty/SOT-23.kicad_mod",
    "XTAL": L + "Crystal.pretty/Crystal_SMD_3225-4Pin_3.2x2.5mm.kicad_mod",
    "SOD123": L + "Diode_SMD.pretty/D_SOD-123.kicad_mod",
    "USBC": L + "Connector_USB.pretty/USB_C_Receptacle_HRO_TYPE-C-31-M-12.kicad_mod",
    "TACT": L + "Button_Switch_SMD.pretty/SW_SPST_SKQG_WithoutStem.kicad_mod",
    "HDR3": L + "Connector_PinHeader_2.54mm.pretty/PinHeader_1x03_P2.54mm_Vertical.kicad_mod",
    "POT": L + "Potentiometer_THT.pretty/Potentiometer_Alpha_RD901F-40-00D_Single_Vertical.kicad_mod",
    "TOGGLE": L + "Button_Switch_THT.pretty/SW_NKK_G1xJP.kicad_mod",
    "IDC14": L + "Connector_IDC.pretty/IDC-Header_2x07_P2.54mm_Vertical.kicad_mod",
    "JSTPH3V": L + "Connector_JST.pretty/JST_PH_B3B-PH-K_1x03_P2.00mm_Vertical.kicad_mod",
    "JSTPH4V": L + "Connector_JST.pretty/JST_PH_B4B-PH-K_1x04_P2.00mm_Vertical.kicad_mod",
    "HOLE": L + "MountingHole.pretty/MountingHole_3.2mm_M3.kicad_mod",
}
FPNAME = {k: ("Polycraft:RP2040-QFN-56" if k == "RP2040" else
              v.split("/fp/")[1].replace(".pretty/", ":").replace(".kicad_mod", "")) for k, v in FP.items()}

LCSC = {"10k": "C25744", "5.1k": "C25905", "1uF": "C52923", "27R": "C25100", "27pF": "C1557", "100nF": "C1525",
        "1k": "C11702", "10uF": "C19702", "RP2040": "C2040", "W25Q16JVSSIQ": "C131025",
        "XC6206P332MR": "C5446", "X322512MSB4SI": "C9002", "B5819W": "C8598", "TYPE-C-31-M-12": "C165948",
        "TS-1187A-B-A-B": "C318884", "B3B-PH-K-S": "C131339"}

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
# panel controls: shaft / lever centres in board mm
KNOBS = [("RV1", "LFO FREQ", 20.3, 28.9, "X0"), ("RV2", "LFO AMT", 53.8, 28.9, "X1"),
         ("RV3", "VCO MOD", 133.8, 20.3, "X2"), ("RV4", "VCO SUB", 163.8, 20.3, "X3"),
         ("RV5", "VCO2 TUNE", 163.8, 53.8, "X4"), ("RV6", "VCO3 SHAPE", 103.9, 87.2, "X5"),
         ("RV7", "VCO3 TUNE", 163.8, 87.2, "X6"), ("RV8", "MIX 1", 202.5, 20.3, "X7"),
         ("RV9", "MIX 2", 202.5, 53.8, "X8"), ("RV10", "MIX 3", 202.5, 87.2, "X9")]
TOGGLES = [("SW1", "LFO onde (SIN/TRI/SQR)", 25.4, 83.3, "LWAVE"), ("SW2", "LFO destination", 59.0, 83.3, "LDEST"),
           ("SW3", "VCO1 onde", 109.0, 24.1, "W1"), ("SW4", "VCO2 onde", 109.0, 57.5, "W2"),
           ("SW5", "VCO2 OCT", 133.8, 53.8, "OCT2"), ("SW6", "VCO3 OCT", 133.8, 87.2, "OCT3")]
for ref, name, x, y, ch in KNOBS:
    add(ref, "POT", "RD901F 10k B", x - 7.5, y - 2.5, 0, {"1": "GND", "2": "POT_" + ch, "3": "+3V3"},
        sym=(name, ["1", "2", "3"]), dnp=True, lcsc="")
for ref, name, x, y, sig in TOGGLES:
    add(ref, "TOGGLE", "ON-OFF-ON", x - 1.27, y - 2.54, 0, {"1": sig + "_A", "2": "GND", "3": sig + "_B"},
        sym=(name, ["1", "2", "3"]), dnp=True, lcsc="")

# ---------------- connectors ----------------
add("J1", "JSTPH4V", "B4B-PH-K-S", 14.0, 106.0, 0, {"1": "+5V", "2": "GND", "3": "TEENSY_TX", "4": "TEENSY_RX"},
    sym=("Carte principale", ["1", "2", "3", "4"]), lcsc="")
PIN_NAMES["J1"] = {"1": "5V", "2": "GND", "3": "RX (depuis Teensy TX3)", "4": "TX (vers Teensy RX3)"}
add("J2", "JSTPH3V", "B3B-PH-K-S", 4.0, 46.0, 90, {"1": "+3V3", "2": "POT_X10", "3": "GND"},
    sym=("Molette PITCH", ["1", "2", "3"]))
add("J3", "JSTPH3V", "B3B-PH-K-S", 4.0, 56.0, 90, {"1": "+3V3", "2": "POT_X11", "3": "GND"},
    sym=("Molette MOD", ["1", "2", "3"]))
add("J4", "JSTPH3V", "B3B-PH-K-S", 4.0, 66.0, 90, {"1": "MWD_A", "2": "GND", "3": "MWD_B"},
    sym=("Selecteur MOD (3 positions)", ["1", "2", "3"]))
RIB = {1: "+3V3", 2: "GND", 3: "MUX_S0", 4: "MUX_S1", 5: "MUX_S2", 6: "MUX_S3", 7: "MUXR", 8: "GND",
       9: "SR_CLK", 10: "SR_PL", 11: "SR_QH", 12: "LED_SER", 13: "LED_RCLK", 14: "GND"}
add("J5", "IDC14", "IDC 2x7", 186.0, 108.0, 90, {str(k): v for k, v in RIB.items()},
    sym=("Facade droite", [str(k) for k in range(1, 15)]), lcsc="")
for i, (hx, hy) in enumerate([(4, 4), (212, 4), (4, 111), (212, 111)]):
    add(f"H{i + 1}", "HOLE", "M3", hx, hy, 0, {}, sym=None, dnp=True, lcsc="")

# ---------------- 74HC4067: left pots and wheels -> ADC0 ----------------
MUXN = {"1": "Z", "2": "Y7", "3": "Y6", "4": "Y5", "5": "Y4", "6": "Y3", "7": "Y2", "8": "Y1", "9": "Y0",
        "10": "S0", "11": "S1", "12": "GND", "13": "S3", "14": "S2", "15": "/E", "16": "Y15", "17": "Y14",
        "18": "Y13", "19": "Y12", "20": "Y11", "21": "Y10", "22": "Y9", "23": "Y8", "24": "VCC"}
YPIN = {0: "9", 1: "8", 2: "7", 3: "6", 4: "5", 5: "4", 6: "3", 7: "2", 8: "23", 9: "22", 10: "21", 11: "20",
        12: "19", 13: "18", 14: "17", 15: "16"}
mux = {"1": "MUXL", "10": "MUX_S0", "11": "MUX_S1", "12": "GND", "13": "MUX_S3", "14": "MUX_S2", "15": "GND",
       "24": "+3V3"}
for ch in range(16):
    mux[YPIN[ch]] = f"POT_X{ch}" if ch < 12 else "GND"
add("U4", "SOIC24W", "74HC4067D", 150.0, 104.0, 90, mux, sym=("74HC4067", list(MUXN)), lcsc="")
PIN_NAMES["U4"] = MUXN
cluster("MX", 161.0, 100.0, 2)
R("1k", "MUXL", "ADC_L", "MX")
C("100nF", "ADC_L", "GND", "MX")
C("100nF", "+3V3", "GND", "MX")
R("1k", "MUXR", "ADC_R", "MX")
C("100nF", "ADC_R", "GND", "MX")

# ---------------- RP2040 (column between the LFO and VCO sections) ----------------
RX0, RY0 = 78.0, 46.0
gp = {"2": "TEENSY_RX", "3": "TEENSY_TX"}       # GPIO0 = TX (to Teensy RX3), GPIO1 = RX (from Teensy TX3)
tog_pins = ["4", "5", "6", "7", "8", "9", "11", "12", "13", "14", "15", "16", "17", "18"]   # GPIO2..15
tog_sigs = ["LWAVE_A", "LWAVE_B", "LDEST_A", "LDEST_B", "W1_A", "W1_B", "W2_A", "W2_B", "OCT2_A", "OCT2_B",
            "OCT3_A", "OCT3_B", "MWD_A", "MWD_B"]
gp.update(dict(zip(tog_pins, tog_sigs)))
gp.update({"27": "MUX_S0", "28": "MUX_S1", "29": "MUX_S2", "30": "MUX_S3",        # GPIO16..19
           "31": "SR_CLK", "37": "SR_PL", "40": "SR_QH", "35": "LED_SER", "36": "LED_RCLK",   # GPIO20, 25, 28, 23, 24
           "38": "ADC_L", "39": "ADC_R"})                                          # GPIO26/27 = ADC0/1
rp = dict(gp)
for p in (1, 10, 22, 33, 42, 49, 43, 44, 48):
    rp[str(p)] = "+3V3"
for p in (23, 50, 45):
    rp[str(p)] = "+1V1"
rp.update({"57": "GND", "19": "GND", "20": "XIN", "21": "XOUT_R", "24": "SWCLK", "25": "SWDIO", "26": "RUN",
           "46": "USB_DN_R", "47": "USB_DP_R", "51": "QSPI_SD3", "52": "QSPI_SCLK", "53": "QSPI_SD0",
           "54": "QSPI_SD2", "55": "QSPI_SD1", "56": "QSPI_SS"})
RP_NAMES = {'1': 'IOVDD', '2': 'GPIO0', '3': 'GPIO1', '4': 'GPIO2', '5': 'GPIO3', '6': 'GPIO4', '7': 'GPIO5',
            '8': 'GPIO6', '9': 'GPIO7', '10': 'IOVDD', '11': 'GPIO8', '12': 'GPIO9', '13': 'GPIO10', '14': 'GPIO11',
            '15': 'GPIO12', '16': 'GPIO13', '17': 'GPIO14', '18': 'GPIO15', '19': 'TESTEN', '20': 'XIN',
            '21': 'XOUT', '22': 'IOVDD', '23': 'DVDD', '24': 'SWCLK', '25': 'SWDIO', '26': 'RUN', '27': 'GPIO16',
            '28': 'GPIO17', '29': 'GPIO18', '30': 'GPIO19', '31': 'GPIO20', '32': 'GPIO21', '33': 'IOVDD',
            '34': 'GPIO22', '35': 'GPIO23', '36': 'GPIO24', '37': 'GPIO25', '38': 'GPIO26/ADC0',
            '39': 'GPIO27/ADC1', '40': 'GPIO28/ADC2', '41': 'GPIO29/ADC3', '42': 'IOVDD', '43': 'ADC_AVDD',
            '44': 'VREG_VIN', '45': 'VREG_VOUT', '46': 'USB_DM', '47': 'USB_DP', '48': 'USB_VDD', '49': 'IOVDD',
            '50': 'DVDD', '51': 'QSPI_SD3', '52': 'QSPI_SCLK', '53': 'QSPI_SD0', '54': 'QSPI_SD2',
            '55': 'QSPI_SD1', '56': 'QSPI_SS', '57': 'GND'}
add("U2", "RP2040", "RP2040", RX0, RY0, 0, rp, sym=("RP2040", [str(i) for i in range(1, 58)]))
PIN_NAMES["U2"] = RP_NAMES
add("U3", "SOIC8W", "W25Q16JVSSIQ", RX0, RY0 - 14.0, 0,
    {"1": "QSPI_SS", "2": "QSPI_SD1", "3": "QSPI_SD2", "4": "GND", "5": "QSPI_SD0", "6": "QSPI_SCLK",
     "7": "QSPI_SD3", "8": "+3V3"}, sym=("W25Q16JV", [str(i) for i in range(1, 9)]))
PIN_NAMES["U3"] = {"1": "/CS", "2": "DO(IO1)", "3": "/WP(IO2)", "4": "GND", "5": "DI(IO0)", "6": "CLK",
                   "7": "/HOLD(IO3)", "8": "VCC"}
add("Y1", "XTAL", "X322512MSB4SI", RX0 - 2.0, RY0 + 9.5, 0, {"1": "XIN", "2": "GND", "3": "XOUT", "4": "GND"},
    sym=("12MHz", ["1", "2", "3", "4"]))


def Cat(value, a, b, x, y, rot):
    _n["C"] += 1
    add(f"C{_n['C']}", "C0603", value, x, y, rot, {"1": a, "2": b}, sym=("C", ["1", "2"]))


def Rat(value, a, b, x, y, rot):
    _n["R"] += 1
    add(f"R{_n['R']}", "R0603", value, x, y, rot, {"1": a, "2": b}, sym=("R", ["1", "2"]))


# parts that sit right against the chip: crystal network under it, core (1.1 V) caps above and below
Cat("27pF", "XIN", "GND", RX0 - 5.2, RY0 + 9.5, 90)
Cat("27pF", "XOUT", "GND", RX0 + 1.4, RY0 + 9.5, 90)
Rat("1k", "XOUT_R", "XOUT", RX0 - 1.6, RY0 + 6.2, 270)
Cat("100nF", "+1V1", "GND", RX0 + 2.8, RY0 + 6.2, 270)
Cat("1uF", "+1V1", "GND", RX0 + 2.2, RY0 - 6.0, 90)
Cat("100nF", "+1V1", "GND", RX0 - 0.2, RY0 - 6.0, 90)
cluster("RP", 58.0, RY0 - 7.0, 3, dx=3.8, dy=2.6)
C("100nF", "+3V3", "GND", "RP")          # flash
for net in ("+3V3", "+3V3", "+3V3", "+3V3", "+3V3", "+3V3"):
    C("100nF", net, "GND", "RP")
C("1uF", "+3V3", "GND", "RP")            # VREG_VIN
C("100nF", "+3V3", "GND", "RP")          # ADC_AVDD
R("27R", "USB_DP_R", "USB_DP", "RP")
R("27R", "USB_DN_R", "USB_DN", "RP")
R("10k", "RUN", "+3V3", "RP")
R("1k", "QSPI_SS", "BOOT_N", "RP")
add("SW7", "TACT", "TS-1187A-B-A-B", 68.0, 78.0, 0, {"1": "BOOT_N", "2": "GND"}, sym=("BOOTSEL", ["1", "2"]))
add("SW8", "TACT", "TS-1187A-B-A-B", 79.0, 78.0, 0, {"1": "RUN", "2": "GND"}, sym=("RESET", ["1", "2"]))
add("J6", "HDR3", "SWD", 89.0, 74.0, 0, {"1": "SWCLK", "2": "GND", "3": "SWDIO"}, sym=("SWD", ["1", "2", "3"]),
    dnp=True, lcsc="")

# ---------------- power: 5 V from the main board (or USB for flashing) -> 3.3 V ----------------
usb = {p: "GND" for p in ("A1", "B12", "A12", "B1", "S1")}
usb.update({p: "VBUS_C" for p in ("A4", "B9", "A9", "B4")})
usb.update({"A5": "CC1", "B5": "CC2", "A6": "USB_DP", "B6": "USB_DP", "A7": "USB_DN", "B7": "USB_DN"})
add("J7", "USBC", "TYPE-C-31-M-12", 80.0, 111.3, 0, usb,
    sym=("USB-C (firmware)", ["A1", "A4", "A5", "B5", "A6", "B6", "A7", "B7", "S1"]))
cluster("PW", 64.0, 88.0, 6)
R("5.1k", "CC1", "GND", "PW")
R("5.1k", "CC2", "GND", "PW")
C("1uF", "+5V", "GND", "PW")
C("10uF", "+3V3", "GND", "PW", fp="C0805")
C("10uF", "+5V", "GND", "PW", fp="C0805")
add("D1", "SOD123", "B5819W", 70.0, 93.5, 0, {"1": "+5V", "2": "VBUS_C"}, sym=("D", ["1", "2"]))
add("U1", "SOT23", "XC6206P332MR", 79.0, 93.5, 0, {"1": "GND", "2": "+3V3", "3": "+5V"},
    sym=("XC6206", ["1", "2", "3"]))
PIN_NAMES["U1"] = {"1": "GND", "2": "VOUT", "3": "VIN"}

OUTLINE = [(0, 0), (216, 0), (216, 115), (0, 115)]
OUTLINE_IN = [(0.5, 0.5), (215.5, 0.5), (215.5, 114.5), (0.5, 114.5)]

if __name__ == "__main__":
    nets = sorted({n for p in parts for n in p["pads"].values()})
    print(len(parts), "parts,", len(nets), "nets")
    from collections import Counter
    cnt = Counter(n for p in parts for n in p["pads"].values())
    print("single-pin nets:", [n for n, k in cnt.items() if k < 2])
