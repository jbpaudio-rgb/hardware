# PolyProto v2 : firmware avec le bootloader de la Daisy

Version de travail. Elle part exactement de la v1 (`../firmware/`, figée, branche GitHub `polyproto-v1`)
et sert à ajouter des fonctions sans la limite de 128 Ko.

**Matériel : rien ne change.** Même Seed, mêmes cartes, même boîtier, même câble USB-C.

## Ce qui change par rapport à la v1

| | v1 | v2 |
|---|---|---|
| Où vit le programme | flash interne, 128 Ko | flash QSPI de 8 Mo, exécuté en SRAM, 480 Ko |
| Place utilisée | ~130,9 Ko sur 128 Ko (plein) | ~145 Ko sur 480 Ko, + 192 Ko de SDRAM (GRANULAR) |
| Voix | 4 | **6** (unison : 6 voix désaccordées) |
| Bouton NOISE | bruit blanc | **NOISE/OTHERS** : 8 sources (voir plus bas) |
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

La page du dernier bouton touché reste affichée (plus de délai) ; **BACK** la ferme et ramène toujours à l'écran des presets.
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

## Page NOISE/OTHERS (bouton NOISE)

Le bouton NOISE ouvre une page à 8 sources. **Haut / bas** : la source. **Gauche / droite** : le réglage.
Le bouton NOISE règle toujours le réglage affiché, et le premier réglage de chaque source est **AMOUNT**.
Dès que la page se ferme, le bouton revient à l'AMOUNT de la source affichée. Changer de réglage
demande au bouton de rejoindre la valeur avant de la modifier (flèche dans l’en-tête, « 64% > » : tourne à droite), comme au chargement d'un preset.

Chaque source a son AMOUNT : elles peuvent toutes jouer en même temps. En bas de la page,
les 8 carrés se remplissent en tramé selon l'AMOUNT de chaque source (vide à 0 %, plein à 100 %), et le cadre épais montre celle qui est affichée.

| Source | Réglages (gauche / droite) | Ce que ça fait |
|---|---|---|
| NOISE | AMOUNT, COLOR : WHITE, PINK, BROWN, DIGITAL | bruit avant le filtre ; DIGITAL = registre à décalage court façon console 8 bits |
| SUB OSC | AMOUNT, OCTAVE : -1 ou -2, WAVE : SQUARE, SINE, SAW | sous-oscillateur sous l'oscillateur A |
| RING MOD | AMOUNT, SOURCE : OSC A, OSC B, MIX, RATIO | multiplié par un sinus accordé sur la note (x0.5 à x7) |
| FM | AMOUNT, RATIO | un sinus module les deux oscillateurs (FM exponentielle, comme un analogique) |
| FOLD | AMOUNT, SYMMETRY | repliement d'onde façon West Coast |
| BITCRUSH | AMOUNT, BITS : 1 à 12, RATE | moins de bits, moins d'échantillons, par voix |
| FEEDBACK | AMOUNT, TONE | la sortie du filtre revient à son entrée, filtrée par TONE : grogne et sature |
| GRANULAR | AMOUNT, SIZE : 10 à 60 ms, DENSITY | chaque voix s'enregistre, 2 têtes rejouent des grains (normal, octave dessous, octave dessus) |

LFO : la destination NOISE s'appelle maintenant **SOURCE** et module l'AMOUNT de la source affichée.
MIDI : CC 25 = AMOUNT de la source affichée, **CC 53** = source, **CC 54 et 55** = 2e et 3e réglages.
Les presets enregistrés avant cette version sont remplacés par les presets d'usine (nouveau format).

## Easter egg : PONG

Sur l'écran des presets, maintenir **BACK 1,5 seconde** lance PONG contre la machine.
Le bouton **CUTOFF** déplace ta palette (à gauche) et règle toujours le filtre, donc le son change pendant que tu joues.
Pendant le jeu, le clavier MIDI ne joue plus directement : il choisit les notes. Chaque coup de palette
(le tien ou celui de la machine) envoie un gate de 140 ms au preset en cours, sur **les notes tenues**
(en accord si plusieurs), ou sur **la dernière note jouée** si plus rien n'est tenu (do grave par défaut). **OK** remet le score à zéro, **BACK** ressort.

## Presets d'usine (v2)

1 MONO BASS, 2 ACID BASS, 3 SUB BASS, 4 PUNCH BASS, 5 UNI LEAD, 6 SAW LEAD, 7 BRASS, 8 FUZZ LEAD,
9 PAD, 10 STRINGS, 11 SOFT SWEEP, 12 OLD STRINGS, 13 SOFT KEYS, 14 PLUCK, 15 RANDOMIZER, 16 INIT.
La plupart utilisent les réglages de caractère : ACID BASS (DIODE, HOT, PUNCH, LEGATO), PAD et OLD STRINGS
(AGE OLD, TAPE, SLOW), SOFT KEYS (LO-FI, vélocité FULL), FUZZ LEAD et RANDOMIZER (FUZZ), etc.
Sources : SUB BASS (SUB OSC sinus), PUNCH BASS (FEEDBACK), PAD (bruit PINK), STRINGS (GRANULAR),
SOFT KEYS (FM x2, façon piano électrique), RANDOMIZER (BITCRUSH).

## Idées pour cette version

- Indicateur de charge du processeur.
- Fonctions qui ne rentraient pas dans 128 Ko.
