# Polycraft

Le Polycraft, c'est le **Sinecraft avec un clavier**. Il garde le même Raspberry Pi 5, la même carte HAT audio, le même écran tactile de 5 po, le même programme (`octavio-box`) et les mêmes moteurs. Il ajoute :

- un clavier de **37 mini touches** : un iRig Keys 37 démonté, branché en USB-MIDI sur le Pi, avec ses molettes et son entrée de pédale de sustain ;
- **16 boutons de pas rétroéclairés** (Kailh Choc v1), pour le séquenceur et la modulation ;
- des boutons **OCT − / +** à côté des molettes.

Le boîtier est noir, imprimé en 3D, d'environ 43,5 × 22 cm. Le prototype est imprimé ; la version finale devrait avoir un dessus en aluminium (voir Boîtier).

Le synthé analogique 6 voix qui portait autrefois ce nom s'appelle maintenant **Polymoon 6 voix** (`polymoon/synth-6-voix/`).

## Ce qu'il y a dans ce dossier

| Dossier | Contenu | État |
|---|---|---|
| [`cartes/facade/`](cartes/facade/LISEZMOI.md) | Carte de façade : RP2040, 8 encodeurs à anneau de LED, joystick, volume, 40 boutons, 125 LED. KiCad, schéma PDF, Gerbers, BOM et CPL JLCPCB, générateur Python | Vérifiée ; **routage à refaire** avant commande (voir plus bas) |
| `cartes/footprints/` | Empreintes propres (RP2040, LED WS2812B-2020, joystick Alps) | |
| `cartes/fab.sh` | Remplissage des plans, DRC, Gerbers et PDF d'une carte | |
| [`boitier/`](boitier/LISEZMOI.md) | Boîtier imprimé en 3D en deux moitiés : capot, inscriptions, fond, cadre de l'écran, éclisses, capuchons des pas (STL), assemblage `.glb`, générateur `boitier.py` | v1 ; à ajuster aux mesures du clavier |
| `visuels/` | `polycraft-3d.html` (le synthé en 3D, stylisé) et `boitier-3d.html` (le boîtier v1 pièce par pièce, vue éclatée). À ouvrir dans un navigateur, en ligne : three.js vient d'un CDN. | |

Ce qui est partagé avec le Sinecraft reste dans `sinecraft/` :

- `sinecraft/box/` : le programme `octavio-box`, que le Polycraft fait tourner tel quel ;
- `sinecraft/box/facade-fw/` : le firmware de la façade, qui compile aussi la version Polycraft (`polycraft_facade.uf2`) ;
- `sinecraft/box/cartes/hat/` : la carte HAT audio, identique.

Les images : `boitier/apercu-dessus.png` (le capot vu de dessus) et `cartes/facade/polycraft-facade-preview.png` (la carte).

## La façade

Le dessus, de gauche à droite (cotes en mm depuis le coin arrière gauche ; largeur 435, profondeur 220) :

| Zone | Contenu |
|---|---|
| Gauche | Boutons de partie 1 à 4, en grille 2 × 2, centrés dans l'espace libre |
| | 4 encodeurs (colonnes x = 74 et 104, rangées y = 34,7 et 72,7) |
| | 5 boutons de page en colonne à gauche de l'écran : ENGINE, VOICE, +, FILTER, ENV |
| Centre | L'écran (vitre 143,4 × 91,46 mm), juste au-dessus des pas |
| | 4 boutons de page en colonne à droite de l'écran : MOD, SEQ, FX, MIXER |
| Droite | 4 encodeurs (x = 331 et 361) |
| | Le volume en haut, le joystick dessous (inversés par rapport au Sinecraft) |
| Rangée des pas | 16 boutons Choc rétroéclairés (y = 111,5, en 4 groupes de 4), à droite des molettes |
| Avant | Le clavier 37 mini touches, sans cadre devant ; à gauche, les molettes et OCT − / +, au ras des touches blanches |

Les encodeurs n'ont pas de nom imprimé, seulement les noms de section. Le gros encodeur du Sinecraft est remplacé par le joystick, comme sur le Sinecraft actuel.

## L'électronique

- **Raspberry Pi 5 + carte HAT audio** du Sinecraft, sans changement.
- **Écran** : le même écran tactile de 5 po (vitre 143,4 × 91,46 mm, boîtier métallique 122,7 × 73 mm), dans une encoche de la carte de façade.
- **Carte de façade** (`cartes/facade/`), dérivée de celle du Sinecraft :
  - RP2040 en USB-MIDI vers le Pi, par un câble JST-SH ;
  - 8 encodeurs EC11E avec anneau de 12 LED, le joystick Alps RKJXV1224005 et le potentiomètre de volume RK09L ;
  - 40 boutons lus par 5 registres 74HC165 : 9 pages, 4 parties, 8 poussoirs d'encodeur, poussoir du joystick, 16 pas, OCT − / + par le connecteur J6 ;
  - 125 LED WS2812B-2020, avec un adaptateur de niveau 74AHCT1G125 ; leur 5 V vient du Pi par J3 et le firmware limite le courant total à 1,2 A.
