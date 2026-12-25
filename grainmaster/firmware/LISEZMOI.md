# GrainMaster : firmware 0.3

`GrainMaster.bin` est l'instrument complet du simulateur, pour la Daisy Seed3 65 MB : les 5 blocs, les 40 réglages, les 4 modulateurs, MORPH, SNAP et les 12 textures.

**Il n'a pas encore tourné sur une vraie Daisy.** Il compile, ses essais passent sur ordinateur, et son moteur donne le même son que le simulateur. Commence par le [firmware de test](../firmware-test/LISEZMOI.md) : il vérifie le branchement.

![Écrans](ecrans.png)

## 1. Installer

Le branchement et l'installation sont les mêmes que pour le [firmware de test](../firmware-test/LISEZMOI.md), avec `GrainMaster.bin`. Sur la machine montée : tiens MENU en branchant l'USB pendant une seconde, puis envoie le fichier.

## 2. La Daisy seule

Sans les cartes, elle joue une démonstration : une texture toutes les 14 secondes, avec un geste au milieu. L'écran fonctionne s'il est branché. On peut aussi jouer du clavier de l'ordinateur, avec un terminal série par USB :

| Touche | Effet |
|---|---|
| `r p f t s m n u` | REC, PLAY, FREEZE, STUTTER, SCATTER, MUTATE, SNAP, UNDO |
| `1` à `5`, `6`, `7` | les cinq blocs, MOD, MORPH |
| `a b c d` | aller aux scènes A, B, C, D |
| `[` et `]` | texture précédente, suivante |
| `l` | autre son d'usine |
| `+` `-` | volume |
| `o` | relancer la démonstration |
| `?` | état : cartes, texture, charge du processeur |

## 3. Sur la machine montée

Tout se joue comme dans le simulateur. Ce qui est différent :

- **Mémoire :** 2 minutes 30 en stéréo, avec UNDO (60 secondes dans le simulateur).
- **À la toute première mise en marche, la mémoire est vide.** REC enregistre ce qui entre dans IN L et IN R. MENU, SONS charge un son d'usine.
- **Ce qui reste quand on débranche :** les réglages, les quatre scènes et le menu, sauvés 5 secondes après le dernier geste, **et la boucle** (voir plus bas).
- **Tourner vite** un encodeur va plus loin.
- **POWER** met en veille : le son descend, l'écran s'éteint. L'USB reste alimenté. La boucle est mise à l'abri tout de suite : attends « A BIENTOT » avant de débrancher.
- « TACTILE ? » : une des trois puces de la façade ne répond pas. Vérifie le petit câble.

### La boucle reste quand on débranche

