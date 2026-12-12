# Polycraft : carte principale v1

La carte principale porte le Teensy 4.1, qui calcule les oscillateurs, les enveloppes et le LFO des 6 voix. Elle envoie le son brut et les tensions de contrôle aux 3 cartes voix, mélange leurs sorties en stéréo, et porte toutes les prises du panneau arrière.

## Ce qu'elle contient
- **Teensy 4.1** sur deux supports femelles 1×24. Le port USB est du côté du panneau arrière.
- **3 × PCM5102A** (DAC audio I2S) : une sortie par voix. Ils utilisent la sortie I2S à 6 canaux du Teensy (`AudioOutputI2SHex`), sur les broches 7, 32 et 9. BCK = 21, LRCK = 20. SCK est à la masse : le PLL interne fabrique l'horloge.
- **2 × DAC8568** (tensions de contrôle, 0 à 5 V, référence interne) :
  - DAC 1 : CUT1 à CUT6, RES, SPREAD.
  - DAC 2 : VCA1 à VCA6, VOL, plus un canal libre.
  - Bus SPI du Teensy (11 = MOSI, 13 = SCK, 10 et 37 = sélection), passé en 5 V par un 74AHCT125.
- **Mixage stéréo** avec 3 TL074 et une SSI2164 :
  - un bus mono, et un bus d'écart où les voix paires et impaires sont pondérées 1, 0,6 et 0,3 ;
  - la cellule 1 de la SSI2164 dose l'écart (knob SPREAD) ;
  - les cellules 2 et 3 font le volume général (L et R).
- **Sorties** :
  - ligne L et R (jacks 6,35 mm, résistance de 100 Ω en série) ;
  - casque (jack 6,35 mm stéréo, suiveur NJM4556 et 33 Ω).
- **MIDI IN/OUT** : optocoupleur H11L1 pour l'entrée, tampon 74AHCT1G125 en 5 V pour la sortie, sur Serial1 du Teensy (broches 0 et 1).
- **Sustain** : jack 6,35 mm vers la broche 3, avec une résistance de tirage. Le firmware détecte la polarité de la pédale au démarrage.
- **Alimentation** depuis l'adaptateur 12 V :
  - polyfusible 1,5 A et diode SS34 contre l'inversion de polarité ;
  - module isolé TRACO TEN 10-1223 (±15 V), puis 7812 et 7912 pour ±12 V ;
  - Mornsun K7805-500R3 pour le 5 V ;
  - XC6206 pour le 3,3 V analogique des PCM5102A.

## Connecteurs
| Repère | Où | Rôle |
|---|---|---|
| J1 | arrière | entrée 12 V (PJ-102AH, centre positif) |
| J2 à J5 | arrière | sustain, casque, sortie L, sortie R (Neutrik NMJ6HCD2) |
| J6, J7 | arrière | MIDI IN et OUT, reliés par câble aux prises DIN vissées au panneau (1 = DIN 4, 2 = DIN 5, 3 = DIN 2 sur la sortie) |
| J8, J9 | — | supports du Teensy |
| J10 à J12 | bas | nappes vers les cartes voix 1, 2 et 3 (même brochage que J1 de la carte voix) |
| J13 | bas | façade : 5 V, GND, TX3 (14), RX3 (15) |
| J14 | bas | clavier : 5 V, GND, TX4 (17), RX4 (16) |

## Carte
- 200 × 110 mm, 4 couches : In1 = GND, In2 = +12 V. Les autres alimentations passent en pistes larges.
- Le panneau arrière est le bord du haut. Les jacks et l'entrée 12 V y affleurent. L'USB du Teensy est à environ 3 mm du bord : prévoir une ouverture ou une petite rallonge USB de panneau.
- Entièrement routée. Le DRC de KiCad ne trouve aucune erreur électrique et aucune connexion manquante. Il reste des avertissements de sérigraphie, et quelques liaisons thermiques au plan incomplètes, déjà doublées par des pistes.

## À vérifier avant de commander
1. **Teensy 4.1** :
   - **couper le pont VUSB-VIN** sous la carte, sinon le 5 V de la carte remonterait dans l'USB de l'ordinateur ;
   - comparer le brochage des deux supports avec la carte de brochage officielle de PJRC.
2. **Brochage du DAC8568** (TSSOP-16) avec la fiche technique : 1 = LDAC, 2 = SYNC, 4 = VOUTA… J'ai suivi le brochage commun aux DAC7568/8168/8568.
3. **TEN 10-1223** : brochage 1 = +Vin, 2 = −Vin, 3 = +Vout, 4 = commun, 5 = −Vout. Ce module coûte environ 30 $. Un équivalent Mornsun moins cher doit avoir exactement le même brochage au format 2″ × 1″.
4. **SSI2164** : mêmes remarques que pour la carte voix (stock JLCPCB, brochage).
5. **À souder à la main** (`pieces-a-souder.csv`) : les 4 jacks Neutrik, les 2 supports 1×24 du Teensy et le module TEN 10.
6. Les résistances et condensateurs n'ont pas de numéro LCSC. L'outil BOM de JLCPCB les associe par valeur et boîtier.

## Fichiers
Même organisation que la carte voix :
- le projet KiCad ;
- le schéma en PDF et l'aperçu du routage ;
- les Gerbers, la liste des pièces (BOM) et le placement (CPL) pour JLCPCB ;
- `generateur/`, avec `design.py` qui décrit les pièces et les signaux.
