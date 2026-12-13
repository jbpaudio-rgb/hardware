# Little Moon : simulation SPICE de la carte principale (6 déc. 2026)

## Méthode
- Le schéma (netlist.json) est converti automatiquement en circuit ngspice : toute la partie analogique de la carte principale, telle qu'elle est câblée sur le PCB (≈ 560 composants).
- Modèles réels : TL072/TL074/TL062/TL064 (Texas Instruments), LM13700, NE5532, BC847B, J112, 1N4148, BAT54 ; CD4066 en interrupteurs commandés, CD4013 en bascule numérique.
- Le RP2040 et les DAC sont remplacés par des sources de tension (notes, gate), les alimentations par ±12 V parfaits.
- Vérification croisée de la remise à zéro du VCO avec un modèle d'ampli op « comportemental » (gain 200 000, 3 MHz, 13 V/µs) : même conclusion.

## Problèmes trouvés et corrigés (rev 0.9)
| # | Problème | Effet | Correction |
|---|---|---|---|
| 1 | Remise à zéro des VCO : le comparateur bascule trop lentement quand la rampe monte doucement ; le JFET s'arrête à mi-conduction et la boucle se stabilise | La rampe reste collée à +10 V : **aucun son** | 10k entre la rampe et le comparateur, 100p de réaction positive, 330p vers la masse (×3) |
| 2 | Le JFET vidait le condensateur à travers l'ajustable HF (jusqu'à 1 kΩ) | Rampe qui repart de ~3 V au lieu de 0 : forme et accord faux | JFET branché directement sur le condensateur (×3) |
| 3 | Échelle de hauteur : 0 V sur le DAC = 670 Hz | Les notes graves étaient impossibles (le DAC ne descend pas sous 0 V) | Échelle RANGE décalée de −4 V : 0 V = 13 Hz, 1,6 V = 263 Hz (do 4) en 8' |
| 4 | Ajustable du sinus (1 kΩ entre +12 V et −12 V) | 24 mA et 0,29 W chacun, au-delà de sa puissance ; sortie sinus inutilisée | Circuit du sinus non monté (21 pièces) |
| 5 | L'entrée du VCA polarisait la sortie du VCF à +2,8 V | Gros « toc » à chaque note (≈ 1,2 V sur LINE OUT) | Sortie du VCF en basse impédance : R227 = 1k, C59 = 22 µF |
| 6 | Échelle du VCF déséquilibrée (220k d'un seul côté) | Offset DC jusqu'à 1,2 V qui varie avec le CUTOFF | 220k ajoutée de l'autre côté (R387) |

## Résultats après correction (circuit rev 0.9)
- VCO : rampe linéaire 0 → 5 V, moyenne 2,5 V. DAC 0,8 / 1,6 / 2,4 / 3,2 V → 58,8 / 263 / 1172 / 5141 Hz : ≈ 2,11 par volt avant réglage (ramené à 2,00 avec l'ajustable V/OCT), perte en aigu ≈ 3 % à 5 kHz (réglable avec l'ajustable HF).
- VCF : passe-bas 24 dB/oct (−12 dB entre 1 et 4 kHz quand le CUTOFF est bas), auto-oscillation à fond d'EMPHASIS.
- Enveloppes : les deux ADSR suivent le gate (attaque, décroissance vers le maintien, relâchement).
- VCA : avec l'ajustable d'offset (RV27) vers 0,27, le « toc » sans signal tombe sous 0,04 V.
- LINE OUT : ≈ 5 V crête à crête avec un VCO à mi-niveau, ≈ 10 V crête à crête au maximum (niveau ligne fort ; VOLUME pour ajuster).
- Mixer : saturation douce symétrique, pas de DC.

## Consommation
≈ 130 mA (+12 V) et 125 mA (−12 V) typiques après correction, soit ≈ 0,9 A sous 5 V : il faut un port USB-C de 1,5 A ou plus.

## Limites de la simulation
- Les modèles ne reproduisent pas les écarts entre pièces (appariement des transistors, offsets) : les ajustables restent nécessaires.
- Le bruit blanc, la partie numérique (RP2040, MIDI, USB) et l'alimentation à découpage ne sont pas simulés.
- Ce n'est pas un montage réel : le premier prototype reste la vraie vérification.

Scripts : `cartes/outils/simulation/` (gen_spice.py, runtran.py, tfinal.py).
