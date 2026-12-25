# GrainMaster : firmware de test

`GrainMasterTest.bin` vérifie la machine étape par étape : la Daisy seule, puis avec l'écran, puis avec les deux cartes. Il reconnaît tout seul ce qui est branché.

**Ce n'est pas encore l'instrument.** Il compile et ses essais passent sur ordinateur, mais il n'a pas encore tourné sur une vraie Daisy.

![Écrans](ecrans.png)

## 1. Brancher la Daisy

Toujours **débranché de l'USB**. Compte les broches à partir du coin marqué 1.

| Broche de la Daisy | Va à |
|---|---|
| 18 (OUT L) | pointe du jack gauche |
| 19 (OUT R) | pointe du jack droit |
| 20 (AGND) | manchon des deux jacks |
| 20 (AGND) | broche 40 (DGND), avec un fil |

Le fil entre 20 et 40 est obligatoire quand la Daisy est seule. C'est une sortie ligne : va dans une interface ou une console, avec le volume en bas pour commencer.

## 2. Brancher l'écran Waveshare 2,42"

| Écran | Broche de la Daisy |
|---|---|
| VCC | 38 (3V3 D), **jamais 5 V** |
| GND | 40 (DGND) |
| DIN | 11 (D10) |
| CLK | 9 (D8) |
| CS | 8 (D7) |
| DC | 10 (D9) |
| RST | **23 (D16)** |

Ce sont les mêmes broches que sur la carte principale v0.8. RST a changé de place pour laisser les broches 2 à 7 à la carte microSD. L'écran doit être en mode SPI, son réglage d'usine : vérifie-le sur la notice du tien.

## 3. Mettre le firmware

1. Branche la Daisy en USB, avec un câble qui passe les données.
2. Tiens BOOT, pèse sur RESET, relâche RESET, puis BOOT.
3. Dans Chrome, ouvre https://electro-smith.github.io/Programmer
4. Connect, puis « DFU in FS Mode ».
5. En bas de la page, choisis `GrainMasterTest.bin`, puis Program.
6. Pèse sur RESET si rien ne démarre.

## 4. Ce que tu dois voir et entendre

La petite diode de la Daisy clignote une fois par seconde : le programme tourne. Les pages défilent toutes seules.

| Page | C'est bon si |
|---|---|
| BILAN | DAISY SEED3 et MEMOIRE 64 MB OK. « CARTE ABSENTE » est normal avec la Daisy seule. Avec la carte principale et une microSD dans la fente : MICRO SD OK (64 ko écrits, relus, puis effacés) |
| MIRE | le cadre touche les quatre bords, HAUT est en haut, le cercle est rond |
| SON | une note sort à gauche, puis à droite, puis des deux côtés |
| ENTREES | les barres L et R suivent ce que tu branches. Avec la Daisy seule et rien de branché, elles peuvent bouger un peu |
| GRAINS | un petit nuage de notes, stéréo, sans craquement |
| COMMANDES | avec la carte : chaque encodeur compte, se remplit quand on pèse, et VOLUME suit |
| TACTILE | avec la façade : une case s'allume pour chaque touche. A = anneau, T = touches rondes, B = blocs |

Avec la carte, MENU change de page et la switch POWER met en veille. MENU tenu en branchant l'USB pendant une seconde remet la Daisy en mode programmation.

Par USB, avec un terminal série : `1` à `7` choisit la page, `espace` la suivante, `a` relance le défilement, `+` et `-` règlent le volume, `?` écrit le bilan.

## 5. Si quelque chose cloche

- **Écran noir, mais du son :** vérifie DC, RST et CS, puis le réglage SPI de l'écran.
- **MEMOIRE ERREUR :** la Daisy n'est pas une 65 MB, ou elle est défectueuse.
- **Encodeurs à l'envers :** mettre `kEncDir` à -1 en haut de `main.cpp`. Un cran qui compte pour deux : `kPerDetent` à 4 (probable avec les encodeurs EC11 génériques).
- **Volume à l'envers :** `kVolReverse` à false.
- **Touches trop ou pas assez sensibles :** `kTouchOn`, `kTouchOff`.

## 6. Recompiler

Il faut `arm-none-eabi-gcc` et libDaisy compilée : `make LIBDAISY_DIR=../libDaisy`.
Essais sur ordinateur : `g++ -O2 -o t tests/core_test.cpp && ./t`.
