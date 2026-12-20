# PolyProto v1 : commande du premier prototype

Commandé le 13 décembre 2026, pour **2 appareils**.

## JLCPCB / JLC3DP

| Article | Fichiers | Options | Qté |
|---|---|---|---|
| Carte principale (PCB) | `cartes/principale/polyproto-main-gerbers-jlcpcb.zip` | 2 couches, 1,6 mm, verte, OSP | 5 |
| Carte principale (assemblage) | `jlcpcb-bom-main.csv` + `jlcpcb-cpl-main.csv` | Standard PCBA, **Top side only** | 2 |
| Façade | `cartes/facade/polyproto-facade-gerbers-jlcpcb.zip` | 2 couches, 1,6 mm, vernis noir, sérigraphie blanche, OSP, sans assemblage | 5 |
| Boîtier (JLC3DP) | `boitier/polyproto-boitier.stl` | Résine Imagine Black | 1 |

Total JLCPCB + JLC3DP : environ 242 $ US, livraison comprise.

Points vérifiés dans l'outil de placement de JLCPCB : potentiomètres et boutons centrés, broche 1 de U1 (mux) en bas à gauche, broche 1 de U2 (H11L1) en haut à gauche, cathode de D1 à gauche.

**À surveiller** : si le boîtier a été imprimé avec l'ancien STL, le mur au trou MIDI IN fait 2,5 mm au lieu de 1 mm. Il faut alors creuser de l'intérieur un dégagement d'environ 20 mm de diamètre autour du trou, jusqu'à environ 1 mm de mur (foret à étages, Forstner de 20 mm ou Dremel), parce que le jack Amphenol accepte 1,15 mm de panneau au maximum.

## DigiKey Canada

| Pièce | Pour | N° DigiKey | Qté commandée | Qté utile (2 appareils) | Lien |
|---|---|---|---|---|---|
| Sullins PPTC201LFBN-RC, barrette femelle 1×20, 8,5 mm | Daisy Seed (J4, J5, à souder soi-même) | S7018-ND | 10 | 4 | [lien](https://www.digikey.ca/en/products/detail/sullins-connector-solutions/PPTC201LFBN-RC/810158) |
| Amphenol ACJS-MV35-3, jack 3,5 mm stéréo de panneau | MIDI IN | 889-1821-ND | 4 | 2 | [lien](https://www.digikey.ca/en/products/detail/amphenol-audio/ACJS-MV35-3/7105426) |
| Adafruit 261, câble JST PH 2 broches | J3 → LINE OUT | 1528-261-ND | 4 | 2 | [lien](https://www.digikey.ca/en/products/detail/adafruit-industries-llc/261/5353586) |
| Adafruit 4336, câble JST PH 3 broches fiche-fiche (coupé en deux) | J2 → MIDI IN | 1528-4336-ND | 4 | 1 | [lien](https://www.digikey.ca/en/products/detail/adafruit-industries-llc/4336/10650639) |
| IO Audio IO-M3X8STP-50, vis autotaraudeuses M3 × 8 noires, sachet de 50 | 4 coins de la façade | 1937-IO-M3X8STP-50-ND | 1 sachet | 8 vis | [lien](https://www.digikey.ca/en/products/detail/io-audio-technologies/IO-M3X8STP-50/13954515) |

Jack LINE OUT : jack mono 6,35 mm de panneau déjà en stock (filetage 3/8" ou M9, trou de 9,7 mm, mur de 2,5 mm). Équivalent DigiKey si besoin : Switchcraft 11, SC1085-ND ([lien](https://www.digikey.ca/en/products/detail/switchcraft-inc/11/109515)).

## Ailleurs

| Pièce | Où | Qté |
|---|---|---|
| Electrosmith Daisy Seed 3, 65 Mo, avec broches | Moog Audio ou Electrosmith (payé 118 $ US pour 3, soit ~39 $ chacune) | 2 |
| Écran OLED 0,96" I2C blanc SSD1306, 128 × 64, 4 broches **GND, VCC, SCL, SDA** (ordre de J1) | [Amazon.ca, IZOKEE, lot de 3](https://www.amazon.ca/dp/B076PDVFQD) (commandé) | 2 (+1 de rechange) |

## Encore à acheter

- 19 boutons par appareil pour axe plat de 6 mm, avec une jupe d'au moins 12 mm de diamètre intérieur pour cacher l'écrou M9.
- Capuchons des 6 boutons-poussoirs, à choisir après avoir mesuré leur tige ronde (Kinghelm KH-6X6X13H-TJ). On peut aussi s'en passer.
- 4 pieds caoutchouc de 10 mm par boîtier (logements de 10,4 mm × 1 mm sous le boîtier).

## Câblage des JST

- J2 (MIDI, 3 broches) : 1 pointe (Tip), 2 bague (Ring), 3 corps (Sleeve) du jack 3,5 mm, MIDI TRS type A.
- J3 (audio, 2 broches) : 1 signal (pointe), 2 masse (corps) du jack 6,35 mm.
- Les couleurs de fils varient d'un câble à l'autre : repérer la broche 1 sur le connecteur avant de souder.
