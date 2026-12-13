"""Polycraft front-panel board (the Sinecraft with a keyboard): parts, positions and connections.

Same circuit as the Sinecraft panel board (sinecraft/box/cartes/facade), laid out for the Polycraft panel:
the screen in the middle (the board has a notch for it), 4 encoders on each side, parts 1-4 in a 2 x 2 grid on the left,
the 9 page buttons under the screen, the big encoder and the volume on the right, and a row of 16 backlit step buttons.
  - RP2040, USB-MIDI to the Pi over the internal JST-SH (or the USB-C for tests), same power-key circuit as v1.1
  - 8 encoders on GPIO0-15 and the joystick (X GPIO27, Y GPIO28), as on the Sinecraft since its joystick
  - 40 switches through 5 x 74HC165: 9 pages, 4 parts, 8 encoder pushes, joystick push, 16 steps, OCT- / OCT+
  - 125 WS2812B-2020: 8 rings of 12, 4 part LEDs, 9 page LEDs, 16 step LEDs under the step switches
  - volume pot on GPIO26 (ADC0), LED data on GPIO22, shift registers on GPIO18-20, power key on GPIO16

Coordinates are panel millimetres (origin = top-left corner of the 435 x 240 mm top, y towards the player), the same
as the Polycraft panel design. The KiCad board adds OFFSET.
"""
import math
import os

OFFSET = (20.0, 20.0)
LIB = "/home/claude/lib"
OWN = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "footprints")
PLANES = ("GND", "+5V_LED")
POWER_NETS = ("+5V", "VBUS_C", "VBUS_J")
MID_NETS = ()
TEXT_POS = (30, 128)

L = LIB + "/fp/"
FP = {
    "R0402": L + "Resistor_SMD.pretty/R_0402_1005Metric.kicad_mod",
    "C0402": L + "Capacitor_SMD.pretty/C_0402_1005Metric.kicad_mod",
    "C0603": L + "Capacitor_SMD.pretty/C_0603_1608Metric.kicad_mod",
    "C1206": L + "Capacitor_SMD.pretty/C_1206_3216Metric.kicad_mod",
    "R0603": L + "Resistor_SMD.pretty/R_0603_1608Metric.kicad_mod",
    "RP2040": OWN + "/RP2040-QFN-56.kicad_mod",
    "SOIC8W": L + "Package_SO.pretty/SOIC-8_5.23x5.23mm_P1.27mm.kicad_mod",
    "SOIC16": L + "Package_SO.pretty/SOIC-16_3.9x9.9mm_P1.27mm.kicad_mod",
    "SOT23": L + "Package_TO_SOT_SMD.pretty/SOT-23.kicad_mod",
    "SOT353": L + "Package_TO_SOT_SMD.pretty/SOT-353_SC-70-5.kicad_mod",
    "XTAL": L + "Crystal.pretty/Crystal_SMD_3225-4Pin_3.2x2.5mm.kicad_mod",
    "SOD123": L + "Diode_SMD.pretty/D_SOD-123.kicad_mod",
    "USBC": L + "Connector_USB.pretty/USB_C_Receptacle_HRO_TYPE-C-31-M-12.kicad_mod",
    "JSTSH4": L + "Connector_JST.pretty/JST_SH_SM04B-SRSS-TB_1x04-1MP_P1.00mm_Horizontal.kicad_mod",
    "JSTPH2": L + "Connector_JST.pretty/JST_PH_S2B-PH-SM4-TB_1x02-1MP_P2.00mm_Horizontal.kicad_mod",
    "JSTPH3V": L + "Connector_JST.pretty/JST_PH_B3B-PH-K_1x03_P2.00mm_Vertical.kicad_mod",
    "HDR3": L + "Connector_PinHeader_2.54mm.pretty/PinHeader_1x03_P2.54mm_Vertical.kicad_mod",
    "TACT": L + "Button_Switch_SMD.pretty/SW_SPST_SKQG_WithoutStem.kicad_mod",
    "ENC": L + "Rotary_Encoder.pretty/RotaryEncoder_Alps_EC11E-Switch_Vertical_H20mm.kicad_mod",
    "POT": L + "Potentiometer_THT.pretty/Potentiometer_Alps_RK09L_Single_Vertical.kicad_mod",
    "CHOC": LIB + "/ks/library/footprints/Switch_Keyboard_Kailh.pretty/SW_Kailh_Choc_V1_1.00u.kicad_mod",
    "LED": OWN + "/LED_WS2812B-2020.kicad_mod",
    "JOY": OWN + "/Joystick_Alps_RKJXV1224005.kicad_mod",
    "HOLE": L + "MountingHole.pretty/MountingHole_3.2mm_M3.kicad_mod",
}
FPNAME = {k: ("Polycraft:" + v.rsplit("/", 1)[1][:-10] if v.startswith(OWN) else
              "Switch_Keyboard_Kailh:SW_Kailh_Choc_V1_1.00u" if k == "CHOC" else
              v.split("/fp/")[1].replace(".pretty/", ":").replace(".kicad_mod", "")) for k, v in FP.items()}

