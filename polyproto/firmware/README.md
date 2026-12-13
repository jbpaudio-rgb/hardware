> **Version 1, figée** (tag git `polyproto-firmware-v1`) : c'est elle qu'on flashe pour le premier test sur la carte.
> La suite se passe dans [`../firmware-v2/`](../firmware-v2/README.md), avec le bootloader de la Daisy.

# PolyProto — synthé poly 4 voix sur Daisy Seed

Virtual analog 4 voix, volontairement simple : 2 oscillateurs, chacun en mode HARD
(SuperSaw 5 dents → Saw → Pulse/PWM) ou SOFT (Square → Triangle → Sine), bruit,
4 filtres au choix (ladder Moog 24 dB, SEM 12 dB, MS-20 12 dB, diode 303 18 dB, tous saturés et suréchantillonnés ×2) + passe-haut,
enveloppe A/D/S à courbes RC (release = decay) avec VCA adouci, glide, légère dérive d'accord
et de cutoff entre les voix, 2 LFO à 10 destinations,
modes Poly / Unison / Mono, 16 presets nommés, MIDI TRS 3,5 mm + USB.

Le moteur (`engine.h`) est le même que celui du simulateur web (`../simulateur/`).

## Compiler et flasher

```
git submodule add https://github.com/electro-smith/libDaisy
cd libDaisy && make && cd ..
make
```

Pour flasher : menu > UPDATE > OK, puis `make program-dfu`. La première fois (ou si le firmware ne démarre plus) : maintenir BOOT sur la Seed, appuyer sur RESET, relâcher BOOT.
On peut aussi envoyer `build/PolyProto.bin` avec le Daisy Web Programmer.

Le firmware occupe ~124 ko sur les 128 ko de flash interne.

## Câblage

| Élément | Daisy Seed |
|---|---|
| CD74HC4067 S0, S1, S2, S3 | D1, D2, D3, D4 |
| CD74HC4067 SIG | A0 (D15) |
| CD74HC4067 EN | AGND |
| CD74HC4067 VCC / GND | 3V3 A / AGND |
| Pot CUTOFF (curseur) | A1 (D16) |
| Pot RESO (curseur) | A2 (D17) |
| Pot VOLUME (curseur) | A3 (D18) |
| OLED SSD1306 I2C SCL / SDA | D11 / D12 |
| OLED VCC / GND | 3V3 D / DGND |
| Bouton UP / DOWN / LEFT / RIGHT | D7 / D8 / D9 / D10 |
| Bouton OK / BACK | D5 / D6 |
| Sortie H11L1 (MIDI IN 3,5 mm) | D14 (USART1 RX) |
| Sortie audio | AUDIO OUT L (et R) |

- **Potentiomètres :** 19 × 10 kΩ linéaires, extrémités entre 3V3 A et AGND.
- **Boutons :** entre la broche et DGND (pull-up interne). Une croix 5 directions (4 flèches + appui central = OK) fait l'affaire, plus un bouton BACK séparé.
- **MIDI IN (jack 3,5 mm TRS, type A) :** bague (Ring) → 220 Ω → H11L1 broche 1 ; pointe (Tip) → H11L1 broche 2 ; corps (Sleeve) non relié côté entrée (blindage) ; 1N4148 en inverse entre les broches 1 et 2. H11L1 : broche 6 au 3V3, broche 5 à la masse, 100 nF entre 6 et 5, sortie broche 4 vers D14 avec une résistance de tirage de 470 Ω à 1 kΩ vers le 3V3. Un câble de type B (pointe et bague inversées) ne fait rien d'autre que ne pas marcher.
- **Audio :** sortie mono identique sur L et R. Mettre 10 µF en série vers le jack 6,35 mm.

### Ordre des potentiomètres sur le mux

| Canal | Paramètre | Canal | Paramètre |
|---:|---|---:|---|
| 0 | Wave A | 8 | Attack |
| 1 | Oct A | 9 | Decay |
| 2 | Wave B | 10 | Sustain |
| 3 | Tune B | 11 | Glide |
| 4 | Mix | 12 | LFO1 Rate |
| 5 | Noise | 13 | LFO1 Amount |
| 6 | Env Amt | 14 | LFO2 Rate |
| 7 | HPF | 15 | LFO2 Amount |

L'ordre suit la façade ; on pourra le changer au routage de la carte (tableau `kMuxMap` dans `main.cpp`).

## Utilisation

L'écran utilise la même police pixel 5 × 7 que la façade.

