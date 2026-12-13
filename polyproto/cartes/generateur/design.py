"""PolyProto : positions et connexions des deux cartes.

Coordonnées en mm de façade : origine au coin haut gauche de la façade (204 x 147,6 mm), y vers l'avant
(vers le musicien). Elles viennent du dessin validé (unités du dessin * 0,6). Les cartes KiCad ajoutent OFFSET.
"""
OFFSET = (20.0, 20.0)
PW, PD = 204.0, 147.6


def mx(p): return round((p - 20) * .6, 3)
def mz(p): return round((p - 10) * .6, 3)


# ---------------------------------------------------------------- façade (dessin validé)
R1, R2, R3, R4 = 46, 104, 162, 220
# (x, y du dessin, texte, net du curseur, rayon du bouton en mm)
KNOBS = [
    (130, R1, "WAVE A", "POT_WAVEA", 8), (172, R1, "OCT A", "POT_OCTA", 8), (214, R1, "WAVE B", "POT_WAVEB", 8),
    (256, R1, "TUNE B", "POT_TUNEB", 8), (298, R1, "MIX", "POT_MIX", 8), (340, R1, "NOISE", "POT_NOISE", 8),
    (130, R2, "RESO", "POT_RESO", 8), (186, R2, "ENV", "POT_ENV", 8), (242, R2, "HPF", "POT_HPF", 8),
    (322, R2, "CUTOFF", "POT_CUTOFF", 13),
    (130, R3, "ATTACK", "POT_ATT", 8), (200, R3, "DECAY", "POT_DEC", 8), (270, R3, "SUSTAIN", "POT_SUS", 8),
    (340, R3, "GLIDE", "POT_GLIDE", 8),
    (130, R4, "RATE", "POT_L1RATE", 8), (200, R4, "AMOUNT", "POT_L1AMT", 8), (270, R4, "RATE", "POT_L2RATE", 8),
    (340, R4, "AMOUNT", "POT_L2AMT", 8),
    (65, 223, "VOLUME", "POT_VOL", 8),
]
TITLES = [(118, R1, "OSC", "l"), (118, R2, "FILTER", "l"), (118, R3, "ENVELOPE", "l"), (118, R4, "LFO 1", "l"),
          (258, R4, "LFO 2", "l"), (65, 223, "MASTER", "c")]
# boutons : (x, y du dessin, net, texte sous le bouton)
BUTTONS = [(65, 102, "BTN_UP", ""), (65, 134, "BTN_DOWN", ""), (48, 118, "BTN_LEFT", ""), (82, 118, "BTN_RIGHT", ""),
           (50, 160, "BTN_OK", "OK"), (80, 160, "BTN_BACK", "BACK")]
OLED_C = (mx(65), mz(66))          # centre de la fenêtre de l'écran
OLED_WIN = (25.0, 14.0)            # fenêtre découpée dans la façade
NAME_C = (mx(65), 18.0)            # POLYPROTO en lettres pixel
MOUNT = [(mx(29), mz(19)), (mx(351), mz(19)), (mx(29), mz(247)), (mx(351), mz(247))]
DIVIDER = ((mx(110), mz(26)), (mx(110), mz(240)))
CUTOFF_RING = 14.0
POT_HOLE = 7.5                     # bague M7 de l'Alps RK09K
BTN_HOLE = 7.5                     # capuchon rond de 7 mm sur bouton 6 x 6 mm, tige de 13 mm

# ---------------------------------------------------------------- carte principale
# 16 potentiomètres sur le mux, dans l'ordre des canaux du firmware (kMuxMap)
MUX_ORDER = ["POT_WAVEA", "POT_OCTA", "POT_WAVEB", "POT_TUNEB", "POT_MIX", "POT_NOISE", "POT_ENV", "POT_HPF",
             "POT_ATT", "POT_DEC", "POT_SUS", "POT_GLIDE", "POT_L1RATE", "POT_L1AMT", "POT_L2RATE", "POT_L2AMT"]
DIRECT = {"POT_CUTOFF": "A1", "POT_RESO": "A2", "POT_VOL": "A3"}

# Daisy Seed vue de dessus, USB en haut : 1-20 à gauche de haut en bas, 21-40 à droite de bas en haut
SEED_PINS = {
    1: "D0", 2: "D1", 3: "D2", 4: "D3", 5: "D4", 6: "D5", 7: "D6", 8: "D7", 9: "D8", 10: "D9", 11: "D10",
    12: "D11", 13: "D12", 14: "D13", 15: "D14", 16: "AUDIO_IN_L", 17: "AUDIO_IN_R", 18: "AUDIO_OUT_L",
    19: "AUDIO_OUT_R", 20: "AGND", 21: "3V3_A", 22: "D15/A0", 23: "D16/A1", 24: "D17/A2", 25: "D18/A3",
    26: "D19/A4", 27: "D20/A5", 28: "D21/A6", 29: "D22/A7", 30: "D23/A8", 31: "D24/A9", 32: "D25/A10",
    33: "D26", 34: "D27", 35: "D28/A11", 36: "D29", 37: "D30", 38: "3V3_D", 39: "VIN", 40: "DGND"}
SEED_NETS = {2: "MUX_S0", 3: "MUX_S1", 4: "MUX_S2", 5: "MUX_S3", 6: "BTN_OK", 7: "BTN_BACK", 8: "BTN_UP",
             9: "BTN_DOWN", 10: "BTN_LEFT", 11: "BTN_RIGHT", 12: "I2C_SCL", 13: "I2C_SDA", 15: "MIDI_RX",
             18: "AUDIO_L", 20: "GND", 21: "+3V3A", 22: "MUX_SIG", 23: "POT_CUTOFF", 24: "POT_RESO",
             25: "POT_VOL", 38: "+3V3D", 40: "GND"}
SEED_AT = (44.62, 5.5)   # Seed sous la colonne de gauche : (milieu des deux rangées en x, broche du bout USB en y), USB-C au bord arrière

# CD74HC4067 (SOIC-24W)
MUX_PINS = {1: "MUX_SIG", 9: "I0", 8: "I1", 7: "I2", 6: "I3", 5: "I4", 4: "I5", 3: "I6", 2: "I7",
            23: "I8", 22: "I9", 21: "I10", 20: "I11", 19: "I12", 18: "I13", 17: "I14", 16: "I15",
            10: "S0", 11: "S1", 14: "S2", 13: "S3", 15: "/E", 12: "GND", 24: "VCC"}
MUX_AT = (118.0, 39.0)

MAIN_OUTLINE = [(3, 12), (12, 12), (12, 3), (192, 3), (192, 12), (201, 12), (201, 135.6), (192, 135.6),
                (192, 144.6), (12, 144.6), (12, 135.6), (3, 135.6)]   # encoches aux coins pour les vis de la façade

# entretoises M3 entre la façade et la carte principale (les RK09K en stock n'ont pas de bague filetée)
STANDOFFS = [(80.0, 8.0), (140.0, 10.0), (46.0, 140.0), (130.0, 140.0), (170.0, 140.0)]
