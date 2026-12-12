# Polycraft : carte voix (2 voix) v1

Le Polycraft utilise 3 exemplaires identiques de cette carte pour ses 6 voix. Elle reçoit le son brut de chaque voix et ses tensions de contrôle depuis la carte principale (Teensy 4.1), par une nappe IDC à 20 broches. Elle renvoie la sortie de chaque voix sur la même nappe.

## Une voix
- **Filtre** : 12 dB/octave, à variable d'état (KHN), autour d'une SSI2164.
  - Cellules 1 et 2 : les deux intégrateurs (30 kΩ, 2,7 nF).
  - Cellule 3 : l'amortissement, donc la résonance.
  - Cellule 4 : le VCA de la voix.
- **Sélecteur LP/BP** : un DG419 choisit le passe-bas (logique 0) ou le passe-bande (logique 1).
- **Zeners** : deux 2V7 tête-bêche dans la contre-réaction du sommateur limitent l'amplitude quand le filtre auto-oscille.
- **SSI2164 en classe A** : 11 kΩ entre MODE et +12 V, soit environ 1 mA.
- **Amplis op** : U1/U2 (TL074) pour le filtre de chaque voix. U3 pour les convertisseurs courant-tension des sorties et les mises à l'échelle du cutoff. U4 pour les mises à l'échelle des VCA et de la résonance.

Simulation : `../../simulation/`. Avec 0 à 5 V du DAC, le cutoff va de 21 Hz à 27 kHz. La résonance va de Q = 0,5 jusqu'à l'auto-oscillation.

## Tensions de contrôle (0 à 5 V depuis le DAC de la carte principale)
| Entrée | Tension de contrôle SSI2164 | Remarque |
|---|---|---|
| CUT_A / CUT_B | 1,35 − 0,40 × V | plus de tension = filtre plus ouvert |
| VCA_A / VCA_B | 3,3 − 0,665 × V | 0 V = voix coupée, 5 V = gain 1 |
| RES (commune) | 1,5 − 0,34 × V | le Teensy envoie 5 V − RES : 0 V = résonance maximale |
| LPBP | logique 3,3 V | 0 = LP, 1 = BP, pour les 2 voix |

## Nappe J1 (IDC 2×10)
| Broche | Signal | Broche | Signal |
|---|---|---|---|
| 1, 2 | +12 V | 11 | AUD_B (son de la voix B) |
| 3, 4, 8, 10, 12 | GND | 13 / 14 | CUT_A / CUT_B |
| 5, 6 | −12 V | 15 / 16 | VCA_A / VCA_B |
| 7 | +5 V (logique du DG419) | 17 | RES |
| 9 | AUD_A (son de la voix A) | 18 | LPBP |
| | | 19 / 20 | OUT_A / OUT_B |

## Carte
- 120 × 80 mm, 4 couches : In1 = GND, In2 = +12 V. Le −12 V et le +5 V passent en pistes larges.
- 4 trous M3 dans les coins.
- Entièrement routée. Dans mes vérifications, il n'y a aucune connexion manquante ni erreur d'isolation. Le DRC de KiCad 7 ne signale que des avertissements de sérigraphie.

## À faire avant de commander
1. **SSI2164** : vérifier dans le compte JLCPCB si la pièce C9900088938 est en stock.
   - Si oui : tout est posé par JLCPCB.
   - Si non : retirer U5 et U6 du BOM et les souder à la main. Le boîtier SOIC-16 se soude bien au fer.
2. **Passifs** : le BOM n'a pas de numéro LCSC pour les résistances et les condensateurs. L'outil BOM de JLCPCB les propose automatiquement à partir de la valeur et du boîtier : résistances 1 % en 0603, C0G pour 2,7 nF, 100 pF et 10 nF.
3. **J1** : choisir un connecteur IDC 2×10 avec détrompeur (box header), traversant, au pas de 2,54 mm.
4. **Brochage SSI2164** : comparer au brochage de la fiche technique officielle. Celle-ci n'est pas cohérente partout sur la numérotation des cellules. Le schéma suit le tableau des broches : 2 = IIN1, 3 = VC1, 4 = IOUT1…
5. Ouvrir le projet dans KiCad, appuyer sur **B** pour remplir les zones, puis lancer le DRC.

## Fichiers
- `polycraft-voix.kicad_pro`, `.kicad_sch`, `.kicad_pcb` : le projet KiCad.
- `polycraft-voix-schema.pdf` : le schéma en PDF.
- `polycraft-voix-preview.png` : un aperçu du routage.
- `polycraft-voix-gerbers-jlcpcb.zip` : les Gerbers et les fichiers de perçage.
- `jlcpcb-bom.csv`, `jlcpcb-cpl.csv` : la liste des pièces et le placement pour l'assemblage JLCPCB.
- `generateur/` : les scripts Python qui produisent la carte, repris de ceux du Sinecraft.
  - `design.py` : les pièces et les signaux.
  - Le reste : placement, routage avec Freerouting 1.9, vérifications et fichiers JLCPCB.
