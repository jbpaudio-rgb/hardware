# PolyProto : cartes électroniques v1

Deux cartes en sandwich, comme le Little Moon :

| Dossier | Carte |
|---|---|
| `facade/` | PCB de façade 204 × 147,6 mm, 2 couches, sans composant : trous, fenêtre de l'écran, inscriptions. Noir, tout en sérigraphie blanche (aucun cuivre visible). |
| `principale/` | Carte principale 198 × 141,6 mm, 2 couches, juste sous la façade : 19 potentiomètres, 6 boutons, écran, Daisy Seed (dessous), mux, MIDI, sortie audio. |

**Ce sont les potentiomètres qui tiennent la façade** : les 19 Alps RK09L ont une bague filetée M9, et leur écrou serre la façade contre le haut de leur corps. Plus d'entretoises ni de trous en plein milieu de la façade. La façade se visse au boîtier par ses 4 coins ; la carte principale a une encoche à chaque coin pour laisser passer ces vis.

## Commande chez JLCPCB

**Façade** : `polyproto-facade-gerbers-jlcpcb.zip`, 2 couches, 1,6 mm, **vernis noir, sérigraphie blanche**. Aucun cuivre n'est visible, donc la finition ne change rien au look : prendre la moins chère (HASL sans plomb conseillé, rien n'est soudé dessus). Pas d'assemblage.

**Carte principale** : `polyproto-main-gerbers-jlcpcb.zip` + `jlcpcb-bom-main.csv` + `jlcpcb-cpl-main.csv`, 2 couches, 1,6 mm, assemblage standard. **Tout arrive soudé**, pièces traversantes comprises :

| Pièce | Repères | LCSC |
|---|---|---|
| Alps RK09L1140A5L, 10 kΩ linéaire, bague M9 × 0,75 de 5 mm, axe plat de 15 mm (écrou et rondelle fournis) | RV1 à RV19 | C7419101 |
| Bouton 6 × 6 mm, tige de 13 mm (Kinghelm KH-6X6X13H-TJ) | SW1 à SW6 | C2837523 |
| Barrette femelle 1×20, 8,5 mm, **sous la carte** (pour la Seed) | J4, J5 | C5224030 |
| Barrette mâle 1×4 (écran) | J1 | C5116483 |
| CD74HC4067SM96 (mux, SSOP-24) | U1 | C98457 |
| H11L1SR2M (optocoupleur MIDI, CMS) | U2 | C20082 |
| JST PH 3 et 2 broches, verticaux | J2, J3 | C131339, C131337 |
| Résistances, condensateurs, 1N4148W | R1 à R3, C1 à C3, D1 | pièces de base |

Si une pièce est en rupture, l'outil de JLCPCB propose un équivalent ; pour les potentiomètres, tout **RK09L1140** vertical 10 kΩ linéaire (B) a le même boîtier, par exemple RK09L1140A2U (C470448), identique mais avec un axe de 20 mm. Attention : chez JLCPCB, choisir la référence **C7419101** (stock LCSC) et non C7545729, qui est à 0.

**Assemblage des deux faces** : J4 et J5 (les barrettes de la Seed) sont **sous** la carte, tout le reste dessus. JLCPCB propose « both sides » ; le prototype v1 a été commandé en **« Top side only »** : J4 et J5 se soudent à la main (2 × 20 points), avec des barrettes femelles 1×20 de 8,5 mm (Sullins PPTC201LFBN-RC, DigiKey S7018-ND, ou LCSC C5224030). Voir [`../COMMANDE.md`](../COMMANDE.md).

La Seed elle-même s'achète chez Electrosmith et s'enfiche dans J4 / J5, USB-C vers l'arrière (indiqué au dos de la carte).

## Empilage

- Façade → carte principale : la façade (trous de 9,5 mm) se pose directement sur le corps des potentiomètres (7,45 mm de haut), puis un écrou M9 et sa rondelle par potentiomètre, serrés à la main plus un petit quart de tour. Le filet dépasse d'environ 3,4 mm (assez pour la rondelle et l'écrou) et l'axe d'environ 13 mm au-dessus de la façade : prendre des boutons pour axe plat de 6 mm avec une jupe qui couvre l'écrou (jupe d'au moins 12 mm de diamètre intérieur). Si l'écrou mord trop peu, on peut se passer de la rondelle.
- Boutons : la tige de 13 mm dépasse d'environ 4 mm, avant les capuchons ronds de 7 mm.
- Écran OLED 0,96" I2C blanc (SSD1306) : sur la barrette J1 (GND, VCC, SCL, SDA), même ordre que le module choisi. Le verre doit arriver juste sous la fenêtre : prévoir une entretoise d'environ 2,5 mm sous le module selon la barrette utilisée.
- Daisy Seed 3 : sous la carte sur J4 / J5, dans la colonne de gauche (sous l'écran et la croix), **prise USB-C au bord arrière de la carte** : elle sort directement par une découpe du mur arrière, sans rallonge. Centre de la prise à 44,6 mm du bord gauche de la façade, sous la carte principale ; la carte suit la pente du boîtier, donc prévoir une découpe d'environ 13 × 9 mm (un peu plus haute que la prise) et un mur aminci à 2 mm autour pour que la fiche entre à fond.

## Câbles vers le panneau arrière

| Connecteur | Vers | Broches |
|---|---|---|
| J2 (JST PH 3) | jack MIDI IN 3,5 mm TRS | 1 pointe, 2 bague, 3 corps |
| J3 (JST PH 2) | jack LINE OUT 6,35 mm | 1 signal, 2 masse |

## Vérifications faites

- Carte principale : **0 erreur, 0 pastille non connectée**, 531 segments de piste et 20 vias tracés par Freerouting 1.9, plan de masse sur les deux faces.
- Le contrôle (DRC) signale aussi les bibliothèques d'empreintes absentes de ma configuration : dans ton KiCad, les bibliothèques standard sont déjà là ; toutes les empreintes viennent des bibliothèques standard de KiCad.
- Façade : 0 erreur au contrôle (DRC).

## À vérifier

1. **Écart entre les rangées de la Seed 3** : 15,24 mm prévu (brochage déjà vérifié sur la fiche daisy.audio).
2. Dans l'aperçu de placement de JLCPCB : la rotation du H11L1 (U2), du mux (U1) et des barrettes J4 / J5 posées dessous.

## Fichiers

- `polyproto-*.kicad_pcb`, `.kicad_pro`, `polyproto-main.kicad_sch` : les projets KiCad 7 (le schéma est tiré de la carte routée, une étiquette par broche).
- `main-schema.pdf`, `facade-apercu.png`, `main-apercu.png` : aperçus.
- `main.dsn`, `main.ses` : l'échange avec Freerouting.
- `generateur/` : les scripts Python (API pcbnew de KiCad 7) qui produisent les deux cartes : `python3 gen.py facade`, `gen.py main-place`, Freerouting, `gen.py main-import`, `sch.py`.
