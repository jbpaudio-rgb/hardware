# Little Moon

Petit synthé analogique tout-en-un façon mini Minimoog : 3 VCO, mixeur, filtre ladder, VCA, déjà patché, sans clavier, joué en MIDI. Un RP2040 convertit le MIDI en tensions (notes, gate, glide, LFO, accordage automatique). Façade en PCB noir aux accents dorés, sortie LINE OUT en jack 6,35 mm, alimentation USB-C (≥ 1,5 A), boîtier imprimé en 3D.

## État

| Élément | Révision | État |
| --- | --- | --- |
| Schéma | 0.9 | vérifié (441 connexions, carte = schéma), cœur analogique simulé en SPICE |
| Carte principale | 0.9 | routée, 0 connexion manquante, 0 erreur cuivre, prête pour JLCPCB |
| Carte arrière (USB-C, MIDI, LINE OUT, LEARN) | 0.9 | routée, prête pour JLCPCB |
| Façade | 0.2 | trou de la LED MIDI recentré, alignement vérifié avec la carte principale |
| Boîtier imprimé | — | **pas encore vérifié** contre les cartes (voir les cotes dans `fabrication/LISEZMOI.md`) |

Rien n'a encore été monté : c'est un premier prototype. Commander un petit lot.

## Contenu

| Dossier / fichier | Quoi |
| --- | --- |
| [`fabrication/`](fabrication/LISEZMOI.md) | Gerbers, BOM et CPL JLCPCB des 3 cartes, pièces à souder soi-même, fichiers KiCad, aperçus, notes de montage et cotes pour le boîtier |
| [`schema/`](schema/LISEZMOI.md) | Schéma KiCad complet (une feuille par section), PDF, BOM, netlist |
| [`facade/`](facade/LISEZMOI.md) | Générateur de la façade (`genpanel.py`), position des commandes, aperçu |
| [`VERIFICATION.md`](VERIFICATION.md) | Ce qui a été vérifié et corrigé |
| [`SIMULATION.md`](SIMULATION.md) | Résultats des simulations SPICE (VCO, VCA, VCF, sortie) |

Les scripts des dossiers `outils/` sont ceux qui ont servi à générer et vérifier le projet ; leurs chemins pointent vers l'espace de travail d'origine.

## Prochaines étapes

1. Vérifier le modèle 3D du boîtier contre les cotes de `fabrication/LISEZMOI.md`.
2. Commander le prototype chez JLCPCB (carte principale et carte arrière assemblées, façade nue).
3. Souder les pièces manuelles, vérifier les alimentations, régler les ajustables et accorder les VCO.
