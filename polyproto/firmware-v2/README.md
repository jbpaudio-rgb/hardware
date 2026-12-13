# PolyProto v2 : firmware avec le bootloader de la Daisy

Version de travail. Elle part exactement de la v1 (`../firmware/`, figée, branche GitHub `polyproto-v1`)
et sert à ajouter des fonctions sans la limite de 128 Ko.

**Matériel : rien ne change.** Même Seed, mêmes cartes, même boîtier, même câble USB-C.

## Ce qui change par rapport à la v1

| | v1 | v2 |
|---|---|---|
| Où vit le programme | flash interne, 128 Ko | flash QSPI de 8 Mo, exécuté en SRAM, 480 Ko |
| Place utilisée | ~130,9 Ko sur 128 Ko (plein) | ~140 Ko sur 480 Ko |
| Voix | 4 | **6** (unison : 6 voix désaccordées) |
| Optimisation | `-Os` (taille) + moteur en `-O2` | tout en `-O2` |
| Presets | début de la flash QSPI | fin de la flash QSPI (`0x7F0000`) |
| Menu UPDATE | redémarre dans le DFU de la puce | redémarre dans le bootloader de la Daisy, qui attend le flash |

## Installer (une seule fois)

1. Seed branchée en USB, maintenir **BOOT**, appuyer sur **RESET**, relâcher.
2. `make program-boot` : installe le bootloader de la Daisy dans la flash interne.

## Flasher

À chaque allumage, le bootloader attend environ 2 secondes (LED de la Seed qui pulse) :
lancer `make program-dfu` pendant ce temps, ou passer par MENU → UPDATE, qui le fait attendre sans limite.

```
make LIBDAISY_DIR=../../chemin/vers/libDaisy
make program-dfu
```

## Revenir à la v1

Maintenir BOOT, appuyer sur RESET, puis `make program-dfu` dans `../firmware/` : la v1 réécrit la flash
interne par-dessus le bootloader. Les presets de la v2 restent à la fin de la flash QSPI, sans gêner.

## Réglages de caractère (flèches sur les pages des boutons)

Les flèches ne changent jamais de preset quand une page est ouverte. Tout est enregistré dans les presets.

| Page | Gauche / droite | Haut / bas |
|---|---|---|
| OSC | oscillateur A ou B | HARD ↔ SOFT |
| FILTER | **DRIVE** : CLEAN, WARM (défaut), HOT | type : LADDER, SEM, MS-20, DIODE |
| ENVELOPE | **VELOCITY** : OFF (défaut), SOFT, FULL (volume et ouverture du filtre) | **CURVE** : VINTAGE (défaut), PUNCH, SLOW |
| GLIDE | — | **GLIDE MODE** : ALWAYS (défaut), LEGATO (glisse seulement si une autre touche est tenue) |
| LFO | destination | courbe |
| VOLUME | **OUTPUT** : CLEAN (défaut), TAPE (saturation poussée, grave gonflé, aigus arrondis), FUZZ (écrêtage dur avec octave au-dessus), LO-FI (12 kHz, 6 bits) ; TAPE, FUZZ et LO-FI sont ramenés au même volume perçu que CLEAN | **AGE** : NEW (presque parfait), USED (défaut), OLD (dérive x4, voix très écartées, chaque note tombe un peu à côté, pleurage lent) |

MIDI : CC 47 DRIVE, 48 CURVE, 49 VELOCITY, 50 AGE, 51 OUTPUT, 52 GLIDE MODE (0-127 réparti sur les choix).
Les réglages par défaut donnent exactement le son de la v1.

## Presets d'usine (v2)

1 MONO BASS, 2 ACID BASS, 3 SUB BASS, 4 PUNCH BASS, 5 UNI LEAD, 6 SAW LEAD, 7 BRASS, 8 FUZZ LEAD,
9 PAD, 10 STRINGS, 11 SOFT SWEEP, 12 OLD STRINGS, 13 SOFT KEYS, 14 PLUCK, 15 RANDOMIZER, 16 INIT.
La plupart utilisent les réglages de caractère : ACID BASS (DIODE, HOT, PUNCH, LEGATO), PAD et OLD STRINGS
(AGE OLD, TAPE, SLOW), SOFT KEYS (LO-FI, vélocité FULL), FUZZ LEAD et RANDOMIZER (FUZZ), etc.

## Idées pour cette version

- Indicateur de charge du processeur.
- Fonctions qui ne rentraient pas dans 128 Ko.
