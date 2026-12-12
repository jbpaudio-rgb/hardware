# Façade Octavio : protocole USB-MIDI

La façade est un périphérique USB-MIDI nommé **Octavio Facade**. Tous les messages passent sur le **canal MIDI 16**.

## Façade → octavio-box
| Contrôle | Message |
|---|---|
| Encodeurs 1 à 8 | CC 16 à 23, valeur relative : 1 à 63 = vers la droite, 127 à 65 = vers la gauche (127 = -1). Accéléré quand on tourne vite. |
| Joystick incliné (à la place de l'encodeur 9) | CC 24, valeur relative : +1 vers la droite ou vers le bas, 127 (-1) vers la gauche ou vers le haut. Un pas tout de suite, puis des répétitions après 350 ms, de plus en plus rapides selon l'inclinaison (180 ms à mi-course, 50 ms à fond). |
| Position du joystick (v1.2) | CC 25 = X, CC 26 = Y, de 0 à 127, 64 au repos (le joystick revient au centre). Zone morte de 8 % autour du centre, mesuré à la mise sous tension. |
| Poussoirs des encodeurs 1 à 8, poussoir du joystick | Notes 0 à 8 (note on vélocité 127 en appuyant, note off en relâchant) |
| Boutons de page ENGINE, VOICE, + (PAGE 2), FILTER, ENV, MOD, SEQ, FX, MIXER, KEYS (clavier) | Notes 16 à 25, note-on à l'appui et note-off au relâchement (le mode clavier s'en sert) |
| Boutons de partie 1 à 4 | Notes 32 à 35 |
| Encodeur de volume (v1.4) | CC 27, valeur relative comme les encodeurs 1 à 8 (accélérée) |
| Poussoir de l'encodeur de volume (v1.4) | Note 10 (on à l'appui, off au relâchement) |
| Poussoir de l'encodeur de volume tenu 2 s | Note 9 (on puis off) : octavio-box garde la session et éteint la machine |
| Identité (au branchement, ou en réponse à la demande) | `F0 7D 4F 02 <version majeure> <version mineure> <nb encodeurs + joystick : 10 sur le Sinecraft depuis la v1.4, 9 sur le Polycraft> <nb anneaux> <carte> F7`. Carte (depuis la v1.3) : 0 = Sinecraft, 1 = Polycraft |

## octavio-box → façade
| Message | Effet |
|---|---|
| CC 16 à 23 | Valeur de l'anneau 1 à 8 (0 à 127), sans changer sa couleur |
| `F0 7D 4F 01 F7` | Demande d'identité |
| `F0 7D 4F 10 <anneau 0-7> <valeur> <r> <g> <b> <mode> F7` | Anneau complet. Mode : 0 = arc, 1 = point, 2 = bipolaire (centré à midi), 3 = éteint. Couleurs de 0 à 127. |
| `F0 7D 4F 11 <led 0-109, 0-125 sur le Polycraft> <r> <g> <b> F7` | Une LED. Elle reste fixée jusqu'au message 14. |
| `F0 7D 4F 12 <début> <nombre> (<r> <g> <b>)… F7` | Plusieurs LED à la suite |
| `F0 7D 4F 13 <luminosité 0-127> F7` | Luminosité générale (48 par défaut) |
| `F0 7D 4F 14 F7` | Libère les LED fixées par 11 ou 12 |

## Numéros de LED
- 0 à 95 : anneaux. L'anneau n (0 à 7) occupe les LED 12n à 12n+11. La LED k est à 15 + 30k degrés, en partant de 3 h et dans le sens des aiguilles d'une montre.
  - L'arc va de 7 h 30 à 4 h 30, dans l'ordre k = 4, 5, … 11, 0, 1.
  - Les LED k = 2 et 3, en bas, montrent la couleur de l'anneau en faible intensité.
- 96 à 99 : LED des boutons de partie 1 à 4.
- 100 à 109 : LED des boutons de page, dans l'ordre ENGINE … KEYS.

La façade limite elle-même le courant total des LED à environ 1,2 A.

## Allumer et éteindre (v1.1)
- La façade reste alimentée par le 5 V du connecteur GPIO (J3, via D3) quand le Pi est arrêté : le Pi 5 coupe ses ports USB à l'arrêt, mais pas ses broches 5 V.
- Sans hôte USB depuis 5 s (Pi arrêté), toutes les LED s'éteignent.
- Le poussoir de l'encodeur de volume tenu 2 s (v1.4 ; avant : le poussoir du joystick) :
  - Pi allumé : note 9. octavio-box enregistre la session (`~/octavio/.derniere-session`, rechargée au démarrage) puis lance `systemctl poweroff`.
  - Pi arrêté : GPIO16 passe à 1 pendant 300 ms. Q1 (2N7002) tire alors à la masse les pastilles du bouton d'alimentation du Pi 5 (J2), reliées à J5, et le Pi démarre.
