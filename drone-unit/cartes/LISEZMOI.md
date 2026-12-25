# Drone Unit : cartes

| Dossier | Carte |
|---|---|
| `principale/` | Carte principale **v0.6**, 222 × 107 mm, 2 couches. Pièces de surface, Seed et connecteurs dessous. |
| `facade/` | Façade **v0.2**, 232 × 142 mm, 2 couches, sans composant. Zones tactiles en cuivre sous le vernis. **En attente** des mesures du joystick. |
| `simulation/` | Simulations ngspice : entrée audio, MIDI IN, alimentation (modèles simplifiés). |
| `generateur/` | Scripts Python et routeur C++ qui produisent les deux cartes. |

![Dessous de la carte principale](principale/apercu-dessous.png)

## Commande chez JLCPCB (carte principale)

`Nocturne gerbers v0.6.zip`, `Nocturne BOM JLCPCB.csv` et `Nocturne CPL JLCPCB.csv` : 2 couches, 1,6 mm, assemblage **Economic**, côté **Bottom**.

Avant de payer, vérifier dans l'aperçu l'orientation de U2, U3, U4, U5, U6, D1, C13 et C17.

## À souder à la main

- 7 encodeurs Alps EC11E18244A5 (C255515)
- 1 potentiomètre Alpha RD901F-40, 10 kΩ linéaire
- 2 boutons poussoirs 6 × 6 mm, tige de 14 mm
- 2 barrettes femelles 1 × 20 pour la Seed
- Connecteurs JST XH, pas de **2,5 mm**

## Connecteurs

| Repère | Rôle | Broches |
|---|---|---|
| J1 | Écran, dans l'ordre du Waveshare | VCC, GND, DIN, CLK, CS, DC, RES |
| J2 | Joystick | GND, 3V3A, X, Y, SW (non utilisé) |
| J3 | Tactile, vers la façade | T0 à T11, GND, GND |
| J4 | Sortie audio | L, GND, R |
| J5 | Entrée audio | signal, GND |
| J6 | MIDI IN (TRS type A) | bague, pointe |
| J7 | Entrée 5 V | 5 V, GND |
| J8 | Switch d'alimentation | 5 V, VIN |

L'écran a son propre régulateur 3,3 V (U6). Il ne s'allume que si le 5 V arrière est branché. R30 reste vide.

La prise USB-C arrière doit avoir ses deux résistances de 5,1 kΩ (CC1 et CC2).

Première mise sous tension : suivre [MISE-EN-ROUTE.md](MISE-EN-ROUTE.md).

La switch ne coupe pas l'alimentation qui arrive par la prise USB de la Seed.

## Zones tactiles

T0 FOUNDATION, T1 RESONATOR, T2 PARTICLES, T3 ABYSS, puis T4 à T11 pour la surface, **de droite à gauche** (T11 est la zone la plus à gauche). Le firmware doit tenir compte de cet ordre.

## Broches de la Seed

| Fonction | Broches |
|---|---|
| Encodeurs (A, B) | MASS D0 D1, TENSION D2 D3, DEPTH D4 D5, MOTION D6 D26, DARKNESS D18 D19, DISSOLVE D20 D21, navigation D22 D23 |
| Écran | CS D7, CLK D8, DC D9, DIN D10, RES D24 |
| I2C | SCL D11, SDA D12 (MPR121 en 0x5A, MCP23017 en 0x20) |
| MIDI IN | D14 |
| Volume, joystick X, joystick Y | D15, D16, D17 |
| Interruption du tactile | D27 |
| Libres | D13, D25, D28, D29, D30 |

Les poussoirs des encodeurs sont sur GPA0 à GPA6 du MCP23017, SAVE sur GPB0, MEMORY sur GPB1.

## Vérifications faites

- Aucun court-circuit, aucune erreur d'espacement, aucune pastille non reliée.
- Schéma et carte comparés : 274 broches, aucune différence.
- Façade : trous alignés avec la carte principale, ruban tactile droit, broche à broche.

## À vérifier

1. La Seed3 reçue : écart entre les rangées (15,24 mm prévu). Le fabricant annonce le même brochage et la même empreinte que la première Seed.
2. Le joystick, l'écran et les boutons, avec un gabarit imprimé à l'échelle 1:1.
3. Le courant total sur le 5 V : environ 0,5 A estimé, avec 0,3 A supposé pour la Seed.

## Générateur

Il suppose KiCad 7 avec ses bibliothèques standard. Dans `generateur/` : `board.py`, `prep.py`, compiler et lancer `r.cpp`, puis `finish.py`, `drc.py`, `sch.py` et `pack.py`. `facade.py` a besoin de la police Jost, dont le chemin est à ajuster au début du fichier.
