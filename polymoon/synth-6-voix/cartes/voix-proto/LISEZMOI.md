# Polycraft v2 : carte voix prototype (1 voix analogique)

Une voix complète du Polycraft v2 sur une seule carte, pour valider le circuit avant de dessiner la carte voix v2 (2 voix par carte). Voir le plan général dans [../../ANALOGIQUE.md](../../ANALOGIQUE.md).

```
PITCH ─► VCO AS3340 ─┬ SAW ──┐
                     ├ TRI ──┼─► mélangeur SSI2164 ─► filtre KHN SSI2164 (LP/BP) ─► VCA ─► OUT
                     └ PULSE ┘        │ cellule 4 : ENV AMT              ▲                ▲
GATE ─► AS3310 ENV MOD ───────────────┘──► cutoff                        │                │
GATE ─► AS3310 ENV ──────────────────────────────────────────────────────┘ (avec VEL) ────┘
```

## Les blocs

| Bloc | Puces | D'où vient le circuit |
|---|---|---|
| VCO | U1 AS3340, en +12 V / −5 V | [Polymoon](../../../polymoon/README.md) (fiche technique 3340, VCO1 de S. Jazura) |
| Mélangeur | U2 SSI2164 (SAW, TRI, PULSE, ENV AMT), U9 TL074 | nouveau, échelles reprises de la carte voix v1 |
| Filtre et VCA | U5 TL074, U6 SSI2164, U7 DG419 | carte voix v1, identique |
| Échelles | U10 TL074 : ENV AMT, CUTOFF, VCA + vélocité, RESONANCE | carte voix v1 + ajouts |
| Sortie | U8 TL074 (convertisseur courant-tension) | carte voix v1 |
| Enveloppes | U3 AS3310 (ENV MOD), U4 AS3310 (ENV) | cœur de l'ADSR [DIYSynthMNL](https://github.com/DIYSynthMNL/Eurorack-3310-ADSR) (MIT) |
| Alimentation | U11 78L05 (+5 V local), U12 79L05 (−5 V du VCO), D1/D2 SS14 | |