**Écran principal :** numéro du preset (`*` s'il est modifié), mode de jeu, nom du preset en grand,
4 barres qui suivent l'enveloppe de chaque voix, modes des oscillateurs et canal MIDI.

- GAUCHE / DROITE : preset précédent / suivant.
- HAUT / BAS : mode Poly → Unison → Mono (le nom s'affiche en bas à droite).
- OK : ouvre le menu.
- BACK : coupe toutes les notes.

**Pages des boutons :** dès qu'on tourne un bouton, sa page glisse depuis la droite avec le nom,
la valeur et un dessin qui suit le réglage. Elle reste 2 s (3 s après un appui sur une flèche) ; BACK la ferme tout de suite. Tant qu'une page est ouverte, les flèches ne changent jamais de preset : elles font ce qui est indiqué ci-dessous, ou rien.

- OSC (Wave, Oct, Tune, Mix, Noise) : les deux formes d'onde côte à côte, à la hauteur du mix, avec le bruit en points. L'oscillateur sélectionné a le contour épais ; sur cette page, GAUCHE / DROITE choisissent A ou B et HAUT / BAS le passent de HARD à SOFT.
- FILTER (Cutoff, Reso, Env, HPF) : le type de filtre et sa courbe ; en pointillé, l'ouverture maximale avec l'enveloppe. HAUT / BAS changent le type directement sur cette page.
- ENVELOPE : la forme de l'enveloppe, ou la courbe du glide.
- LFO : la vague qui défile à la vitesse du LFO, sa courbe et sa destination. Sur cette page, GAUCHE / DROITE changent la destination et HAUT / BAS la courbe.
- VOLUME : un vumètre en barres.

Après un changement de preset, les potentiomètres sont en **soft takeover** : la page affiche
`TURN >` ou `< TURN` jusqu'à ce que le bouton rejoigne la valeur du preset.

**Menu** (HAUT / BAS pour choisir, GAUCHE / DROITE pour changer)

- MODE : Poly / Unison / Mono.
- OSC A, OSC B : HARD ou SOFT.
- FILTER : LADDER (Moog, 24 dB, gras, le grave baisse avec la résonance, siffle tout en haut),
  SEM (Oberheim, 12 dB, OTA très propre, doux et ouvert, ne siffle pas), MS-20 (Korg, 12 dB, entrée poussée,
  diodes dures, hurle en résonance), DIODE (TB-303, 18 dB, rétroaction asymétrique, squelchy, le grave se creuse).
- LFO1 DEST, LFO2 DEST : Pitch, Pitch B, Wave A, Wave B, Mix, Noise, Cutoff, Reso, HPF, Amp.
- LFO1 WAVE, LFO2 WAVE : Tri, Sine, Saw Down, Saw Up, Square, S&H (valeur au hasard à chaque cycle). Le carré et le S&H sont adoucis sur 2 ms pour ne pas cliquer.
- MIDI CH : Omni ou 1 à 16.
- BEND : 1 à 12 demi-tons.
- SAVE : ouvre l'écran d'enregistrement.
- REVERT : recharge le preset tel qu'enregistré.
- UPDATE (OK) : met la Seed en mode mise à jour USB, sans ouvrir le boîtier ; lancer ensuite `make program-dfu`.
- BACK : retour (le canal MIDI et le bend sont mémorisés).

**Enregistrer un preset**

- GAUCHE / DROITE : déplacer le curseur (position 0 = numéro du slot, puis les 10 lettres du nom).
- HAUT / BAS : changer le slot ou la lettre (maintenir pour défiler).
- OK : enregistre. BACK : annule.

### Oscillateurs

| Wave | HARD | SOFT |
|---|---|---|
| 0 | SuperSaw (5 dents de scie, désaccord jusqu'à ±42 cents) | Square |
| milieu | Saw, puis fondu enchaîné vers la Pulse | Triangle |
| 1 | Pulse étroite | Sine |

### Profondeur des LFO (Amount au maximum)

Pitch et Pitch B : ±12 demi-tons. Cutoff : ±4 octaves. Wave, Mix, Noise, Reso, HPF : ±50 % de la course
du bouton. Amp : trémolo complet.

## MIDI

- Note On/Off, mod wheel (CC 1 → vibrato), pitch bend, Program Change (presets 1 à 16), CC 123 (all notes off).
- CC 20 à 38 : les 19 boutons, dans l'ordre Wave A, Wave B, Oct A, Tune B, Mix, Noise, Cutoff, Reso,
  Env Amt, HPF, Attack, Decay, Sustain, Glide, LFO1 Rate, LFO1 Amt, LFO2 Rate, LFO2 Amt, Volume.
- CC 39 à 46 : les réglages du menu, la plage 0-127 répartie sur les choix :
  - CC 39 MODE : 0-42 Poly, 43-85 Unison, 86-127 Mono
  - CC 40 OSC A et CC 41 OSC B : 0-63 HARD, 64-127 SOFT
  - CC 42 LFO1 DEST et CC 43 LFO2 DEST : 10 destinations, environ 13 valeurs chacune, dans l'ordre Pitch, Pitch B, Wave A, Wave B, Mix, Noise, Cutoff, Reso, HPF, Amp
  - CC 44 LFO1 WAVE et CC 45 LFO2 WAVE : 6 courbes, environ 21 valeurs chacune, dans l'ordre Tri, Sine, Saw Down, Saw Up, Square, S&H
  - CC 46 FILTER : 0-31 Ladder, 32-63 SEM, 64-95 MS-20, 96-127 Diode
- Le MIDI TRS et l'USB MIDI fonctionnent en même temps. La LED de la Seed clignote à la réception.

## Presets d'usine

1 MONO BASS, 2 ACID BASS, 3 SUB BASS, 4 USER 04, 5 UNI LEAD, 6 SAW LEAD, 7 BRASS, 8 USER 08,
9 PAD, 10 STRINGS, 11 SOFT SWEEP, 12 USER 12, 13 SOFT KEYS, 14 PLUCK, 15 RANDOMIZER, 16 INIT.
Filtres : ACID BASS et RANDOMIZER en DIODE, UNI LEAD et SAW LEAD en MS-20, STRINGS et PLUCK en SEM, les autres en LADDER.

Le format des presets a changé avec les modes HARD / SOFT, puis avec les courbes de LFO et les types de filtre : au premier démarrage de cette version,
la mémoire est réinitialisée aux presets d'usine.

## Mémoire

Le firmware occupe environ 130,5 Ko sur les 128 Ko (131 072 octets) de la flash interne de la Seed : il reste
environ 500 octets. Pour ajouter d'autres fonctions, il faudra passer au bootloader de la Daisy
(`APP_TYPE = BOOT_SRAM`), qui donne 480 Ko pour le programme ; la façon de flasher change un peu.
