# ocTavio LITTLE MOON — carte principale (rev 0.4, schéma)

Synthé mono analogique façon Minimoog, sans clavier, piloté en MIDI. Façade PCB noir à accents dorés (ENIG), boîtier imprimé 3D.

## rev 0.4 — FEEDBACK « BRASS »
Le drive simple de la rev 0.3 est remplacé par une boucle façon **Maestro Brass Master**, toujours avec le seul bouton FEEDBACK (qui dose le fuzz et le retour en même temps) :
1. **FEEDBACK** (B100k) prend la sortie du VCA, avant le fuzz.
2. **Fuzz** : moitié libre du TL074 du mixer, inverseur ×22, écrêtage asymétrique par 1N4148 (+0,6 V / −1,2 V).
3. **Octave au-dessus** : redresseur double alternance de précision (2 amplis op + 2 diodes) à la place de l'anneau de diodes et du transfo Xicon → tout est monté par JLCPCB.
4. **Formant cuivre** : passe-bande à contre-réaction multiple, 750 Hz, Q 1,8 (l'équivalent de BRASS 2).
5. **Somme** : formant ×2,2 + un peu d'octave brute ×0,24 → entrée 4 du mixer (47k).
Coût : 1 TL074 de plus, 6 diodes, ~20 résistances et condensateurs. Même comportement que le simulateur.

## rev 0.2
- **Basse consommation** : 7 TL074 → TL064 et 2 TL072 → TL062 (même brochage), seulement sur les étages de commande : les 2 enveloppes, la somme de CV et la référence expo du VCF, les convertisseurs LIN/EXP et le pilote de courant du VCA, les tampons des DAC. Restent en TL074 : le cœur et la mise en forme des 3 VCO, le mixer, le ladder et ses sorties, la sortie audio du VCA. Gain ≈ 40 mA par rail → environ **0,8 A sur le 5 V** (au lieu de ≈ 1,1 A).
- **Ampli du bruit blanc** : il manquait dans la rev 0.1 (le transistor et les résistances étaient là, pas l'ampli). Ajouté sur la 2e moitié du TL072 du gate.
- **Lecture du port USB-C** : CC1 et CC2 → 2 × 100k → ADC3 (GPIO29). Tension lue = Vcc/2 : < 0,31 V port par défaut (0,5 ou 0,9 A), 0,35–0,58 V port 1,5 A, > 0,65 V port 3 A. Le firmware fait clignoter la LED MIDI si le port est trop faible.

## Fichiers
- `octavio-little-moon.kicad_sch` : feuille racine (notes + 9 sous-feuilles). S'ouvre dans KiCad 7 et 8.
- Sous-feuilles : `vco1`, `vco2`, `vco3`, `mixer`, `vcf`, `contours`, `vca-out`, `mcu`, `power`.
- `octavio_moon.kicad_sym` : symboles (mêmes boîtes que le générateur Eurorack, liaisons par étiquettes globales).
- `octavio-little-moon-BOM.csv` : nomenclature (valeur, quantité, désignateurs, empreinte, pièce, commande de façade).
- `netlist.json` + `outils/genmoon.py` / `outils/gensch.py` : le générateur. `genmoon.py` lit directement les cartes du dépôt `eurorack` (VCO, VCF, ADSR, MIX, VCA, NOISETOOLS) : si un module change là-bas, on relance et la Little Moon suit.
- Vérifié : la netlist exportée par KiCad (kicad-cli) est identique à celle du générateur (442 nets, 669 composants).

## Ce qui vient des modules Eurorack (propriété « Origine » sur chaque composant)
| Bloc | Module | Changements |
|---|---|---|
| VCO 1, 2, 3 | VCO 921 rev 0.4 | sans FM, PWM, SYNC, sinus ni BLEND ; WIDTH fixe 50 % ; VCO 1 : FREQUENCY → trimmer TUNE interne ; VCO 2 et 3 : FREQUENCY = DETUNE ; VCO 3 sans RANGE (fixe 8', octave par MIDI CC) |
| Bruit | NOISE TOOLS (bruit blanc) | seulement la source de bruit |
| Mixer | MIX CP3 rev 0.3 | IN 4 = FEEDBACK « BRASS » (fuzz, octave, formant cuivre) ; MASTER GAIN fixe 47k ; sans −OUT |
| VCF | VCF rev 0.3 | fixe en LP 24 dB (bouton de mode retiré) ; FREQ CV = FCV du RP2040 ; EMPH CV retiré |
| Enveloppes | ADSR 911 rev 0.1 ×2 | en ADS : pot RELEASE retiré, inverseur DECAY (DPDT) = release égal au decay (ON) ou court, 1k5 (OFF) ; sans LED ni −OUT |
| VCA | VCA 902 rev 0.7 | RESPONSE fixe à mi-course ; CV 1 = enveloppe par 200k (10 V → 6 V, gain ×2) ; sans FIXED CONTROL VOLTAGE |

## Nouveaux blocs
- **RP2040** (flash W25Q16, quartz 12 MHz) : MIDI jack TRS type A (H11L1) et USB-C MIDI.
- **2 × MCP4822** → tampons TL074 ×2,5 : PITCH 1, 2, 3 en 1 V/oct (0–5,12 V = 5 octaves, 1,5 cent par pas) et FCV ±4 V (suivi de clavier, LFO, vélocité vers le filtre). Un DAC par VCO = autotune et octave du VCO 3 en logiciel.
- **Gate** : comparateur TL072 (3,3 V → ±11 V) vers les deux enveloppes.
- **Autotune** : sortie PULSE de chaque VCO → 100k + BAT54S → GPIO12–14 (le RP2040 mesure la fréquence).
- **Façade lue par le RP2040** : GLIDE, LFO RATE, MOD AMOUNT (ADC0–2), MOD TO (GPIO9), LED MIDI (GPIO11). LEARN (canal MIDI) à l'arrière (GPIO10).
- **Sorties** : VOLUME (A10k) → NJM4556A : LINE OUT 6,35 mono et PHONES 6,35 stéréo, condensateurs de liaison bipolaires.
- **Alimentation** : USB-C 5 V (polyfuse 1,5 A) → MT3608 +15 V + pompe de charge −15 V → L78M12 / L79M12 → ±12 V ; AMS1117 3,3 V + 3V3A filtré.

| GPIO | Rôle | GPIO | Rôle |
|---|---|---|---|
| 1 | MIDI RX (UART0) | 9 | MOD TO |
| 2, 3 | SPI0 SCK, MOSI → DAC | 10 | LEARN |
| 5, 6 | CS DAC 1, CS DAC 2 | 11 | LED MIDI |
| 7 | LDAC | 12, 13, 14 | AUTOTUNE VCO 1, 2, 3 |
| 8 | GATE | 26, 27, 28 | GLIDE, LFO RATE, MOD AMOUNT |
|  |  | 29 | courant annoncé par l'USB-C (CC) |

## Commandes de façade (21 boutons, 6 inverseurs, 1 LED)
RANGE 1, RANGE 2, DETUNE 2, DETUNE 3, GLIDE, LFO RATE, MOD AMOUNT · VCO 1, VCO 2, VCO 3 / NOISE, FEEDBACK, CUTOFF, EMPHASIS, CONTOUR · ATTACK, DECAY, SUSTAIN ×2, VOLUME · WAVE 1–3, OSC 3, MOD TO, DECAY · LED MIDI. La colonne « Facade » de la BOM donne le composant de chaque commande.

## À vérifier avant le PCB
- **Consommation** : ≈ 105 mA par rail après la rev 0.2 (plus le casque) → ≈ 0,8 A sur le 5 V. Fonctionne sur un port USB-C 1,5 A / 3 A ou un USB 3 (0,9 A) ; pas sur un vieux port USB 2 (0,5 A). À mesurer sur le prototype.
- **Pompe de charge −15 V** : elle suit le +15 V ; vérifier qu'elle reste sous −13,5 V à pleine charge (marge du L79M12).
- **Inverseurs ON-ON-ON** (WAVE) : modèle exact et câblage en SP3T à confirmer ; brochages L78M12 / L79M12 (TO-252) à confirmer sur la fiche.
- Empreintes rear (jacks 6,35, TRS 3,5, USB-C) et commutateurs RANGE : à choisir avec les vraies pièces.
- Le firmware RP2040 (MIDI, glide, LFO, autotune) reste à écrire.
