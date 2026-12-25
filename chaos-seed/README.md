# CHAOS SEED V1

Synthé expérimental de table (noise, glitch, drone, feedback, chaos) sur **Daisy Seed 3 (65 MB)**. Les accidents arrivent seulement quand on touche DESTROY, et un mode CLEAN garde le son propre.

![Boîtier](boitier/vue-boitier.png)

- 9 encodeurs sans fin (OSC, FM, NOISE, FEEDBACK, CRUSH, FOLD, TIME, CHAOS, MENU) et VOLUME en potentiomètre
- 4 touches tactiles blanches sur la façade PCB noire : FREEZE, RANDOM, MODE, DESTROY
- Écran OLED 2,42" (Waveshare, SSD1309) qui réagit aux réglages
- Arrière : USB-C, switch POWER (veille), IN mono, OUT L, OUT R en 6,35 mm
- 207 × 125 mm, 24 mm de haut devant et 46 mm derrière

| Dossier | Contenu |
|---|---|
| [`simulateur/`](simulateur/) | Version web jouable : `index.html` et `dsp.js`, à ouvrir par un serveur web |
| [`firmware/`](firmware/README.md) | Firmware 0.3 en C++ (libDaisy), `ChaosSeed.bin` prêt à flasher, tests sur ordinateur |
| [`cartes/`](cartes/LISEZMOI.txt) | Rev F2, KiCad 7 : carte principale et façade, schéma, Gerbers, BOM et CPL pour JLCPCB, générateur Python |
| [`boitier/`](boitier/README.md) | Boîtier à imprimer : STL et sources, logo ocTavio gravé à l'arrière |
| [`capuchons-essai/`](capuchons-essai/README.md) | Quatre capuchons pour choisir le bon trou |
| [`ACHATS.md`](ACHATS.md) | Liste d'achats dans l'ordre de commande |

## Statut : prototype, rien n'est encore monté

Vérifié sur ordinateur : ERC à 0 erreur, liaisons des cartes conformes au schéma, tests du firmware, collisions du boîtier. À confirmer sur les vraies pièces :

- [ ] Épaisseur de l'écran : 6 mm au maximum, **avant de commander les cartes**
- [ ] Corps et filetage des jacks (supposés 17 × 17 × 26 mm, trou de 9,8 mm), avant d'imprimer le boîtier
- [ ] Mini switch SS-12D00-G4 dans sa glissière
- [ ] Charge du processeur sur la Seed 3 (`?` dans le terminal USB)
- [ ] Sensibilité des touches et bruit de fond
- [ ] Trou des capuchons

Brancher ou débrancher l'USB fait encore un coup dans les sorties. La switch, elle, coupe le son en douceur.
