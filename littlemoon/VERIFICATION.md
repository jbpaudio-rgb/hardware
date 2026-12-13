# Little Moon : vérification (6 déc. 2026, schéma rev 0.9)

## Connexions
- Carte principale et carte arrière comparées au schéma, pastille par pastille : 438 nets, 0 différence, 0 pastille non connectée, 0 erreur de cuivre.
- Nappe 16 broches : mêmes nets des deux côtés (J2 principale, sous la carte, et J3 arrière).
- Bogue corrigé : bouton BOOT (les 2 contacts étaient sur QSS_B) ; pastille 2 maintenant à la masse.

## Brochages vérifiés sur les fiches techniques
MT3608, BC847DS, H11L1, L78M12 (DPAK), MC79M12 (DPAK onsemi : 1 masse, 2 entrée, 3 sortie), MMBFJ112 (grille sur la broche 3),
interrupteurs WAVE (DPDT ON-ON-ON câblé en SP3T avec un pont 3-5 : centre = 2-3/5-4, conforme au standard).
Référence de l'interrupteur WAVE : 2MD6T1B1M2QES (ON-ON-ON), et non 2MD3 (ON-OFF-ON).

## Réglé dans la rev 0.7
1. Connecteur de nappe J2 : passé sous la carte principale (barrette 2×8 simple), il ne touche plus la façade. Brochage de la nappe permuté par paires, carte arrière re-routée.
2. Pièces prises dans la bibliothèque JLCPCB : NE5532 (au lieu du NJM4556A), Neutrik NMJ6HCD2 (LINE OUT), C&K PTS645VK392LFS (LEARN). Tous les numéros LCSC sont dans les BOM.

## Réglé dans la rev 0.8 (coût JLCPCB)
Références Extended réduites de 72 à 54 : équivalents Preferred (BC847B, BAT54S, BZT52), TL062 → TL072, 562 → 560, 23k7 → 24k, 15k/10k du DAC en 1 % (calibré dans le firmware), BOOT non posé, pièces traversantes soudées à la main. Cartes revérifiées : 0 différence avec le schéma, 0 connexion manquante, 0 erreur de cuivre.

## Réglé dans la rev 0.9 (simulation SPICE, détails dans SIMULATION.md)
- VCO : remise à zéro qui pouvait se bloquer (plus de son) et décharge incomplète du condensateur : 3 pièces ajoutées par VCO, JFET rebranché, routage local refait.
- Échelle de hauteur décalée de −4 V (le DAC ne descend pas sous 0 V).
- Sinus non monté (ajustable qui chauffait, sortie inutilisée).
- Façade rev 0.2 : trou de la LED MIDI recentré (+1,27 mm).
- « Toc » du VCA et offset du VCF supprimés (R227, C59, R387).
Cartes revérifiées : 0 différence avec le schéma (441 nets), 0 connexion manquante, 0 erreur de cuivre.

## À souder à la main (absents de la bibliothèque JLCPCB)
Toutes les pièces traversantes (potentiomètres, rotatifs, 6 inverseurs, barrette et embase de nappe, jack LINE OUT, bouton LEARN, LED) et 3 résistances tempco 0603 : voir les fichiers `cartes/*-A-SOUDER-SOI-MEME.csv`.

## À surveiller au premier montage
- L78M12 : 15 V vers 12 V laisse 3 V pour une chute de tension minimale de 2 V, donc seulement 1 V de marge. Mesurer le +15 V sous charge.
- Hauteurs des potentiomètres, interrupteurs et commutateurs rotatifs par rapport à la façade : mesurer les pièces reçues avant d'imprimer le boîtier.
- Bouton LEARN : sa tige dépasse 2 mm de moins qu'avant ; vérifier l'épaisseur de la paroi sur le modèle 3D (ou ajouter un petit poussoir imprimé).
- Rotation des pièces dans l'aperçu JLCPCB avant de valider la commande.
- Potentiomètres : acheter des Alpha RV09 et en mesurer un (broches à 7,0 mm de l'axe ?) avant de commander ; couper les 2 pattes de fixation.
- Alimentation : ≈ 0,9 A sous 5 V → port USB-C 1,5 A minimum.
- Firmware : prévoir une calibration du gain du DAC (résistances 1 %) et l'entrée en mode BOOT par picotool (bouton non posé).
