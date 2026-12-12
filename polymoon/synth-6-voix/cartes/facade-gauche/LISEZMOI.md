# Polycraft : façade gauche v1

Carte de 216 × 115 mm, 4 couches (In1 GND, In2 +3V3). Elle porte les sections **LFO**, **VCO** et **MIX**, et le RP2040 qui lit toute la façade (les deux cartes).

## Ce qu'elle lit
- 10 potentiomètres (RV1 à RV10) et les 2 molettes, par un 74HC4067 (U4) vers l'ADC0 (GPIO26).
- Les 12 potentiomètres de la carte droite, par son propre 74HC4067, vers l'ADC1 (GPIO27). Les lignes de sélection S0 à S3 (GPIO16 à 19) sont partagées.
- 6 inverseurs à 3 positions sur la carte (SW1 à SW6) et le sélecteur de la molette MOD (J4). Chaque position va directement sur un GPIO, avec le pull-up interne :
  - GPIO2/3 : forme du LFO
  - GPIO4/5 : destination du LFO
  - GPIO6/7 : forme de VCO1
  - GPIO8/9 : forme de VCO2
  - GPIO10/11 : octave de VCO2
  - GPIO12/13 : octave de VCO3
  - GPIO14/15 : destination de la molette MOD
- Les inverseurs de la carte droite par un 74HC165 et ses LED par un 74HC595 :
  - GPIO20 : horloge commune
  - GPIO25 : /PL
  - GPIO28 : Q7
  - GPIO23 : données des LED
  - GPIO24 : verrou des LED

## Connexions
| Repère | Rôle | Brochage |
|---|---|---|
| J1 (JST PH 4) | Carte principale J13 | 1 5V, 2 GND, 3 RX (venant du TX3 du Teensy), 4 TX (vers le RX3 du Teensy). UART0, 1 Mbaud |
| J2 / J3 (JST PH 3) | Molettes PITCH et MOD | 1 +3V3, 2 curseur, 3 GND |
| J4 (JST PH 3) | Sélecteur 3 positions de la molette MOD | 1 A, 2 commun GND, 3 B |
| J5 (IDC 2×7) | Nappe vers la façade droite | 1 +3V3, 2 GND, 3-6 S0-S3, 7 MUXR, 8 GND, 9 SR_CLK, 10 SR_PL, 11 SR_QH, 12 LED_SER, 13 LED_RCLK, 14 GND |
| J7 (USB-C) | Programmation du RP2040. La diode D1 alimente la carte par USB sans renvoyer de tension vers la carte principale | |
| J6 (SWD) | Débogage, non monté | |

Le cœur RP2040 reprend celui de la façade du Sinecraft : flash W25Q16, quartz 12 MHz, régulateur XC6206 3,3 V, boutons BOOTSEL et RESET.

## Fichiers
- `polycraft-facade-gauche.kicad_pro / .kicad_sch / .kicad_pcb` : projet KiCad 7
- `polycraft-facade-gauche-schema.pdf`
- `polycraft-facade-gauche-gerbers-jlcpcb.zip`, `jlcpcb-bom.csv`, `jlcpcb-cpl.csv`
- `pieces-a-souder.csv` : pièces à souder à la main (potentiomètres, inverseurs, connecteurs)
- `generateur/` : scripts qui produisent la carte (`design.py` décrit les pièces et les nets)

## À vérifier avant commande
- La hauteur des potentiomètres (Alpha RD901F) et des inverseurs (NKK G1xJP) par rapport à la façade : leurs canons doivent sortir à la même hauteur.
- La position des trous de fixation par rapport au boîtier.
- La référence LCSC du 74HC4067 (laissée vide : à choisir au moment de commander).