LCSC = {
    "10k": "C25744", "5.1k": "C25905", "1uF": "C52923", "27R": "C25100", "27pF": "C1557",
    "100nF": "C1525", "10nF": "C15195", "1k": "C11702", "330R": "C25104", "10uF": "C19702",
    "RP2040": "C2040", "W25Q16JVSSIQ": "C131025", "74HC165D": "C5613", "74AHCT1G125": "C12495",
    "XC6206P332MR": "C5446", "X322512MSB4SI": "C9002", "B5819W": "C8598", "WS2812B-2020": "C965555",
    "TYPE-C-31-M-12": "C165948", "SM04B-SRSS-TB": "C160404", "S2B-PH-SM4-TB": "C295747",
    "TS-1187A-B-A-B": "C318884", "2N7002": "C8545", "100k": "C25741", "B3B-PH-K-S": "C131339",
    "RKJXV1224005": "C146170", "100uF": "C15008",
}

parts = []


def add(ref, fp, value, x, y, rot=0, pads=None, sym=None, dnp=False, lcsc=None):
    parts.append(dict(ref=ref, fp=fp, value=value, x=x, y=y, rot=rot, pads=pads or {}, sym=sym,
                      dnp=dnp, lcsc=lcsc if lcsc is not None else LCSC.get(value, "")))


_n = {"R": 0, "C": 0}


def R(value, a, b, x, y, rot=0, fp="R0402"):
    _n["R"] += 1
    add(f"R{_n['R']}", fp, value, x, y, rot, {"1": a, "2": b}, sym=("R", ["1", "2"]))


def C(value, a, b, x, y, rot=0, fp="C0402"):
    _n["C"] += 1
    add(f"C{_n['C']}", fp, value, x, y, rot, {"1": a, "2": b}, sym=("C", ["1", "2"]))


