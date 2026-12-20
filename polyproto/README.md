# PolyProto

Synthé virtual analog polyphonique 4 voix, volontairement simple, sur **Daisy Seed 3**. Inspiré du PolyAnalog de YMNK, avec notre propre moteur, notre écran et notre façade.

![Façade](cartes/facade/facade-apercu.png)

- 2 oscillateurs par voix, chacun en **HARD** (SuperSaw → Saw → Pulse) ou **SOFT** (Square → Triangle → Sine), bruit
- Passe-bas résonant + passe-haut, enveloppe A/D/S, glide
- 2 LFO à 10 destinations, choisies à l'écran
- Modes Poly / Unison / Mono, 16 presets nommés
- MIDI TRS 3,5 mm (type A) + USB MIDI, sortie ligne 6,35 mm
- 19 potentiomètres, écran OLED 0,96" avec pages animées, 4 flèches + OK + BACK

| Dossier | Contenu |
|---|---|
| [`firmware/`](firmware/README.md) | **v1, figée** (branche `polyproto-v1`) : code C++ (libDaisy), `PolyProto.bin` prêt à flasher, sans bootloader. C'est celle du premier test |
| [`firmware-v2/`](firmware-v2/README.md) | **v2, en cours** : même code avec le bootloader de la Daisy (480 Ko au lieu de 128), même matériel |
| [`cartes/`](cartes/LISEZMOI.md) | Façade PCB et carte principale (KiCad 7), Gerbers + BOM + CPL pour JLCPCB, schéma, générateur Python |
| [`boitier/`](boitier/LISEZMOI.md) | Boîtier imprimé d'une pièce : STL et source OpenSCAD |
| [`simulateur/`](simulateur/index.html) | Simulateur web jouable : même moteur et mêmes écrans que le firmware, façade aux vraies cotes (`v1.html` : copie figée de la v1, `index.html` : suit la v2) |
| [`vue-3d/`](vue-3d/) | Vue 3D de la machine (three.js) : le vrai boîtier (STL converti en `boitier.js`), la façade, les boutons, l'écran et les prises arrière aux cotes du .scad. Ouvrir `index.html` avec un petit serveur local |
| [`vue-3d-led/`](vue-3d-led/) | Essai de vue 3D : encodeurs façon Sinecraft (18 mm, 26 mm pour le CUTOFF) et arcs de LED sous la façade (11 LED sur 270°, 15 autour du CUTOFF), qui éclairent par des trous de 1,5 mm. La version originale reste dans `vue-3d/` |
| [`COMMANDE.md`](COMMANDE.md) | Ce qui a été commandé pour le premier prototype (JLCPCB, JLC3DP, DigiKey avec liens), ce qui reste à acheter, câblage des JST |

Statut : **prototype v1 commandé le 13 décembre 2026** (2 appareils), pas encore monté. Les connexions, le contrôle de KiCad et le firmware sont vérifiés ; le son, le MIDI et la mécanique restent à confirmer sur la première carte.

Le générateur (`cartes/generateur/`) écrit dans un dossier `out/` voisin ; il suppose KiCad 7 (API pcbnew), Freerouting 1.9 et matplotlib.

## Idées pour la v2

- Rallonge USB-C de panneau vissée dans le mur arrière (câble court vers la Seed), pour protéger la prise de la Seed : c'est aussi la seule entrée d'alimentation.
