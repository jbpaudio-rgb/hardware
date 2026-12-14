# PolyProto : boîtier imprimé

Une seule pièce, 212 × 155 × 50 mm, 28 mm de haut à l'avant, pente de 8°. Le fichier est étanche (vérifié), prêt à trancher.

## Impression

- Fond sur le plateau, ouverture vers le haut : **aucun support**.
- Tient sur un plateau de 220 × 220 mm ou plus.
- PLA ou PETG, couches de 0,2 mm, 3 parois, remplissage 15 %. Volume : environ 232 cm³.

## Ce qu'il y a dans le boîtier

- **Feuillure** sur le dessus : la façade (204 × 147,6 mm, jeu de 0,4 mm) s'y pose, encastrée de 2 mm, sur un rebord de 2 mm.
- **4 colonnettes** aux coins, perpendiculaires à la façade : avant-trous de 2,5 mm pour vis M3 autotaraudeuses. Pour des inserts à chaud M3, mettre `SCREW = 4.0` dans le .scad.
- **Panneau arrière**, vu de derrière : logo ocTavio gravé à gauche, puis LINE OUT (trou de 9,7 mm pour jack 6,35 mm à filetage 3/8"), MIDI IN (trou de 6,2 mm pour jack 3,5 mm TRS à filetage M6) et l'USB-C de la Seed (découpe 13 × 9 mm, mur aminci à 2 mm autour). Inscriptions gravées sous chaque prise.
- Mur aminci côté intérieur autour des jacks : 1 mm pour le MIDI IN (le jack Amphenol ACJS-MV35-3 accepte 1,15 mm de panneau au maximum, dégagement de 20 mm pour son corps carré), 2,5 mm pour le LINE OUT (Switchcraft 11).
- **Dessous** : 4 logements de 10 mm pour pieds caoutchouc autocollants.

## Ajuster

Tout est réglable en haut de `polyproto-boitier.scad` (OpenSCAD) : angle, hauteur avant, épaisseurs, positions et diamètres des prises.

**À contrôler sur la première carte montée** : la hauteur de la prise USB-C (`USB_Z = 24.6`, calculée pour le corps des potentiomètres de 7,45 mm et des barrettes femelles de 8,5 mm). Si elle tombe un peu à côté, change `USB_Z` et réexporte.

## Révision après la vérification de JLC3DP (décembre 2026)

- **Mur trop mince sous « MIDI IN » :** le creux intérieur rond de 20 mm derrière le jack MIDI passait sous l'inscription gravée de 0,6 mm : il ne restait que 0,4 mm (minimum SLA : 0,8 mm). Le creux est maintenant un carré de 14,5 mm (le corps carré de l'ACJS-MV35-3 + jeu) et l'inscription est descendue de 1,5 mm. Plus aucun mur sous 1,0 mm (le mur de 1 mm voulu devant le jack).
- **Coins arrondis :** les 4 coins verticaux du boîtier ont un rayon de 4 mm (`CORNER_R`), l'épaisseur du mur : il garde ses 4 mm dans les coins.
