# Polymoon

Voie de synthé analogique minimale : **VCO · ADSR · VCA** sur une seule petite carte 2 couches en CMS (assemblage JLCPCB).

> ⚠️ **Statut : schéma, pas encore prototypé.** Les parties VCO et cœur de l'ADSR viennent de circuits open source déjà construits. Les réseaux de commande simplifiés et le pilotage du VCA n'ont pas été testés. Commander 5 cartes et en tester une avant d'aller plus loin.

## Vue d'ensemble

- **Chaîne du signal :** jack 1V/oct + pot TUNE → **VCO AS3340** (dent de scie) → **VCA LM13700** → sortie. Le jack GATE déclenche l'**ADSR AS3310**, dont l'enveloppe (0 à 5 V) pilote le VCA.
- **Interface :** 3 jacks (1V/oct, GATE, OUT) · 5 potentiomètres (TUNE, A, D, S, R) · 2 trimmers de calibration.
- **Alimentation :** ±12 V (embase Eurorack 2×5). Un 79L05 fournit le −5 V du VCO et des potentiomètres A/D/R. Environ 25 mA par rail.
- **Taille :** environ 35 × 30 mm pour l'électronique seule, environ 60 × 40 mm avec pots et jacks à bord.
- **Coût :** environ 25 à 35 $ de pièces par voie, plus la carte.

## Contenu du dépôt

| Dossier | Contenu |
|---|---|
| `schematics/` | Brochage annoté de chaque circuit intégré (SVG + PNG) |
| `bom/polymoon-bom.csv` | Liste des pièces |
| `tools/generate_schematics.py` | Script (schemdraw) qui régénère les schémas (à lancer depuis `polymoon/`) |

## 1 — Alimentation

- +12 V embase → **D1 SS14** (anode côté embase) → rail +12 V. C14 10 µF + C15 100 nF vers GND.
- −12 V embase → **D2 SS14** (cathode côté embase) → rail −12 V. C16 10 µF + C17 100 nF vers GND.
- **U5 79L05** (SOT-89) : entrée sur −12 V, sortie = rail −5 V. C18 100 nF + C19 1 µF vers GND.

## 2 — VCO (U1 AS3340)

Le 3340 tourne en **+12 V / −5 V** : VEE est reliée directement au −5 V. Seule la dent de scie est utilisée (0 à environ 8 V), centrée sur 0 V par C3 et R7.

![VCO](schematics/1_VCO.png)

| Broche | Fonction | Connexion |
|---|---|---|
| 1 | Scale 1 | R3 24k → trimmer RV1 10k (ÉCHELLE, en résistance variable) → −5 V |
| 2 | Scale 2 | R4 5k6 → −5 V |
| 3 | VEE | −5 V |
| 4 | Pulse | non connectée |
| 5 | PWM | R5 10k → GND |
| 6 | Hard sync | non connectée |
| 7 | HF track | RV2 10k : une extrémité à GND, curseur → R6 560k → broche 15 |
| 8 | Saw | C3 10 µF → nœud SAW ; nœud SAW → R7 10k → GND |
| 9 | Soft sync | C2 1 nF → GND |
| 10 | Triangle | non connectée |
| 11 | Cap | **C1 1 nF C0G ou polystyrène** → GND |
| 12 | GND | GND |
| 13 | Lin FM | R13 1M5 → +12 V ; R14 470 Ω en série avec C6 10 nF → GND |
| 14 | Scale | R12 1k8 (1 %) → GND |
| 15 | Freq CV | R8 360k → +12 V ; R9 470 Ω + C5 10 nF → GND ; R10 100k ← jack 1V/oct ; R11 100k ← curseur pot TUNE 100k (+12 V / GND) |
| 16 | VCC | +12 V, C4 100 nF → GND |

## 3 — ADSR (U2 AS3310)

Les entrées de temps (A, D, R) attendent **0 à −240 mV** (60 mV par décade). Chaque pot est branché entre GND et −5 V, et son curseur passe par un diviseur 20k / 1k (0 à −238 mV). Avec Rx = 30k et Cx = 47 nF, la constante de temps va d'environ **1,4 ms** (pot côté GND) à environ **13 s** (pot côté −5 V). Le sustain attend 0 à +5 V.

![ADSR](schematics/2_ADSR.png)

