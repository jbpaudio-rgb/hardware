# Polycraft : carte de façade v1

Le Polycraft, c'est le Sinecraft avec un clavier de 37 mini touches. Cette carte reprend le circuit de la façade du Sinecraft (`sinecraft/box/cartes/facade`, v1.1), redessiné pour la façade du Polycraft. Elle ajoute 16 boutons de pas rétroéclairés et une prise pour les boutons OCT.

- 4 couches, 427 × 116,5 mm. Le contrôle des règles (DRC) ne trouve aucune erreur électrique ni aucune connexion manquante. Il reste 16 chevauchements prévus : les LED des pas, sous leurs interrupteurs. Elle couvre tout le dessus derrière le clavier, avec une encoche pour l'écran.
- Les cotes sont celles de la façade (`origine = coin arrière gauche du dessus de 435 × 220 mm`).

## Disposition
| Élément | Position |
|---|---|
| Écran (vitre 143,4 × 91,5 mm) | centré, de y = 8 à 99,5 ; la carte a une encoche autour, avec 2 mm de jeu sur les côtés et 1 mm en dessous |
| Encodeurs 1-4 / 5-8 | colonnes x = 74, 104, 331, 361 ; rangées y = 34,7 et 72,7 |
| Volume / joystick | x = 395 ; volume en haut (y = 34,7), joystick Alps RKJXV1224005 en dessous (y = 72,7) |
| Parties 1-4 | grille 2 × 2 à gauche (x = 20,5 et 39,5 ; y = 40 et 66), LED au-dessus |
| Pages ENGINE, VOICE, +, FILTER, ENV | colonne à gauche de l'écran (x = 133,3), LED du côté extérieur |
| Pages MOD, SEQ, FX, MIXER | colonne à droite de l'écran (x = 301,7), LED du côté extérieur |
| 16 pas | rangée y = 111,5, par groupes de 4 ; LED sous chaque interrupteur |

## Circuit (comme le Sinecraft, sauf indication)
- **RP2040**, en USB-MIDI vers le Pi par le JST-SH interne J2 (ou par l'USB-C J1 pour tester). Mêmes pièces d'alimentation et même circuit de mise en marche (D3, Q1, J5) que la v1.1.
- **8 encodeurs** et le **joystick** :
  - encodeurs 2 à 8 sur GPIO2 à GPIO15, comme sur le Sinecraft ;
  - **encodeur 1 sur GPIO23 / GPIO24**, et non GPIO0 / GPIO1 comme sur le Sinecraft. Les 16 lignes ne passaient pas toutes du côté gauche du RP2040, et GPIO0 / GPIO1 restent libres. Le firmware doit en tenir compte ;
  - joystick : X sur GPIO27, Y sur GPIO28 ;
  - mise en marche (PWR_KEY) sur GPIO16.
- **40 interrupteurs** (au lieu de 24) par **5 × 74HC165** (au lieu de 3) sur GPIO18 (CLK), GPIO19 (LD) et GPIO20 (QH). Ordre de lecture, du premier au dernier registre :
  1. U9 : MOD, SEQ, FX, MIXER, poussoirs 3, 4, 7, 8
  2. U10 : pas 9 à 16
  3. U11 : pas 1 à 8
  4. U8 : ENGINE, VOICE, +, FILTER, ENV, poussoirs 1, 2, 5
  5. U12 : parties 1 à 4, poussoir 6, bouton du joystick, OCT −, OCT +

  Dans chaque registre, les entrées vont de A à H dans cet ordre.
- **125 LED WS2812B-2020** (au lieu de 110) sur GPIO22, avec le même convertisseur 3,3 V → 5 V. Ordre de la chaîne :
  - anneaux 4, 3, 7, 8 ;
  - pages MOD → MIXER ;
  - pas 16 → 1 ;
  - pages ENV → ENGINE ;
  - anneaux 2, 1, 5, 6 ;
  - parties 2, 1, 3, 4.

  Dans chaque anneau, les 12 LED partent de 15° et tournent dans le sens horaire, vues de dessus.
- **Volume** sur GPIO26 (ADC0).
- **J6 (JST-PH 3 broches)** pour les boutons OCT − / +, posés à gauche du clavier : 1 = OCT −, 2 = masse, 3 = OCT +.

## À vérifier avant de commander
- **La LED sous chaque bouton de pas.** Elle est posée côté composants, 4,7 mm au sud du centre de l'interrupteur Kailh Choc v1, sous la fenêtre de lumière du boîtier (à l'opposé de ses broches). Vérifie sur la fiche technique du Choc v1 que la fenêtre et le logement de la LED sont bien à cet endroit, et que la LED 2020 (0,84 mm de haut) y entre. Sinon, il faudra une LED montée à l'envers (SK6812MINI-E) dans une découpe de la carte. Les capuchons des pas doivent être translucides.
- **L'encoche de l'écran.** Elle suit la vitre (143,4 × 91,5 mm) avec 2 mm de jeu sur les côtés et seulement 1 mm en dessous, pour laisser passer les pistes sous l'écran. Le boîtier métallique du Touch Display 2 doit être plus petit que la vitre : à vérifier avec l'écran en main.
- **Le firmware de la façade** (`sinecraft/box/facade-fw`) doit passer à 5 registres (40 boutons) et à 125 LED, et connaître la nouvelle disposition.
- **La luminosité.** 125 LED en blanc à pleine puissance demandent plus de 4 A. Le firmware doit limiter la luminosité, comme sur le Sinecraft.
- Comme pour le Sinecraft : l'empreinte EC11E des encodeurs (Bourns PEC11R), celle du joystick, et la rotation des pièces dans l'aperçu de JLCPCB.

## Fichiers
- `polycraft-facade.kicad_pro / .kicad_sch / .kicad_pcb` : le projet KiCad.
- `polycraft-facade-schema.pdf`, `polycraft-facade-preview.png`.
- `polycraft-facade-gerbers-jlcpcb.zip`, `jlcpcb-bom.csv`, `jlcpcb-cpl.csv` : assemblage complet chez JLCPCB, pièces traversantes comprises.
- `generateur/` : les scripts qui produisent la carte. `design.py` décrit les pièces, leurs positions et les connexions.
- `../footprints/` : les empreintes du RP2040, de la LED 2020 et du joystick.
