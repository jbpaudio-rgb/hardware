# Granular unit : boîtier imprimé

- `a-imprimer-plate-1.3mf`, `a-imprimer-plate-2.3mf` : les pièces déjà disposées, pour un plateau de 256 × 256 mm
- `stl/` : chaque pièce seule
- `ensemble.step` : la machine complète, avec cartes et composants, pour un logiciel de CAO
- `source/` : le modèle Partdown et les étapes de montage

| Pièce | Quantité | Couleur |
|---|---|---|
| coque | 1 | noir |
| entretoise | 4 | noir |
| appui | 13 | noir |
| porte_switch | 1 | noir |
| bouton | 9 | blanc |
| bouton_volume | 1 | blanc |
| glissiere (POWER) | 1 | blanc |

La façade est la carte électronique elle-même : elle ne s'imprime pas.

**Imprimé nulle part pour l'instant.** Le modèle ne montre aucune collision au repos, et la façade plierait d'environ 0,16 mm sous le doigt (calcul). À vérifier sur les vraies pièces : l'écran, les jacks et le petit câble.
