# CHAOS SEED V1 : firmware 0.3

`ChaosSeed.bin` marche sur la Daisy Seed seule (démo automatique) et sur la carte principale, rev C à F. Il reconnaît la carte tout seul.

Il faut la Daisy Seed de 65 MB (aussi vendue « 64 MB »). La version de 1 MB n'a pas la mémoire nécessaire.

## 1. Brancher la Daisy seule pour l'écouter

Tout se fait débranché de l'USB.

| Broche de la Daisy | Va à |
|---|---|
| 18 (OUT L) | pointe du jack gauche |
| 19 (OUT R) | pointe du jack droit |
| 20 (AGND) | manchon des deux jacks |
| 20 (AGND) | broche 40 (DGND), avec un fil |

Le fil entre 20 et 40 est obligatoire quand la Daisy est seule. C'est une sortie ligne : va dans une interface ou une console, pas directement dans un casque. Commence avec le volume de la console en bas.

## 2. Mettre le firmware

1. Branche la Daisy en USB, avec un câble qui passe les données.
2. Tiens BOOT, pèse sur RESET, relâche RESET, puis BOOT.
3. Dans Chrome, ouvre https://electro-smith.github.io/Programmer
4. Connect, puis « DFU in FS Mode ».
5. En bas de la page, choisis `ChaosSeed.bin`, puis Program.
6. Pèse sur RESET si le son ne part pas tout seul.

Sur la machine montée, plus besoin d'ouvrir le boîtier : tiens MENU en branchant l'USB pendant une seconde.

## 3. Démo de la Daisy seule

Les 8 presets jouent à tour de rôle, 12 secondes chacun, avec deux accidents. La petite diode suit le son.

On peut aussi jouer du clavier de l'ordinateur avec un terminal série par USB :

| Touche | Effet |
|---|---|
| q w e r t y u i | monter OSC, FM, NOISE, FEEDBACK, CRUSH, FOLD, TIME, CHAOS |
| a s d f g h j k | descendre les mêmes |
| 1 à 9 | DESTROY : les 9 accidents |
| z x c | FREEZE, RANDOM, MODE |
| p | preset suivant |
| + - | volume |
| o | relancer la démo |
| ? | état : carte, tactile, preset, charge du processeur |

## 4. Sur la machine montée

- Encodeur : tourner règle, peser fait un coup tant qu'on tient.
- MENU : tourner choisit, peser entre ou valide, tenir une demi-seconde recule.
- Switch POWER à l'arrière (carte rev F) : le son descend, l'écran s'éteint, la machine est en veille. En rallumant, le son revient tout de suite, sans clic. Contact ouvert = marche, contact fermé = veille : si c'est à l'envers, soude le fil sur l'autre patte du bout. Sans switch, la machine reste allumée.
- La veille ne coupe pas le 5 V : le USB reste alimenté. Débrancher ou brancher le USB fait encore un coup dans les sorties.
- Les presets sauvés et les réglages SYSTEM restent en mémoire.
- « TACTILE ? » à l'écran : la puce tactile ne répond pas. Tout le reste marche quand même.

Le son arrive 2 secondes après le branchement : c'est voulu, ça évite un clic.

## 5. À vérifier au premier allumage

En haut de `main.cpp` :

- `kEncDir` : mettre -1 si les encodeurs tournent à l'envers.
- `kPerDetent` : mettre 4 si un cran avance de deux pas, 1 s'il faut deux crans pour bouger.
- `kVolReverse` : mettre false si le volume est à l'envers.
- `kTouchOn`, `kTouchOff` : sensibilité des éclats blancs.

## 6. Recompiler

Il faut `arm-none-eabi-gcc` et libDaisy compilée à côté du dossier : `make LIBDAISY_DIR=../libDaisy`.
Essais sur l'ordinateur : `g++ -O2 -o t tests/power_test.cpp && ./t`, `g++ -O2 -o t tests/ui_test.cpp && ./t` et `g++ -O2 -o t tests/fuzz_test.cpp && ./t`.
