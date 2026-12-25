# Drone Unit (NOCTURNE)

Synthé expérimental de drone et d'ambient sur **Daisy Seed** (prévu pour la Seed3). La façade porte encore son nom de conception, **NOCTURNE**.

![Vue avant](boitier/vue-avant.png)

- 4 moteurs : FOUNDATION, RESONATOR, PARTICLES, ABYSS
- 2 mondes sonores : nuit (sombre) et nature (doux), avec passage graduel de l'un à l'autre
- 3 niveaux d'intensité : Doux, Intense, Extrême
- 7 encodeurs, 1 volume, 2 boutons, 1 joystick **sans retour au centre**
- Surface tactile de 8 zones et 4 pastilles, gravées directement dans la façade PCB
- Écran OLED 2,42 pouces (Waveshare, SSD1309, SPI)
- Sortie stéréo et entrée mono en 6,35 mm, MIDI IN TRS 3,5 mm (type A)
- Boîtier compact : 240 × 150 mm, façade 232 × 142 mm
- Alimentation 5 V à l'arrière, avec switch

| Dossier | Contenu |
|---|---|
| [`conception/`](conception/concept-v0.1.txt) | Document de conception v0.1 |
| [`simulateur/`](simulateur/) | Simulateur web jouable : ouvrir `index.html` |
| [`cartes/`](cartes/LISEZMOI.md) | Carte principale v0.6 et façade v0.2, format compact (KiCad 7), fichiers JLCPCB, schéma, générateur |
| [`boitier/`](boitier/LISEZMOI.md) | Vue 3D interactive et logo ocTavio pour le panneau arrière |
| [`moteur-cpp/`](moteur-cpp/LISEZMOI.md) | Moteur sonore en C++ pour la Seed, avec ses tests |

## Statut

**Conception, rien n'est encore fabriqué.** Les cartes passent les contrôles de KiCad, mais aucun prototype n'a été monté. Ne pas commander les cartes avant d'avoir mesuré le joystick, l'écran et les encodeurs.

À faire :

- [ ] Mesurer le joystick (vis, plaque, profondeur) et finaliser la façade
- [ ] Imprimer un gabarit de la façade à l'échelle 1:1
- [ ] Firmware complet pour la Seed (écran, boutons, tactile, MIDI)
- [ ] Mesurer la vraie charge du processeur
- [ ] Modèle du boîtier à imprimer en 3D