- L'appui court sur le joystick reste lecture / arrêt (note 8).

## Joystick (v1.2)
- Il remplace le gros encodeur 9. X sur GPIO27 (ADC1), Y sur GPIO28 (ADC2), le bouton d'alimentation du Pi passe sur GPIO16, son poussoir sur l'ancienne entrée du poussoir de l'encodeur 9.
- Navigation : octavio-box reçoit ses inclinaisons comme des crans du knob 9 (CC 24), donc rien ne change de son côté.
- Modulation : octavio-box lit CC 25 et 26. Page MOD > JOY XY : destination et quantité pour X et pour Y. Dès que l'une est réglée, le joystick module la partie et ne navigue plus sur les pages (les boutons de page et les onglets le font). Dans les menus qui en ont besoin (sons, nom, liste CUSTOM, octave du clavier, choix d'un effet, presets, tempo), il navigue et sa modulation se met en pause.

## Polycraft (v1.3)
Le même programme, compilé avec `POLYCRAFT` (cible `polycraft_facade`, fichier `polycraft_facade.uf2`), pilote la carte de façade du Polycraft (`sinecraft/polycraft/cartes/facade`). Le périphérique USB s'appelle **Octavio Facade Polycraft** ; octavio-box le trouve comme l'autre, par « Octavio Facade ».

Tout ce qui précède reste vrai, avec ces différences :

| Contrôle | Message |
|---|---|
| Boutons de page | Notes 16 à 24 (ENGINE … MIXER). Pas de bouton KEYS : le Polycraft a son clavier. |
| Les 16 boutons de pas | Notes 40 à 55 (pas 1 à 16), note-on à l'appui et note-off au relâchement |
| OCT − et OCT + (à gauche du clavier, sur J6) | Notes 56 et 57. octavio-box transpose d'une octave les notes MIDI reçues (de −3 à +3 octaves) ; une note se termine avec le décalage qu'elle avait au départ. |
| LED des pas | LED 110 à 125 (pas 1 à 16), avec les messages 11 et 12. La LED 109 (KEYS) n'existe pas. |

- Câblage : l'encodeur 1 est sur GPIO23/24, les encodeurs 2 à 8 sur GPIO2 à 15 (GPIO0 et 1 libres). 5 registres 74HC165 (40 entrées), dans l'ordre de la chaîne : U9, U10, U11, U8, U12 (voir `design.py`, `SR`).
- Les 125 LED ne sont pas câblées dans l'ordre des numéros ci-dessus : la façade fait la correspondance (`led_map`). Ordre de la chaîne : anneaux 4, 3, 7, 8 ; pages MOD à MIXER ; pas 16 à 1 ; pages ENV à ENGINE ; anneaux 2, 1, 5, 6 ; parties 2, 1, 3, 4.
- À la mise sous tension, une lumière court le long des 16 pas après l'animation des anneaux.
- La limite de courant reste à 1,2 A pour l'ensemble des LED.
- octavio-box (v. `Panel.h`) : les LED des pas montrent le NOTE SEQ de la partie choisie (ses pas en couleur faible, celui qui joue en blanc). Les boutons de pas sont gardés pour les séquenceurs et la modulation, à venir.

## Encodeur de volume (v1.4)
Le potentiomètre Alps RK09L était trop haut pour le capot : son corps fait environ 10 mm sous l'écrou, alors qu'il n'y a que 7 mm entre la carte et la façade. Il est remplacé par un neuvième PEC11R (ENC9), au même endroit et à la même hauteur que les autres, sans anneau de LED.

- Câblage : A sur GPIO26, B sur GPIO25 (rappels de 10 k et filtres de 10 nF comme les autres), poussoir sur la dernière entrée des 74HC165 (U6 H, reliée au 3,3 V avant).
- Rotation : CC 27, relative. octavio-box règle le volume général (0 à 1,2, 100 crans du silence au maximum) et l'affiche en grand au milieu de l'écran pendant un instant. Dans les menus avec une liste (sons, liste CUSTOM, presets, nom), il fait défiler la liste à la place.
- Appui court : note 10, OK dans ces menus.
- Appui tenu 2 s : allumer / éteindre, comme décrit plus haut. Le poussoir du joystick ne le fait plus.
- Au démarrage, le volume général part de sa valeur par défaut (0,9).
- Le Polycraft garde son potentiomètre (CC 7).
