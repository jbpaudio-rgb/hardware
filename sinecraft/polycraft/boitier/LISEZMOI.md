# Boîtier du Polycraft (impression 3D)

Le boîtier est fait comme celui du Sinecraft (`sinecraft/box/enclosure`) : PETG ou ASA noir, inscriptions blanches incrustées, façade de 3 mm et murs de 2,5 mm. La carte de façade est vissée 7 mm sous la façade. La vitre de l'écran affleure le dessus, et le Pi 5 et sa carte HAT sont posés sur le fond.

- **Dimensions extérieures :** 435 × 220 mm, 45 mm de haut derrière le clavier.
- **Section clavier :** les touches sont dans une ouverture sans façade ni mur avant. La partie à gauche des touches (molettes et OCT) descend à 41 mm, au ras du dessus des touches blanches.
- **Jupe :** sous le bord avant de la façade, au-dessus de l'arrière des touches, une jupe descend jusqu'à 30 mm (`SKIRT_Z`). Elle cache la carte de façade et l'intérieur.
- **Générateur :** `boitier.py` (Python, avec `pip install manifold3d trimesh matplotlib`). Il refait tous les fichiers et vérifie que rien ne touche la carte de façade, le Pi ou l'écran.

## En deux moitiés
Avec 435 mm de large, le boîtier ne tient sur aucun plateau courant. Le capot et le fond s'impriment donc chacun en deux moitiés, qui tiennent sur un plateau de 250 × 250 mm.