- **Avec POWER :** l'écran montre « SAUVE » et un pourcentage, puis « A BIENTOT ». On peut alors débrancher. Environ 10 secondes pour une boucle de 8 secondes, moins d'une minute pour 2 minutes 30 (estimé d'après la puce, pas mesuré).
- **Sans POWER :** la sauvegarde part toute seule 8 secondes après le dernier changement, quand personne ne touche à la machine. Elle est plus lente, et « BOUCLE SAUVEE » s'affiche à la fin. Débrancher avant ce message perd la boucle.
- **Au rallumage :** « BOUCLE PRETE ». Elle attend, PLAY la fait partir.
- **Qualité :** copie exacte jusqu'à 43 secondes. Plus long, la boucle est compressée pour entrer dans les 8 Mo de la Daisy : 8 bits jusqu'à 84 secondes, puis 4 bits.
- **Une seule boucle** est gardée. UNDO ne revient pas en arrière après un rallumage.
- Une sauvegarde coupée en chemin compte comme une mémoire vide, jamais comme une boucle abîmée.

### Garder ses boucles sur la carte microSD

Carte de **32 Go ou moins, en FAT32**. Les plus grosses sortent du magasin en exFAT, que la machine ne lit pas. Tourne MENU d'un cran à gauche et pèse : c'est FICHIERS.

- **SAUVER LA BOUCLE** crée `BOUCLE 001.WAV`, `002` et ainsi de suite, en copie exacte (16 bits, 48 kHz, stéréo). Les réglages et les quatre scènes sont dans le même fichier. Le son continue pendant ce temps. Si tu réenregistres avant la fin, la sauvegarde s'arrête et le morceau de fichier est effacé.
- **EN PESANT** choisit ce que fait l'appui sur un fichier : CHARGE (la boucle et ses réglages), SON SEUL (garde les réglages du moment) ou EFFACE (demande une deuxième pression).
- **Tes samples :** copie des WAV à la racine de la carte, pas dans un dossier. 8, 16, 24 ou 32 bits, ou 32 bits flottant, mono ou stéréo, de 4 à 384 kHz. Seules les premières 2 min 30 sont prises. Pas de MP3.
- Charger remplace la boucle en mémoire : sauve-la d'abord si tu y tiens.
- La liste montre jusqu'à 999 fichiers.
- « CARTE PLEINE », « FICHIER REFUSE », « ERREUR DE CARTE » : la machine continue de jouer.

## 4. À vérifier au premier allumage

En haut de `main.cpp` : `kEncDir` (sens des encodeurs), `kPerDetent` (4 si un cran compte pour deux, probable avec les EC11 génériques), `kVolReverse`, `kTouchOn` et `kTouchOff` (sensibilité).

## 5. Ce qui a été contrôlé

- **Même son que le simulateur :** 25 passages joués par les deux avec le même hasard. Le niveau est le même partout, et 23 passages sont presque identiques. Les deux autres (SOUS LA GLACE et MEDUSE) placent leurs grains autrement après une seconde, à cause des arrondis.
- **Interface :** gestes, menus, scènes, sauvegarde, puis 9000 gestes au hasard sans erreur.
- **Sauvegarde de la boucle :** 4 sons à 3 longueurs relus, 400 débranchements au hasard, et une boucle superposée relue à l'identique par le vrai moteur, avec une fausse puce mémoire.
- **Carte microSD :** le vrai FatFS sur une image FAT32 de 160 Mo : 13 sortes de WAV, 4 fichiers abîmés, carte pleine, et 60 retraits de carte pendant l'écriture sans perdre les anciennes boucles.
- **Charge du processeur, estimée en émulateur :** 1200 à 2200 instructions par échantillon pour les 12 textures, environ 4300 tout au maximum, sur 10 000 cycles disponibles. Les accès à la mémoire externe s'ajoutent. Si le processeur approche du plein, le firmware joue moins de grains à la fois plutôt que de craquer.
- **Pas contrôlé :** le vrai son, le bruit de fond, le toucher et la charge réelle.

## 6. Recompiler

Il faut `arm-none-eabi-gcc` et libDaisy compilée en version compacte (`make OPT=-Os` dans libDaisy), sinon le programme ne rentre pas dans les 128 ko. Il en occupe 99,5 % : `fat/allege.c` enlève les morceaux de libDaisy qui ne servent pas. Ensuite : `make LIBDAISY_DIR=../libDaisy`.

Essais sur ordinateur :

```
g++ -std=c++17 -O2 -DGU_SECONDS=20 -o t tests/ui_test.cpp && ./t
g++ -std=c++17 -O2 -DGU_SECONDS=150 -o m tests/store_test.cpp && ./m
# carte microSD (il faut dosfstools et mtools) ; F = le dossier Middlewares/Third_Party/FatFs/src de libDaisy
python3 tests/files_make.py carte.img && gcc -c -Ifat -Itests/pc -I$F $F/ff.c $F/option/ccsbcs.c
g++ -std=c++17 -O2 -DGU_SECONDS=150 -Ifat -Itests/pc -I$F -o f tests/files_test.cpp ff.o ccsbcs.o && ./f carte.img
mkdir s && node tests/compare.js s && g++ -O2 -o c tests/compare.cpp && ./c s && python3 tests/compare.py s
```

`tests/cortex-m7/` compte les instructions dans QEMU (`-M mps2-an500 -semihosting -icount shift=0`).