Points clés :
- **Mélange :** les trois formes d'onde passent par des condensateurs de liaison, puis dans les cellules 1 à 3 de U2, avec des résistances choisies pour donner le même niveau (environ ±40 µA chacune). U9A les additionne.
- **ENV MOD :** la sortie de U3 entre dans la cellule 4 de U2. Le courant de sortie de cette cellule va directement dans le sommateur du cutoff (nœud CS). ENV AMT règle donc l'effet de l'enveloppe sur le filtre.
- **VCA :** la sortie de U4 (0 à 5 V) et la vélocité VEL s'additionnent dans l'échelle du VCA. Avec ENV = 5 V et VEL = 5 V, le gain vaut 0 dB. Avec VEL = 0 V, il descend à −20 dB. Avec ENV = 0 V, la voix est coupée.
- **Temps des enveloppes :** les AS3310 attendent 0 à −240 mV sur A, D et R. Un réseau passif (18,7k depuis l'entrée, 18,7k depuis −5 V, 1k vers la masse) transforme 0 à 5 V en −241 à 0 mV. **5 V = rapide (≈ 1,4 ms), 0 V = lent (≈ 13 s).** Le firmware devra inverser le sens.
- **Accordage automatique :** la sortie pulse du VCO sort sur TUNE (broche 15 de J1), ramenée à 0 à 3 V pour le Teensy.

## Nappe J1 (IDC 2×20) : toutes les tensions en 0 à 5 V

| Broche | Signal | Défaut sans nappe | Broche | Signal | Défaut sans nappe |
|---|---|---|---|---|---|
| 1, 2 | +12 V | | 19 | MSAW (niveau SAW) | 5 V |
| 3, 4, 7, 8, 10, 12, 20, 33–40 | GND | | 24 | MTRI (niveau TRI) | 0 V |
| 5, 6 | −12 V | | 21 | MPUL (niveau PULSE) | 0 V |
| 9 | PITCH (1 V/oct) | 0 V | 22 | PWM (0 à 5 V = 0 à 100 %) | 2,5 V |
| 11 | GATE (logique, 5 V conseillé) | bas | 23 | EAMT (ENV AMT) | 2,5 V |
| 13 | CUT | 2,5 V | 25–28 | AA, AD, AS, AR (ENV) | 5 V, 2,5 V, 2,5 V, 2,5 V |
| 14 | VEL | 5 V | 29–32 | FA, FD, FS, FR (ENV MOD) | 5 V, 2,5 V, 2,5 V, 2,5 V |
| 15 | TUNE (sortie, 0 à 3 V) | | 16 | OUT (sortie audio) | |
| 17 | RES (5 V − résonance) | 5 V | 18 | LPBP (logique : 0 = LP) | LP |

Les valeurs par défaut viennent de résistances de 10k vers +5 V ou la masse. Un DAC8568 les impose sans difficulté.

## Essai sur le banc, sans carte principale

La carte n'a pas de jacks : c'est une voix de synthé polyphonique, tout passe par la nappe J1.

1. Alimenter par **J2** (embase Eurorack 2×5, ±12 V). Ne pas brancher J2 et la nappe en même temps.
2. Amener une tension 1 V/oct sur **PITCH** (broche 9 de J1) et une porte (gate) de 5 V sur **GATE** (broche 11).
3. Écouter **OUT** (broche 16, masse sur la broche 12) : une dent de scie filtrée, enveloppe rapide.
4. Calibrer le VCO comme pour Polymoon : **RV1** pour l'échelle 1 V/oct, **RV2** pour les aigus, **RV3** pour l'accord de base.

Pour essayer les autres réglages, il suffit d'amener une tension de 0 à 5 V sur la broche voulue de J1 (un potentiomètre entre +5 V et la masse, par exemple). Une petite carte d'essai qui reçoit la nappe 2×20 et sort PITCH, GATE et OUT sur des jacks rend ça plus confortable.

## Carte

- 132 × 97 mm, 4 couches : In1 = GND, In2 = +12 V.
- 4 trous M3.
- Entièrement routée par Freerouting 1.9 avec les scripts de `generateur/` (repris de la carte voix v1). Freerouting est lancé avec `-mt 0` (sans optimisation, qui ne se termine pas ici).
- DRC de KiCad : aucune connexion manquante, aucune erreur électrique. Restent 5 liaisons thermiques au plan incomplètes (une seule branche), comme sur la v1, et des avertissements de sérigraphie.

## À vérifier avant de commander

1. **AS3340 et AS3310** : pas au catalogue d'assemblage JLCPCB. À souder à la main (SOIC-16), ou à envoyer chez JLCPCB comme pièces consignées. Voir `pieces-a-souder.csv`.
2. **SSI2164** : même remarque que pour la carte voix v1 (stock JLCPCB, brochage).
3. **Régulateurs SOT-89** : vérifier le brochage du modèle choisi. Ici, 78L05 : 1 = sortie, 2 = masse, 3 = entrée. 79L05 : 1 = masse, 2 = entrée, 3 = sortie.
4. **Numéros LCSC marqués « ? »** dans `jlcpcb-bom.csv` : à confirmer dans le compte JLCPCB.
5. **Condensateurs de timing** : C0G obligatoires pour le 1 nF du VCO et les 47 nF des enveloppes.
6. Ouvrir le projet dans KiCad, appuyer sur **B** pour remplir les zones, puis lancer le DRC.

## Ce que ce prototype doit valider

- Le son du VCA exponentiel piloté par une enveloppe linéaire.
- La plage utile de l'ENV AMT et de la vélocité.
- Les plages de temps des enveloppes avec le réseau passif.
- La justesse du VCO et la mesure TUNE pour l'accordage automatique.

## Fichiers

- `polycraft-voix-proto.kicad_pro`, `.kicad_sch`, `.kicad_pcb` : le projet KiCad.
- `polycraft-voix-proto-schema.pdf` : le schéma en PDF.
- `polycraft-voix-proto-preview.png` : un aperçu du routage.
- `polycraft-voix-proto-gerbers-jlcpcb.zip` : les Gerbers et les fichiers de perçage.
- `jlcpcb-bom.csv`, `jlcpcb-cpl.csv` : la liste des pièces et le placement pour l'assemblage JLCPCB.
- `pieces-a-souder.csv` : les pièces à souder à la main.
- `generateur/` : les scripts Python qui produisent la carte. `design.py` décrit les pièces et les signaux.