| Fichier | Pièce | Impression |
|---|---|---|
| `polycraft-capot-gauche.stl`, `polycraft-capot-droite.stl` | Les deux moitiés du capot (217,5 × 220 mm chacune). Elles se rejoignent au milieu, sous la vitre, entre les pas 7 et 8 | Façade à plat sur le plateau, supports seulement dans les trous du panneau arrière |
| `polycraft-inscriptions-gauche.stl`, `-droite.stl` | Inscriptions blanches de chaque moitié | Avec la moitié correspondante, en deuxième filament (même origine) |
| `polycraft-fond-gauche.stl`, `polycraft-fond-droite.stl` | Fond en deux pièces (215 et 230 mm de large), assemblées à mi-bois sur 10 mm. Sa jonction est à x = 205, décalée de celle du capot | À plat |
| `polycraft-cadre.stl` | Pont qui tire la vitre de l'écran sur son rebord (comme sur le Sinecraft) | À plat |
| `polycraft-eclisse-dessus.stl`, `polycraft-eclisse-arriere.stl` | Deux éclisses qui relient les moitiés du capot, l'une sous la façade, l'autre sur le mur arrière | À plat |
| `polycraft-capuchons-pas-1.30.stl` (ou `-1.25`, `-1.35`) | Les 16 capuchons des pas, 12 × 14 mm | En filament **translucide** (la LED est sous l'interrupteur). Couches de 0,1 mm, dessus sur le plateau |
| `polycraft-assemblage.glb` | Le boîtier avec la carte, l'écran et le Pi, pour le voir en 3D | — |

**Pièces reprises telles quelles du Sinecraft** (`sinecraft/box/enclosure`) :
- les capuchons des pages et des parties, plaque + texte (le capuchon KEYS ne sert pas) ;
- les 9 boutons des encodeurs et du volume ;
- le capuchon du joystick.

Les cotes sous la façade sont les mêmes, donc ils ont la même hauteur.

### Assemblage des moitiés
Ce qui tient les moitiés ensemble :
- **La carte de façade**, d'un seul morceau, vissée sur 4 plots à gauche et 3 à droite.
- **Le fond**, dont la jonction est décalée par rapport à celle du capot.
- **L'éclisse du dessus**, vissée sous la façade avec 4 vis M3.
- **L'éclisse arrière**, vissée sur le mur arrière avec 2 vis M3.
- En option, un filet de colle cyanoacrylate le long de la jonction, à l'intérieur.

Le fond se ferme avec 4 vis M3 dans le recouvrement à mi-bois, en plus des vis des coins.

## Façade
Elle reprend les positions de la carte de façade (`../cartes/facade/generateur/design.py`) :
- **Encodeurs :** 8, chacun entouré de 12 trous de 2 mm pour son anneau de LED.
- **Volume :** un trou de 7,3 mm.
- **Joystick :** une ouverture pour son corps et une poche dessous pour son bouton, comme sur le Sinecraft.
- **Pages et parties :** une ouverture par capuchon Choc (17,5 × 16,5 mm, 0,25 mm de jeu) et un trou de 2 mm pour la LED. La LED des parties est au-dessus du bouton, celle des pages sur le côté extérieur de la colonne.
- **Pas :** 16 ouvertures de 12,5 × 14,5 mm, sans trou de LED, puisque la lumière passe par le capuchon translucide.
- **Écran :** poche de 0,7 mm pour la vitre et rebord dessous, comme sur le Sinecraft. Le pont se visse sur 4 plots : deux au-dessus de l'écran, deux sous le rebord à gauche et à droite de l'ouverture.

Il n'y a pas de creux autour des boutons (contrairement au Sinecraft). Les capuchons imprimés dépassent de 1,5 mm de la façade.

Inscriptions blanches :
- POLYCRAFT en lettres pixelisées en haut à gauche ;
- VOLUME ;
- les numéros des pas 1 à 16 ;
- PITCH, MOD et OCT à gauche des touches ;
- à l'arrière, le logo OCTAVIO et le nom des prises.

## Arrière
Mêmes prises que le Sinecraft, au même endroit par rapport au Pi, qui est dans le coin arrière droit :
- MIDI IN, MIDI OUT, LINE IN et PHONES (jacks 3,5 mm du HAT) ;
- OUT L et OUT R (jacks 6,35 mm à visser) ;
- POWER (rallonge USB-C SparkFun CAB-15455).

## À vérifier quand tu auras le clavier (iRig Keys 37)
Le clavier n'est pas encore là, donc ces valeurs sont des estimations. Elles se changent en haut de `boitier.py` :
- **`Z_LEFT`** (41 mm) : la hauteur du dessus des touches blanches, quand le clavier est posé sur le fond.
- **`KEY_X0`, `KEY_X1`, `KEY_Y`** : les limites de l'ouverture des touches.
- **`WHEEL_C`, `WHEEL_SLOT`** : la position et la taille des fentes des molettes, qui doivent tomber sur les molettes de l'iRig.
- **`OCT_C`** : les deux boutons OCT. Ils seront câblés sur J6 de la carte de façade, sur une petite carte ou avec deux interrupteurs Choc.
- **La fixation du clavier sur le fond** n'est pas dessinée. J'ajouterai des plots aux trous de vis de l'iRig quand on aura ses mesures.
- **Derrière les touches :** sa mécanique ne doit pas toucher la carte de façade. Il reste 33 mm sous la carte (jusqu'au fond), mais la place exacte dépend de l'iRig.

## Avant d'imprimer
- **Pièce de test :** imprime d'abord un petit morceau de façade pour vérifier les ajustements (capuchons, encodeurs, vitre), comme pour le Sinecraft.
- **Mesures de l'écran :** au pied à coulisse, vérifie `LENS` (épaisseur de la vitre au bord) et `SCREEN_DEPTH` (hauteur des plots au dos de l'écran). Les cotes du « product brief » de Raspberry Pi sont approximatives.

## Visserie
- **Inserts M3 à chaud :** 23
  - 8 pour les plots du fond ;
  - 7 pour la carte de façade ;
  - 4 sous l'éclisse du dessus ;
  - 2 sur l'éclisse arrière ;
  - 2 en réserve.
- **Inserts M2,5 à chaud :** 8 (4 pour le pont de l'écran, 4 pour le Pi).
- **Vis M3 × 8 :** environ 25.
- **Vis M2,5 :** 4 × 6 mm (pont sur le capot) et 4 × 8 mm (pont sur les plots de l'écran).
- **Vis à tôle M3 × 6 :** 4, pour la jonction du fond.
- **Pieds en caoutchouc :** 4 de 12 mm.
