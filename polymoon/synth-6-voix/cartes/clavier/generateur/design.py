"""Polycraft keyboard board: an RP2040 scans a Fatar 37-key keybed (TP/8S or TP/9S, contact board with diodes)
and sends note on/off with velocity to the Teensy over UART (Teensy Serial4, main board J14).

Scan: 8 drive lines T0-T7 (one low at a time), 8 MK lines (second contact) and 8 BR lines (first contact) read
with 10k pull-ups. Velocity = time between BR and MK closing. 37 keys use T0-T4 fully + T5 for the top C.

Coordinates are board millimetres, origin top-left, y down. The KiCad board adds OFFSET.
"""

OFFSET = (20.0, 20.0)
LIB = "/home/claude/lib"
OWN = "/home/claude/hardware/polymoon/synth-6-voix/cartes/footprints"
ENC_C = []
PLANES = ("GND", "+3V3")
POWER_NETS = ("+5V", "VBUS_C")
MID_NETS = ()
TEXT_POS = (40, 53)

L = LIB + "/fp/"
FP = {
    "R0603": L + "Resistor_SMD.pretty/R_0603_1608Metric.kicad_mod",
    "C0603": L + "Capacitor_SMD.pretty/C_0603_1608Metric.kicad_mod",
    "C0805": L + "Capacitor_SMD.pretty/C_0805_2012Metric.kicad_mod",
    "RP2040": OWN + "/RP2040-QFN-56.kicad_mod",
    "SOIC8W": L + "Package_SO.pretty/SOIC-8_5.23x5.23mm_P1.27mm.kicad_mod",
        "SOT23": L + "Package_TO_SOT_SMD.pretty/SOT-23.kicad_mod",
    "XTAL": L + "Crystal.pretty/Crystal_SMD_3225-4Pin_3.2x2.5mm.kicad_mod",
    "SOD123": L + "Diode_SMD.pretty/D_SOD-123.kicad_mod",
    "USBC": L + "Connector_USB.pretty/USB_C_Receptacle_HRO_TYPE-C-31-M-12.kicad_mod",
    "TACT": L + "Button_Switch_SMD.pretty/SW_SPST_SKQG_WithoutStem.kicad_mod",
    "HDR3": L + "Connector_PinHeader_2.54mm.pretty/PinHeader_1x03_P2.54mm_Vertical.kicad_mod",
            "IDC26": L + "Connector_IDC.pretty/IDC-Header_2x13_P2.54mm_Vertical.kicad_mod",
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
T = [f"T{i}" for i in range(8)]
MK = [f"MK{i}" for i in range(8)]
BR = [f"BR{i}" for i in range(8)]
KB = {}
for i in range(8):
    KB[str(1 + i)] = T[i]
    KB[str(9 + i)] = MK[i]
    KB[str(17 + i)] = BR[i]
KB["25"] = "GND"; KB["26"] = "GND"
add("J2", "IDC26", "IDC 2x13", 9.0, 51.0, 90, KB, sym=("Clavier Fatar 37", [str(k) for k in range(1, 27)]), lcsc="")
add("J1", "JSTPH4V", "B4B-PH-K-S", 80.0, 6.0, 0, {"1": "+5V", "2": "GND", "3": "TEENSY_TX", "4": "TEENSY_RX"},
    sym=("Carte principale J14", ["1", "2", "3", "4"]), lcsc="")
PIN_NAMES["J1"] = {"1": "5V", "2": "GND", "3": "RX (depuis Teensy TX4)", "4": "TX (vers Teensy RX4)"}
for i, (hx, hy) in enumerate([(4, 4), (96, 4), (4, 36), (96, 51)]):
    add(f"H{i + 1}", "HOLE", "M3", hx, hy, 0, {}, sym=None, dnp=True, lcsc="")
cluster("PU", 10.5, 37.0, 8, dx=4.0, dy=2.8)
for s in MK + BR:
    R("10k", s, "+3V3", "PU")

# ---------------- RP2040 (column between the LFO and VCO sections) ----------------
RX0, RY0 = 44.0, 22.0
gp = {"2": "TEENSY_RX", "3": "TEENSY_TX"}       # GPIO0 = TX (to Teensy RX3), GPIO1 = RX (from Teensy TX3)
# GPIO2..9 = T0..T7, GPIO10..17 = MK0..MK7, BR0..BR7 = GPIO18, 19, 20, 26, 27, 23, 24, 25
gpio_pin = {0: 2, 1: 3, 2: 4, 3: 5, 4: 6, 5: 7, 6: 8, 7: 9, 8: 11, 9: 12, 10: 13, 11: 14, 12: 15, 13: 16, 14: 17,
            15: 18, 16: 27, 17: 28, 18: 29, 19: 30, 20: 31, 21: 38, 22: 39, 23: 35, 24: 36, 25: 37}
gpios = list(range(2, 18)) + [18, 19, 20, 26, 27, 23, 24, 25]
for g, s in zip(gpios, T + MK + BR):
    gp[str(gpio_pin[g] if g < 26 else {26: 38, 27: 39}[g])] = s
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
Rat("1k", "XOUT_R", "XOUT", RX0 - 1.0, RY0 + 6.1, 270)
Cat("100nF", "+1V1", "GND", RX0 + 2.8, RY0 + 6.2, 270)
Cat("1uF", "+1V1", "GND", RX0 + 2.2, RY0 - 6.0, 90)
Cat("100nF", "+1V1", "GND", RX0 - 0.2, RY0 - 6.0, 90)
cluster("RP", 56.0, 4.0, 5, dx=3.8, dy=2.6)
C("100nF", "+3V3", "GND", "RP")          # flash
for net in ("+3V3", "+3V3", "+3V3", "+3V3", "+3V3", "+3V3"):
    C("100nF", net, "GND", "RP")
C("1uF", "+3V3", "GND", "RP")            # VREG_VIN
C("100nF", "+3V3", "GND", "RP")          # ADC_AVDD
R("27R", "USB_DP_R", "USB_DP", "RP")
R("27R", "USB_DN_R", "USB_DN", "RP")
R("10k", "RUN", "+3V3", "RP")
R("1k", "QSPI_SS", "BOOT_N", "RP")
add("SW7", "TACT", "TS-1187A-B-A-B", 64.0, 24.0, 0, {"1": "BOOT_N", "2": "GND"}, sym=("BOOTSEL", ["1", "2"]))
add("SW8", "TACT", "TS-1187A-B-A-B", 75.0, 24.0, 0, {"1": "RUN", "2": "GND"}, sym=("RESET", ["1", "2"]))
add("J6", "HDR3", "SWD", 88.0, 18.0, 0, {"1": "SWCLK", "2": "GND", "3": "SWDIO"}, sym=("SWD", ["1", "2", "3"]),
    dnp=True, lcsc="")

# ---------------- power: 5 V from the main board (or USB for flashing) -> 3.3 V ----------------
usb = {p: "GND" for p in ("A1", "B12", "A12", "B1", "S1")}
usb.update({p: "VBUS_C" for p in ("A4", "B9", "A9", "B4")})
usb.update({"A5": "CC1", "B5": "CC2", "A6": "USB_DP", "B6": "USB_DP", "A7": "USB_DN", "B7": "USB_DN"})
add("J7", "USBC", "TYPE-C-31-M-12", 66.0, 51.3, 0, usb,
    sym=("USB-C (firmware)", ["A1", "A4", "A5", "B5", "A6", "B6", "A7", "B7", "S1"]))
cluster("PW", 56.0, 36.0, 6)
R("5.1k", "CC1", "GND", "PW")
R("5.1k", "CC2", "GND", "PW")
C("1uF", "+5V", "GND", "PW")
C("10uF", "+3V3", "GND", "PW", fp="C0805")
C("10uF", "+5V", "GND", "PW", fp="C0805")
add("D1", "SOD123", "B5819W", 84.0, 43.0, 0, {"1": "+5V", "2": "VBUS_C"}, sym=("D", ["1", "2"]))
add("U1", "SOT23", "XC6206P332MR", 84.0, 36.0, 0, {"1": "GND", "2": "+3V3", "3": "+5V"},
    sym=("XC6206", ["1", "2", "3"]))
PIN_NAMES["U1"] = {"1": "GND", "2": "VOUT", "3": "VIN"}

OUTLINE = [(0, 0), (100, 0), (100, 55), (0, 55)]
OUTLINE_IN = [(0.5, 0.5), (99.5, 0.5), (99.5, 54.5), (0.5, 54.5)]

if __name__ == "__main__":
    nets = sorted({n for p in parts for n in p["pads"].values()})
    print(len(parts), "parts,", len(nets), "nets")
    from collections import Counter
    cnt = Counter(n for p in parts for n in p["pads"].values())
    print("single-pin nets:", [n for n, k in cnt.items() if k < 2])
