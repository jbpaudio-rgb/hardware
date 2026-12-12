# Polycraft : façade droite v1

Carte de 282 × 114 mm, 4 couches (In1 GND, In2 +3V3). Elle porte les sections **VCF**, **ENV** et **MASTER**, ainsi que les 6 LED de voix. Elle n'a pas de processeur : le RP2040 de la façade gauche la lit par la nappe J1 (IDC 2×7, même brochage que J5 sur la carte gauche).

- 12 potentiomètres → 74HC4067 (U1) → MUXR. Le filtre RC et l'ADC1 sont sur la carte gauche.
  - Canaux 0 à 11 : CUTOFF, RES, ENV AMT, A et D du filtre, A, D, S et R de l'enveloppe, VOLUME, DRIFT, SPREAD.
- 3 inverseurs → 74HC165 (U2), avec des pull-ups de 10 k et les contacts à GND.
  - D0/D1 : type de filtre
  - D2/D3 : POLY/UNI
  - D4/D5 : octave du clavier
  - D6/D7 : à 1
- 6 LED de 3 mm ← 74HC595 (U3), à travers des résistances de 330 Ω.
  - Les deux registres partagent la même horloge. Le firmware envoie l'octet des LED et lit l'octet des inverseurs pendant les mêmes 8 coups d'horloge, puis donne une impulsion sur LED_RCLK.

## Fichiers
Mêmes fichiers que pour la façade gauche : projet KiCad, schéma PDF, Gerbers, BOM, CPL et `generateur/`.

## À vérifier avant commande
- La hauteur des potentiomètres, des inverseurs et des LED par rapport à la façade.
- La position des trous de fixation.
