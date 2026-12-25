# GrainMaster

Looper granulaire stéréo sur **Daisy Seed3 65 MB** : un anneau tactile autour de l'écran, 8 encodeurs, 5 blocs en série.

![Boîtier](boitier/vue.png)

- Son : TAPE → GRAIN → RESON → BREAK → SPACE, 40 réglages, 4 modulateurs
- Jeu : REC, PLAY, FREEZE, STUTTER, SCATTER, MUTATE, SNAP, UNDO
- MORPH : 4 scènes A, B, C, D sur l'anneau ; tenir SNAP et toucher une lettre y range le son en cours
- Prises : IN L, IN R, OUT L, OUT R (jacks mono 6,35 mm), USB-C de la Daisy, carte microSD, interrupteur POWER
- FICHIERS : garder ses boucles sur microSD, en WAV, avec leurs réglages, et charger ses propres samples
- Écran OLED 2,42" 128 × 64, 9 encodeurs, 1 potentiomètre de volume, 27 touches tactiles, aucune LED

| Dossier | Contenu |
|---|---|
| `simulateur/` | L'instrument jouable dans un navigateur : ouvrir `index.html`. `dsp.js` et `presets.js` sont les sources du son et des presets, déjà incluses dans la page |
| [`cartes/`](cartes/LISEZMOI.md) | Schéma, façade et carte principale (KiCad 7), listes de composants, générateur Python |
| [`firmware/`](firmware/LISEZMOI.md) | L'instrument pour la Daisy Seed3 : même moteur et mêmes gestes que le simulateur |
| [`firmware-test/`](firmware-test/LISEZMOI.md) | Firmware de test pour la Daisy seule, avec l'écran, puis avec les cartes |
| [`boitier/`](boitier/LISEZMOI.md) | Boîtier imprimé en 3D : 3MF, STL, STEP et sources |
| `liste-de-pieces.csv` | Pièces et prix estimés, sans livraison ni taxes |

## Statut : prototype, **ne pas commander encore**

Rien n'a été fabriqué ni monté. Le simulateur passe ses tests, mais le son est à juger à l'oreille. Il y a un **firmware de test** (écran, son, mémoire, commandes), pas encore essayé sur une vraie Daisy. Le **firmware de l'instrument** est écrit aussi (version 0.3 : boucle gardée sans courant, fichiers sur microSD), mais il n'a pas encore tourné sur une vraie Daisy non plus.

Avant de commander les cartes :

1. Mesurer l'épaisseur de l'écran et la longueur de sa prise (si elle fait 14 mm, il reste environ 1,4 mm avec un support).
2. Mesurer un jack reçu.
3. Essayer la Daisy avec l'écran, avec `firmware-test/`.
4. Ensuite seulement, exporter les fichiers de fabrication JLCPCB.
