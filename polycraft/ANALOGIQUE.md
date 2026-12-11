# Polycraft v2 : 6 voix entièrement analogiques

Le son du Polycraft devient 100 % analogique : chaque voix a son propre VCO AS3340, deux enveloppes AS3310, son mélangeur de formes d'onde, son filtre et son VCA. Le Teensy ne produit plus de son. Il garde le rôle de cerveau : attribution des voix, tensions de hauteur, LFO, DRIFT, glide et accordage automatique. Le boîtier et le clavier ne changent pas. La façade gauche ne change pas ; la façade droite gagne 2 potentiomètres.

> Statut : plan d'architecture, décidé le 2026-12-11. Rien n'est encore dessiné en KiCad pour la v2. **Ne pas commander les cartes voix et principale v1.** Les cartes façade et clavier v1 restent valables.

## Décisions

| Sujet | Choix |
|---|---|
| Oscillateur | 1 VCO AS3340 par voix (circuit [Polymoon](../polymoon/README.md)) |
| Enveloppes | 2 AS3310 par voix, toutes deux ADSR complètes : ENV MOD (filtre) et ENV (ampli) |
| Filtre et VCA | Ceux de la carte voix v1 (SSI2164, LP/BP), conservés tels quels |
| Section MIX | Dose dent de scie, triangle et pulse du même VCO. Plus de sinus (le 3340 n'en a pas) |
| Cartes voix | Nouvelle carte voix v2, 2 voix par carte, 3 cartes |
| Boîtier, clavier | Inchangés |
| Façades | Gauche inchangée (fonctions revues). Droite : +2 pots pour l'ENV MOD ADSR |

## Une voix v2

```
PITCH (DAC) ──► AS3340 ──┬─ SAW ──► VCA mix ─┐
                         ├─ TRI ──► VCA mix ─┼─► Σ ──► filtre SSI2164 (LP/BP) ──► VCA SSI2164 ──► sortie voix
PWM (DAC) ─────────────► ├─ PULSE ► VCA mix ─┘          ▲                          ▲
                         └─ PULSE ─► détection de fréquence → Teensy (accordage)    │
GATE ──► AS3310 filtre ──► VCA « ENV AMT » ──► Σ cutoff ◄── CUT (DAC, inclut LFO et suivi de clavier)
GATE ──► AS3310 ampli ──────────────────────────► Σ commande VCA ◄── VEL (DAC, vélocité)
```

- **VCO :** circuit Polymoon, en +12 V / −5 V (79L05 sur chaque carte). La hauteur arrive du DAC (0 à 5 V, soit 5 octaves) par la résistance 100k de la broche 15.
- **Mélangeur :** une SSI2164 de plus par voix. Les cellules 1 à 3 dosent SAW, TRI et PULSE (MIX 1 à 3). La cellule 4 dose l'enveloppe du filtre (ENV AMT).
- **Enveloppe du filtre (ENV MOD) :** AS3310 en ADSR complète, avec ses propres A, D, S et R sur la façade.
- **Enveloppe d'ampli :** AS3310 complète (A, D, S, R). Sa sortie 0 à 5 V va à l'entrée VCA de la carte voix v1 (prévue pour 0 à 5 V).
- **Vélocité :** l'ancien canal VCA du DAC devient VEL. Il s'ajoute à la commande du VCA SSI2164, qui est en dB : ajouter une tension revient à multiplier le gain.
- **Accordage automatique :** la sortie pulse passe par un diviseur vers une broche du Teensy, qui mesure la fréquence de chaque VCO au démarrage et corrige sa table de hauteur.

Note de son : la commande de la SSI2164 est exponentielle (en dB). L'enveloppe linéaire de l'AS3310 donnera donc une attaque et une chute « nerveuses », typiques des synthés à VCA exponentiel. À écouter au prototype.

## Tensions de contrôle

Toutes viennent des DAC8568 (0 à 5 V) de la carte principale. Les tensions communes sont tamponnées une seule fois puis partagées par les 6 voix. Les entrées de temps des AS3310 sont faites pour être reliées entre puces.

| Type | Signaux | Nombre |
|---|---|---|
| Par voix | PITCH, CUT, VEL | 18 |
| Par voix (logique) | GATE | 6 sorties du Teensy |
| Par voix (retour) | TUNE (fréquence du VCO) | 6 entrées du Teensy |
| Communes | RES, LPBP (logique), MIX SAW, MIX TRI, MIX PULSE, PWM, ENV AMT, AMP A, AMP D, AMP S, AMP R, FLT A, FLT D, FLT S, FLT R, SPREAD, VOL | 16 analogiques + 1 logique |
| **Total DAC** | | **34 canaux = 5 × DAC8568** (2 aujourd'hui), 6 canaux libres |

Mise à l'échelle des temps : les AS3310 attendent 0 à −240 mV. Un étage inverseur avec diviseur (gain ≈ −0,048) par tension commune, sur la carte principale.

## Ce qui change par carte

| Carte | Changement |
|---|---|
| **Voix → v2** | Ajout par voix : AS3340, 2 × AS3310, 1 SSI2164 de mélange, détection pulse. Retrait des entrées audio venant des DAC. Nappe 2×10 → **2×20**. Probablement plus grande que 120 × 80 mm |
| **Principale → v2** | Retrait des 3 PCM5102A. Passage à 5 DAC8568. Ajout des tampons de tensions communes, des 6 GATE et des 6 entrées TUNE. 3 nappes 2×20 |
| **Alimentation** | Environ 40 mA par rail et par voix, soit environ 250 mA sur chaque rail pour 6 voix, plus le reste. Le TEN 10-1223 (≈ 330 mA par rail) devient juste : passer à un module 15 ou 20 W de même format |
| Façade gauche | Aucun changement de carte. Nouvelles fonctions dans le firmware et nouvelles inscriptions sur la plaque |
| **Façade droite → v2** | Ajout de 2 potentiomètres S et R pour ENV MOD, sur les canaux 12 et 13 du 74HC4067 (libres). Plaque à repercer pour ces 2 pots |
| Clavier | Aucun changement |

## Nouvelles fonctions des contrôles (proposition à valider)

Sur la façade gauche, seul le rôle de certains contrôles change :

| Contrôle | v1 | v2 proposé |
|---|---|---|
| RV1, RV2 | LFO FREQ, LFO AMT | inchangés |
| RV3 | VCO MOD | inchangé (LFO → hauteur) |
| RV4 | VCO SUB | PW (largeur de pulse) |
| RV5 | VCO2 TUNE | FINE (accord fin général) |
| RV6 | VCO3 SHAPE | GLIDE |
| RV7 | VCO3 TUNE | DETUNE (léger écart entre voix) |
| RV8 à RV10 | MIX 1, 2, 3 | SAW, TRI, PULSE |
| SW3 | VCO1 onde | OCT du VCO (−1 / 0 / +1) |
| SW4 | VCO2 onde | source de PWM (manuel / LFO / ENV) |
| SW5, SW6 | VCO2 OCT, VCO3 OCT | libres (à décider) |
| Façade droite, VCF | A et D de l'enveloppe du filtre | ENV MOD complète : A, D, + S et R (nouveaux pots) |
| Façade droite, autres | ENV, MASTER, DRIFT, SPREAD | inchangés |

## Budget des puces spéciales

| Puce | Par voix | 6 voix |
|---|---|---|
| AS3340 | 1 | 6 |
| AS3310 | 2 | 12 |
| SSI2164 | 2 (filtre/VCA existante + mélange) | 12 |

Compte environ 250 $ de puces spéciales pour les 6 voix, en plus du reste.

## Étapes

1. Prototype d'**une** voix v2 (Polymoon + mélangeur + filtre v1), pour valider le VCA exponentiel, l'ENV AMT et l'accordage. **Carte routée : [`cartes/voix-proto/`](cartes/voix-proto/LISEZMOI.md).**
2. Carte voix v2 en KiCad (générateur dans `cartes/voix/generateur/`).
3. Carte principale v2.
4. Firmware Teensy : tensions de hauteur, accordage automatique, nouvelles fonctions de façade.
5. Nouvelle plaque de façade (inscriptions seulement).