- **Clavier** : la carte de l'iRig Keys 37 reste dans le boîtier, branchée en USB sur le Pi. Ses molettes passent par des fentes du capot, et sa prise de pédale sert au sustain.

## Le logiciel

- **Firmware de la façade** : `sinecraft/box/facade-fw`, cible `polycraft_facade` → `polycraft_facade.uf2`. Le protocole est décrit dans `PROTOCOLE.md`, section Polycraft. En résumé :
  - pages = notes 16 à 24 ;
  - parties = notes 32 à 35 ;
  - poussoirs = notes 0 à 8 ;
  - pas = notes 40 à 55 ;
  - OCT − / + = notes 56 et 57 ;
  - LED des pas = 110 à 125.
  
  La façade se présente sous le nom « Octavio Facade Polycraft », avec l'octet de carte 1.
- **octavio-box** (`sinecraft/box`) :
  - OCT − / + transposent les notes MIDI reçues, de −3 à +3 octaves ;
  - les LED des pas montrent le NOTE SEQ de la partie choisie ;
  - les boutons de pas sont réservés aux séquenceurs et à la modulation, à venir.
- **Jeux cachés** (branche `jeux-caches`, demande de fusion n° 1) :
  - sur le Polycraft, le menu s'appelle POLYCRAFT ;
  - les pas 1 à 14 lancent un jeu depuis le menu ;
  - les LED des pas suivent le rythme du jeu ;
  - OCT − / + restent actifs.

## Le boîtier

Imprimé en 3D, en noir, en deux moitiés séparées au milieu (x = 217,5). Le fond est coupé ailleurs (x = 205) pour que les deux jonctions ne tombent pas au même endroit. La carte de façade, les barres et le clavier rigidifient l'ensemble. Détails, pièces et impression : [`boitier/LISEZMOI.md`](boitier/LISEZMOI.md).

**Plus tard, en métal.** Pour la version finale, l'idée retenue est un dessus en tôle d'aluminium d'un seul morceau (découpé au laser, plié, peint en noir, inscriptions en sérigraphie), avec le fond et les côtés imprimés. Fabricants possibles : SendCutSend (pièces à plat jusqu'à 76 × 112 cm) ou JLCCNC (aluminium 5052, anodisation, peinture en poudre, sérigraphie). Ce que ça change au dessin :
- l'écran derrière une découpe, avec un petit cadre imprimé ;
- des entretoises serties (PEM) aux mêmes endroits que les plots imprimés actuels ;
- capuchons, boutons et pont de l'écran toujours imprimés.

## Historique des décisions

- **11 décembre 2026.** Le Polycraft devient le grand frère du Sinecraft : sa façade, un clavier de 37 mini touches, 16 boutons rétroéclairés et une section clavier en bas. Côtés en impression 3D noire, pas de bois.
- **11 décembre.** Façade revue plusieurs fois :
  - 4 encodeurs de chaque côté ;
  - parties 1 à 4 en grille 2 × 2 ;
  - pas de bouton KEYS ;
  - un synthé moins profond ;
  - clavier ouvert à l'avant, boîtier au ras des touches blanches à côté des molettes.
- **11 décembre.** Choix du clavier : iRig Keys 37.
- **12 décembre.** Écran à sa vraie taille, synthé un peu plus profond, boutons de page en colonnes à côté de l'écran, écran descendu près des pas, encodeurs écartés de l'écran.
- **12 décembre.** Joystick ajouté comme sur le Sinecraft, sous le volume.
- **12 décembre.** Carte de façade v1 et boîtier imprimé v1. Prototype imprimé, version finale probablement en métal.
- **12 décembre.** Vérification de la façade avant commande :
  - les condensateurs des LED de pas sont sortis de sous les Choc ;
  - les corrections de la revue du Sinecraft sont ajoutées (rappels 10 k des encodeurs, 100 µF sur le 5 V des LED) ;
  - le firmware de la façade et les jeux sont adaptés au Polycraft.

## À faire

1. **Carte de façade : relancer le routage** (`cartes/facade/generateur`, environ une heure), puis `fab.sh facade polycraft-facade`. Les Gerbers, la BOM et le CPL actuels ne contiennent pas encore les rappels de 10 k ni le 100 µF : **ne pas les commander tels quels.**
2. **Mesurer l'iRig Keys 37** et ajuster le boîtier : hauteur du bloc gauche, ouverture du clavier, fentes des molettes, OCT, fixation du clavier (pas encore dessinée).
3. Imprimer le prototype et monter.
4. Moteur : pages et séquenceurs pour les 16 pas (boutons 40 à 55).
5. Plus tard : dessus en aluminium.