| Broche | Fonction | Connexion |
|---|---|---|
| 1 | Cap | **C7 47 nF film ou C0G** → GND |
| 2 | Env out | nœud ENV (0 à 5 V) → VCA ; R15 30k → broche 10 |
| 3 | Vp | non connectée |
| 4 | Gate | nœud GATE : jack → R16 1k → nœud ; R17 100k → GND |
| 5 | Trig | C8 2,7 nF ← nœud GATE |
| 6 | VEE | R18 470 Ω → −12 V |
| 7 | Power GND | GND |
| 8 | Ccomp | C9 10 nF → GND |
| 9 | Sustain CV | curseur pot S 10k (bas GND, haut ← R25 15k ← +12 V ≈ 4,8 V) |
| 10 | I in | R15 30k → broche 2 |
| 11 | VCC | +12 V, C10 100 nF → GND |
| 12 | Decay CV | R23 1k → GND ; R24 20k ← curseur pot D 10k (GND / −5 V) |
| 13 | Release CV | R21 1k → GND ; R22 20k ← curseur pot R 10k (GND / −5 V) |
| 14 | GND | GND |
| 15 | Attack CV | R19 1k → GND ; R20 20k ← curseur pot A 10k (GND / −5 V) |
| 16 | Atk out | non connectée |

## 4 — VCA (U3 LM13700 + U4 TL072 + Q1)

**Entrée audio :** nœud SAW (≈ ±4 V) → diviseur R26 100k / R27 470 Ω → ≈ ±19 mV sur l'entrée de l'OTA. Sans diodes de linéarisation (légère saturation douce).

**Commande :** U4A + Q1 (PNP MMBT3906) forment une source de courant, I_ABC = V_ENV / 10k (0 à 0,5 mA). Courant nul quand l'enveloppe est à 0 V : pas de fuite de son entre les notes.

![VCA](schematics/3_VCA.png)

| LM13700 broche | Fonction | Connexion |
|---|---|---|
| 1 | I_ABC A | collecteur de Q1 |
| 2 | Diode bias A | non connectée |
| 3 | +In A | R26 100k ← nœud SAW ; R27 470 Ω → GND |
| 4 | −In A | R28 470 Ω → GND |
| 5 | Out A | R29 22k → GND ; → U4B broche 5 (+) |
| 6 | V− | −12 V, C11 100 nF → GND |
| 7, 8 | Buffer A | non connectées |
| 9, 10, 12, 15, 16 | Côté B | non connectées |
| 13, 14 | Entrées B | GND |
| 11 | V+ | +12 V, C12 100 nF → GND |

**U4 TL072** (SOIC-8) : broche 8 → +12 V, broche 4 → −12 V, C13 100 nF.

- **U4A, tension → courant :** ENV → R30 10k → broche 2 (−) ; broche 3 (+) → GND ; broche 1 → R31 1k → base Q1 ; émetteur Q1 → broche 2 ; collecteur Q1 → LM13700 broche 1.
- **U4B, tampon de sortie :** broche 5 (+) ← LM13700 broche 5 ; broches 6 et 7 reliées ; broche 7 → R32 1k → jack OUT.
- **Niveau de sortie :** ≈ ±3,8 V au maximum de l'enveloppe. Pour une entrée ligne, ajouter un diviseur ou baisser R29.

## 5 — Conseils PCB

- CMS en dessous, pots et jacks au-dessus. Plan de masse continu sur la couche du dessous.
- Garder C1, R12 et le nœud de la broche 15 du VCO tout près de U1, loin des pistes de gate et d'alimentation.
- L'AS3340 et l'AS3310 ne sont en général pas au catalogue d'assemblage JLCPCB : les souder à la main ou les fournir en pièces consignées.

## 6 — Calibration

1. **Échelle 1V/oct (RV1) :** envoyer 1 V puis 3 V sur 1V/oct, ajuster RV1 pour obtenir exactement 2 octaves d'écart. Réaccorder avec TUNE, recommencer.
2. **Hautes fréquences (RV2) :** comparer deux notes aiguës à une octave d'écart, ajuster RV2 pour garder l'octave du haut juste.
3. **ADSR :** aucun réglage. Si un pot tourne « à l'envers », inverser ses deux extrémités.

Laisser chauffer le VCO 10 minutes avant de calibrer.

## Prochaines étapes

- [ ] Saisir le schéma dans KiCad
- [ ] Placement et routage du PCB
- [ ] Commande de 5 cartes chez JLCPCB
- [ ] Prototype et validation du VCA

## Crédits

- Partie VCO : circuit d'application de la fiche technique 3340, tel qu'adapté en +12 / −5 V dans le VCO1 de S. Jazura ([diysynth/EURORACK-MODULES](https://github.com/diysynth/EURORACK-MODULES)).
- Cœur de l'ADSR : [DIYSynthMNL/Eurorack-3310-ADSR](https://github.com/DIYSynthMNL/Eurorack-3310-ADSR) (licence MIT).
- Fiches techniques : Alfa Rpar AS3340 et AS3310.