class Grid:
    """Small parts laid out in rows and columns from (x0, y0)."""
    def __init__(self, x0, y0, cols, dx=2.1, dy=2.6):
        self.x0, self.y0, self.cols, self.dx, self.dy, self.i = x0, y0, cols, dx, dy, 0

    def __call__(self):
        k = self.i
        self.i += 1
        return self.x0 + (k % self.cols) * self.dx, self.y0 + (k // self.cols) * self.dy


# ---------------- panel geometry ----------------
W_PANEL = 435.0
GLASS = (W_PANEL / 2 - 143.4 / 2, 8.0, W_PANEL / 2 + 143.4 / 2, 8.0 + 91.46)   # screen glass, x0 y0 x1 y1
COLS = [74.0, 104.0, 331.0, 361.0]
ROWS = [34.7, 72.7]
ENC_C = [(x, ROWS[0]) for x in COLS] + [(x, ROWS[1]) for x in COLS]   # knobs 1-4, 5-8
JOY_C = (395.0, 72.7)   # the joystick (as on the Sinecraft, where encoder 9 was), under the volume
PART_C = [(20.5, 40.0), (39.5, 40.0), (20.5, 66.0), (39.5, 66.0)]
PAGE = ["ENGINE", "VOICE", "PLUS", "FILTER", "ENV", "MOD", "SEQ", "FX", "MIXER"]
PAGE_C = [(133.3, 15.7 + 19 * k) for k in range(5)] + [(W_PANEL - 133.3, 25.2 + 19 * k) for k in range(4)]   # beside the screen
PAGE_LED_DX = [-11.5] * 5 + [11.5] * 4   # each page LED on the outer side of its button
STEP_C = [(72 + 22 * i + 6 * (i // 4), 111.5) for i in range(16)]
VOL_C = (395.0, 34.7)
STEP_LED_DY = 4.7          # LED under the Choc's light window (south side of the switch, away from its pins)

# board outline: the whole top behind the keyboard, with a notch for the screen (glass + 2 mm on the sides, 1 mm below)
NOTCH = (GLASS[0] - 2, GLASS[2] + 2, GLASS[3] + 1)   # 1 mm under the glass: the display's metal body is smaller than its glass
OUTLINE = [(4, 4), (NOTCH[0], 4), (NOTCH[0], NOTCH[2]), (NOTCH[1], NOTCH[2]), (NOTCH[1], 4), (431, 4), (431, 120.5), (4, 120.5)]
OUTLINE_IN = [(4.5, 4.5), (NOTCH[0] - 0.5, 4.5), (NOTCH[0] - 0.5, NOTCH[2] + 0.5), (NOTCH[1] + 0.5, NOTCH[2] + 0.5),
              (NOTCH[1] + 0.5, 4.5), (430.5, 4.5), (430.5, 120.0), (4.5, 120.0)]

# ---------------- connectors and power (top right corner) ----------------
def T2(x, y):     # Sinecraft v1.1 connector block, moved to this board's top right corner
    return x + 135.0, y - 102.0


usb = {p: "GND" for p in ("A1", "B12", "A12", "B1", "S1")}
usb.update({p: "VBUS_C" for p in ("A4", "B9", "A9", "B4")})
usb.update({"A5": "CC1", "B5": "CC2", "A6": "USB_DP", "B6": "USB_DP", "A7": "USB_DN", "B7": "USB_DN"})
add("J1", "USBC", "TYPE-C-31-M-12", *T2(292.3, 112), 90, usb,
    sym=("USB-C (test)", ["A1", "A4", "A5", "B5", "A6", "B6", "A7", "B7", "S1"]))
R("5.1k", "CC1", "GND", *T2(285.5, 119), 90)
R("5.1k", "CC2", "GND", *T2(287.5, 119), 90)
add("D1", "SOD123", "B5819W", *T2(285.5, 111), 90, {"1": "+5V", "2": "VBUS_C"}, sym=("D", ["1", "2"]))
add("J2", "JSTSH4", "SM04B-SRSS-TB", *T2(291.5, 125), 90,
    {"1": "GND", "2": "VBUS_J", "3": "USB_DP", "4": "USB_DN", "MP": "GND"}, sym=("USB interne (Pi)", ["1", "2", "3", "4"]))
add("D2", "SOD123", "B5819W", *T2(285.5, 125), 90, {"1": "+5V", "2": "VBUS_J"}, sym=("D", ["1", "2"]))
add("J3", "JSTPH2", "S2B-PH-SM4-TB", *T2(290.5, 137.5), 90, {"1": "+5V_LED", "2": "GND", "MP": "GND"},
    sym=("5V LED (Pi)", ["1", "2"]))
add("JP1", "R0603", "0R (test USB)", *T2(284.5, 134), 90, {"1": "+5V", "2": "+5V_LED"}, sym=("JP", ["1", "2"]),
    dnp=True, lcsc="")
C("10uF", "+5V_LED", "GND", *T2(282.5, 139.5), 90, fp="C0603")
C("10uF", "+5V_LED", "GND", *T2(280.5, 139.5), 90, fp="C0603")
add("D3", "SOD123", "B5819W", *T2(285.0, 143.5), 0, {"1": "+5V", "2": "+5V_LED"}, sym=("D", ["1", "2"]))
add("Q1", "SOT23", "2N7002", 414.0, 90.0, 0, {"1": "PWR_KEY", "2": "GND", "3": "PI_PWR_BUT"},
    sym=("2N7002", ["1", "2", "3"]))
R("100k", "PWR_KEY", "GND", 411.0, 90.0, 90)
add("J5", "JSTPH2", "S2B-PH-SM4-TB", 424.0, 92.0, 90, {"1": "PI_PWR_BUT", "2": "GND", "MP": "GND"},
    sym=("Pi 5 J2 (bouton)", ["1", "2"]))

# ---------------- RP2040 cluster (right strip, under the connectors) ----------------
def T(x, y):      # Sinecraft v1.1 RP2040 cluster, moved as one block
    return x + 205.5, y - 62.0


FANOUT = T(212.5, 121.5)
gp = {}
# encoder 1 moves from GPIO0/1 to GPIO23/24 (pins 35-36, on the chip's right side): all 8 encoders come from the west,
# and the chip's left side could not fan out 16 lines here. GPIO0/1 stay free.
encp = [35, 36, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16, 17, 18]   # ENC1 GPIO23/24, ENC2-8 GPIO2..15
for i in range(8):
    gp[str(encp[2 * i])] = f"ENC{i + 1}_A"
    gp[str(encp[2 * i + 1])] = f"ENC{i + 1}_B"
rp = {**gp}
for p in (1, 10, 22, 33, 42, 49, 43, 44, 48):
    rp[str(p)] = "+3V3"
for p in (23, 50, 45):
    rp[str(p)] = "+1V1"
rp.update({"57": "GND", "19": "GND", "20": "XIN", "21": "XOUT_R", "24": "SWCLK", "25": "SWDIO", "26": "RUN",
           "46": "USB_DN_R", "47": "USB_DP_R", "51": "QSPI_SD3", "52": "QSPI_SCLK", "53": "QSPI_SD0",
           "54": "QSPI_SD2", "55": "QSPI_SD1", "56": "QSPI_SS", "29": "SR_CLK", "30": "SR_LD", "31": "SR_QH",
           "34": "LED_D3V3", "38": "VOL", "39": "JOY_X", "40": "JOY_Y", "27": "PWR_KEY"})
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
add("U2", "RP2040", "RP2040", *T(212.5, 121.5), 0, rp, sym=("RP2040", [str(i) for i in range(1, 58)]))
add("U3", "SOIC8W", "W25Q16JVSSIQ", *T(212.5, 112), 0,
    {"1": "QSPI_SS", "2": "QSPI_SD1", "3": "QSPI_SD2", "4": "GND", "5": "QSPI_SD0", "6": "QSPI_SCLK",
     "7": "QSPI_SD3", "8": "+3V3"}, sym=("W25Q16JV", ["1", "2", "3", "4", "5", "6", "7", "8"]))
FLASH_NAMES = {"1": "/CS", "2": "DO(IO1)", "3": "/WP(IO2)", "4": "GND", "5": "DI(IO0)", "6": "CLK",
               "7": "/HOLD(IO3)", "8": "VCC"}
C("100nF", "+3V3", "GND", *T(212.5, 108.6), 0)
for net, y in [("+3V3", 117.5), ("+3V3", 119.5), ("+3V3", 121.5), ("+3V3", 123.5), ("+1V1", 125.5)]:
    C("100nF", net, "GND", *T(203.0, y), 0)     # 3.5 mm further left than on the Sinecraft: room for the encoder lines
for net, y in [("+3V3", 117.5), ("+3V3", 119.5), ("+1V1", 121.5), ("+3V3", 123.5), ("+3V3", 125.5)]:
    C("100nF", net, "GND", *T(218.5, y), 0)
C("1uF", "+3V3", "GND", *T(200.8, 117.5), 90)
C("1uF", "+1V1", "GND", *T(200.8, 121.5), 90)
C("100nF", "+3V3", "GND", *T(200.8, 125.5), 90)
add("Y1", "XTAL", "X322512MSB4SI", *T(207, 130), 0, {"1": "XIN", "2": "GND", "3": "XOUT", "4": "GND"},
    sym=("12MHz", ["1", "2", "3", "4"]))
C("27pF", "XIN", "GND", *T(204, 133), 90)
C("27pF", "XOUT", "GND", *T(210, 133), 90)
R("1k", "XOUT_R", "XOUT", *T(211, 128.5), 0)
R("27R", "USB_DP_R", "USB_DP", *T(220.5, 117.5), 90)
R("27R", "USB_DN_R", "USB_DN", *T(222, 117.5), 90)
add("U1", "SOT23", "XC6206P332MR", *T(218.5, 130), 0, {"1": "GND", "2": "+3V3", "3": "+5V"},
    sym=("XC6206", ["1", "2", "3"]))
C("1uF", "+5V", "GND", *T(221.5, 128.5), 90)
C("10uF", "+3V3", "GND", *T(218.5, 133.5), 0, fp="C0603")
R("10k", "RUN", "+3V3", *T(216, 137.5), 90)
add("SW1", "TACT", "TS-1187A-B-A-B", *T(210, 138.5), 0, {"1": "BOOT_N", "2": "GND"}, sym=("BOOTSEL", ["1", "2"]))
R("1k", "QSPI_SS", "BOOT_N", *T(215, 133.5), 90)
add("SW2", "TACT", "TS-1187A-B-A-B", *T(210, 145), 0, {"1": "RUN", "2": "GND"}, sym=("RESET", ["1", "2"]))
add("J4", "HDR3", "SWD", *T(217.5, 141), 0, {"1": "SWCLK", "2": "GND", "3": "SWDIO"}, sym=("SWD", ["1", "2", "3"]),
    dnp=True, lcsc="")
# LED data level shifter (3.3 V -> 5 V)
add("U7", "SOT353", "74AHCT1G125", *T(220.5, 111.5), 0,
    {"1": "GND", "2": "LED_D3V3", "3": "GND", "4": "LED_D5V", "5": "+5V_LED"},
    sym=("74AHCT1G125", ["1", "2", "3", "4", "5"]))
C("100nF", "+5V_LED", "GND", *T(220.5, 114.5), 0)
R("330R", "LED_D5V", "LED_DIN_0", *T(223, 108.8), 90)

# ---------------- encoders (+ their 10 nF filter caps just outside the ring) ----------------
for i, (cx, cy) in enumerate(ENC_C):
    n = i + 1
    add(f"ENC{n}", "ENC", "PEC11R-4220F-S0024", cx - 7.5, cy - 2.5, 0,
        {"A": f"ENC{n}_A", "B": f"ENC{n}_B", "C": "GND", "S1": f"ENC{n}_SW", "S2": "GND", "MP": "GND"},
        sym=("Encodeur", ["A", "B", "C", "S1", "S2"]), lcsc="C143797")
    yc = cy + 16.5
    C("10nF", f"ENC{n}_A", "GND", cx - 1.2, yc, 90)
    C("10nF", f"ENC{n}_B", "GND", cx + 1.2, yc, 90)

# ---------------- buttons ----------------
for k, (x, y) in enumerate(PAGE_C):
    add(f"SW{11 + k}", "CHOC", f"Choc {PAGE[k]}", x, y, 0, {"1": f"SW_{PAGE[k]}", "2": "GND"},
        sym=(PAGE[k], ["1", "2"]), lcsc="C400229")
for k, (x, y) in enumerate(PART_C):
    add(f"SW{31 + k}", "CHOC", f"Choc PART{k + 1}", x, y, 0, {"1": f"SW_PART{k + 1}", "2": "GND"},
        sym=(f"PART {k + 1}", ["1", "2"]), lcsc="C400229")
for k, (x, y) in enumerate(STEP_C):
    add(f"SW{41 + k}", "CHOC", f"Choc STEP{k + 1}", x, y, 0, {"1": f"SW_STEP{k + 1}", "2": "GND"},
        sym=(f"STEP {k + 1}", ["1", "2"]), lcsc="C400229")
add("J6", "JSTPH3V", "B3B-PH-K-S", 14.0, 100.0, 0, {"1": "SW_OCTDN", "2": "GND", "3": "SW_OCTUP"},
    sym=("Boutons OCT", ["1", "2", "3"]))

# joystick: Alps RKJXV1224005, two 10 k pots read straight by the ADC (a capacitor to ground only) and the centre push
add("JOY1", "JOY", "RKJXV1224005", JOY_C[0], JOY_C[1], 0,
    {"X1": "GND", "X2": "JOY_X", "X3": "+3V3", "Y1": "GND", "Y2": "JOY_Y", "Y3": "+3V3",
     "a": "JOY_SW", "c": "JOY_SW", "b": "GND", "d": "GND", "F": "GND"},
    sym=("Joystick", ["X1", "X2", "X3", "Y1", "Y2", "Y3", "a", "b", "c", "d"]))
C("100nF", "JOY_X", "GND", JOY_C[0] - 12.0, JOY_C[1], 90)
C("100nF", "JOY_Y", "GND", JOY_C[0] - 3.0, JOY_C[1] - 11.5, 0)

# volume
add("RV1", "POT", "RK09L1140 A10k", VOL_C[0] - 7.5, VOL_C[1] + 2.5, 0, {"1": "GND", "2": "VOL", "3": "+3V3"},
    sym=("Volume", ["1", "2", "3"]), lcsc="C470448")
C("100nF", "VOL", "GND", VOL_C[0] + 8.5, VOL_C[1] + 12.0, 90)

# ---------------- shift registers (5 x 74HC165, chained) + their pull-ups ----------------
# chain: U9 (QH -> RP2040) <- U10 <- U11 <- U8 <- U12 (SER = GND); the firmware reads U9 first
SR = [  # ref, x, y, rot, its 8 inputs (A..H), pull-up grid (x0, y0, cols); the first one's QH goes to the RP2040
    ("U9", 346.0, 53.7, 90, ["SW_MOD", "SW_SEQ", "SW_FX", "SW_MIXER", "ENC3_SW", "ENC4_SW", "ENC7_SW", "ENC8_SW"],
     (355.0, 55.5, 9)),
    ("U10", 346.0, 93.0, 90, [f"SW_STEP{k}" for k in range(9, 17)], (336.0, 98.5, 9)),
    ("U11", 89.0, 93.0, 90, [f"SW_STEP{k}" for k in range(1, 9)], (80.0, 98.5, 9)),
    ("U8", 89.0, 53.7, 90, ["SW_ENGINE", "SW_VOICE", "SW_PLUS", "SW_FILTER", "SW_ENV", "ENC1_SW", "ENC2_SW", "ENC5_SW"],
     (60.0, 55.5, 9)),
    ("U12", 40.0, 88.0, 0, ["SW_PART1", "SW_PART2", "SW_PART3", "SW_PART4", "ENC6_SW", "JOY_SW", "SW_OCTDN", "SW_OCTUP"],
     (48.0, 84.0, 3)),
]
DPINS = ["11", "12", "13", "14", "3", "4", "5", "6"]   # A..H
SR_NAMES = {"1": "SH/LD", "2": "CLK", "3": "E", "4": "F", "5": "G", "6": "H", "7": "/QH", "8": "GND", "9": "QH",
            "10": "SER", "11": "A", "12": "B", "13": "C", "14": "D", "15": "CLK_INH", "16": "VCC"}
for u, (ref, x, y, rot, ins, (gx, gy, gc)) in enumerate(SR):
    pads = {"1": "SR_LD", "2": "SR_CLK", "15": "GND", "16": "+3V3", "8": "GND",
            "9": "SR_QH" if u == 0 else f"SR_Q{u}", "10": f"SR_Q{u + 1}" if u < len(SR) - 1 else "GND"}
    for j, p in enumerate(DPINS):
        pads[p] = ins[j]
    add(ref, "SOIC16", "74HC165D", x, y, rot, pads, sym=("74HC165", [str(i) for i in range(1, 17)]))
    g = Grid(gx, gy, gc, dx=2.1, dy=2.6)
    C("100nF", "+3V3", "GND", *g(), 90)
    for net in ins:
        R("10k", net, "+3V3", *g(), 90)

# ---------------- LEDs (one data chain) ----------------
led_pos = []   # (x, y, rot, cap_x, cap_y, cap_rot, ring)
def ring(n):
    cx, cy = ENC_C[n - 1]
    for k in range(12):
        a = 15 + 30 * k
        r = math.radians(a)
        led_pos.append((cx + 11 * math.cos(r), cy + 11 * math.sin(r), 90 - a,
                        cx + 13.8 * math.cos(r), cy + 13.8 * math.sin(r), -(a + 90), k % 3 == 0))
def lone(x, y, cdx=2.8):
    led_pos.append((x, y, 0, x + cdx, y, 90, True))
# order: right block rings, right page column, steps right to left, left page column, left block rings, parts
for n in (4, 3, 7, 8):
    ring(n)
for k in range(5, 9):
    lone(PAGE_C[k][0] + PAGE_LED_DX[k], PAGE_C[k][1])
for x, y in reversed(STEP_C):
    # its capacitor goes between two switches: the Choc's housing sits 0.2 mm above the board outside the light window
    lone(x, y + STEP_LED_DY, cdx=-9.0)
for k in reversed(range(5)):
    lone(PAGE_C[k][0] + PAGE_LED_DX[k], PAGE_C[k][1])
for n in (2, 1, 5, 6):
    ring(n)
for x, y in (PART_C[1], PART_C[0], PART_C[2], PART_C[3]):
    lone(x, y - 10.85)
LED_NAMES = {"1": "DO", "2": "GND", "3": "DI", "4": "VDD"}
for k, (x, y, rot, cx, cy, crot, cap) in enumerate(led_pos):
    add(f"LED{k + 1}", "LED", "WS2812B-2020", x, y, rot,
        {"1": f"LED_DIN_{k + 1}" if k + 1 < len(led_pos) else "LED_DOUT_END", "2": "GND", "3": f"LED_DIN_{k}",
         "4": "+5V_LED"}, sym=("WS2812B", ["1", "2", "3", "4"]))
    if cap:
        C("100nF", "+5V_LED", "GND", cx, cy, crot)

# ---------------- mounting holes ----------------
for k, (x, y) in enumerate([(8, 8), (60, 8), (375, 8), (8, 116), (58, 116), (318, 96), (404, 98)]):
    add(f"H{k + 1}", "HOLE", "M3", x, y, 0, {}, sym=None, lcsc="", dnp=True)

# ---------------- as on the Sinecraft's panel after its independent review (December 2026) ----------------
# (at the end, so the references above keep their numbers)
# 10 k pull-ups on the encoders' A / B (Bourns' recommended filter: 10 k + 10 nF; the RP2040's own 50-80 k pull-ups
# are slow next to the 10 nF), just under each encoder's two 10 nF
for i, (cx, cy) in enumerate(ENC_C):
    R("10k", f"ENC{i + 1}_A", "+3V3", cx - 1.2, cy + 18.6, 90)
    R("10k", f"ENC{i + 1}_B", "+3V3", cx + 1.2, cy + 18.6, 90)
# 100 uF on the LEDs' 5 V, next to J3 where it comes in (the LEDs' current steps when they change together)
C("100uF", "+5V_LED", "GND", *T2(277.5, 139.5), 90, fp="C1206")

# a step LED sits inside its switch's outline, under the light window: those pairs may overlap
OVERLAP_OK = set()
for k, (x, y) in enumerate(STEP_C):
    for p in parts:
        if (p["ref"].startswith("LED") or p["ref"].startswith("C")) and abs(p["y"] - (y + STEP_LED_DY)) < 0.01 \
                and abs(p["x"] - x) < 3:
            OVERLAP_OK.add((f"SW{41 + k}", p["ref"]))

PIN_NAMES = {"U2": RP_NAMES, "U3": FLASH_NAMES, **{s[0]: SR_NAMES for s in SR}}
for p in parts:
    if p["ref"].startswith("LED"):
        PIN_NAMES[p["ref"]] = LED_NAMES

if __name__ == "__main__":
    nets = sorted({n for p in parts for n in p["pads"].values()})
    print(len(parts), "parts,", len(nets), "nets,", len(led_pos), "LEDs")
    from collections import Counter
    cnt = Counter(n for p in parts for n in p["pads"].values())
    print("single-pin nets:", [n for n, k in cnt.items() if k < 2])

# the encoder courtyard is a square; its corners reach the ring LEDs at 45 degrees, but the body itself stays inside
# the ring (as on the Sinecraft board)
for p in parts:
    if p["ref"].startswith("LED"):
        for n in range(1, 9):
            OVERLAP_OK.add((f"ENC{n}", p["ref"]))
