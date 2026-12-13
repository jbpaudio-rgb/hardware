# ocTavio LITTLE MOON — façade (rev 0.2)

Façade PCB 220 × 120 mm, encastrée dans le boîtier imprimé (cadre de 6 mm, jeu de 0,3 mm). Mêmes positions que la maquette 3D ; `controls.json` donne la position de chaque trou pour la carte principale.

**Rev 0.2 :** le trou de la LED MIDI (et le texte « MIDI ») est décalé de 1,27 mm vers la droite. L'empreinte KiCad d'une LED 3 mm a son origine sur la patte 1, pas au centre de la LED : en rev 0.1, la LED tombait 1,27 mm à côté de son trou de 3,2 mm et ne passait pas.

## Commande JLCPCB
Envoyer `octavio-little-moon-facade-gerber.zip` :
- 2 couches, FR-4, **1,6 mm**, 220 × 120 mm
- Couleur du vernis : **noir** — sérigraphie : **blanche**
- Finition : **ENIG** (1 µ") → le « T » d'ocTavio, la lune et les lignes de section sont en cuivre à nu, donc dorés
- « Remove order number » : **Specify a location** et le placer au dos (ou payer l'option sans numéro), sinon JLC l'imprime sur le devant
- Le dos est noir aussi, avec juste une ligne de texte

## Trous (tous non métallisés)
| Diamètre | Quoi | Nombre |
|---|---|---|
| 7,2 mm | potentiomètres Alpha 9 mm (canon M7) | 19 |
| 9,4 mm | commutateurs RANGE (SR16) — **à confirmer avec le modèle choisi** | 2 |
| 6,2 mm | inverseurs Dailywell (canon M6) | 6 |
| 3,2 mm | LED MIDI 3 mm (centre de la LED, pas l'origine de l'empreinte) + 4 vis M3 dans les coins | 5 |

## Dans KiCad
`octavio-little-moon-facade.kicad_pcb` (KiCad 7/8) : sérigraphie sur F.SilkS, dorures = mêmes formes sur F.Cu **et** F.Mask. `genpanel.py` régénère tout (textes, graduations, logo à partir de `logo-ocTavio.png`).
