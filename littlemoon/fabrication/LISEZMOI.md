# ocTavio LITTLE MOON — cartes (prototype) : principale rev 0.4, arrière rev 0.4, schéma rev 0.9

## Contenu
| Fichier | Quoi |
|---|---|
| `carte-principale-gerber-JLCPCB.zip` | Carte principale : 4 couches, 216 × 115 mm, coins entaillés (vis de façade) |
| `carte-principale-BOM-JLCPCB.csv` / `-CPL-JLCPCB.csv` | 611 pièces de surface posées par JLCPCB (21 pièces du sinus non montées), **numéros LCSC remplis** (bibliothèque JLCPCB du 6 déc. 2026) |
| `carte-principale-A-SOUDER-SOI-MEME.csv` | 32 pièces à souder à la main (toutes traversantes, sauf 3 résistances 0603) |
| `carte-arriere-gerber-JLCPCB.zip` (+ BOM / CPL / A-SOUDER) | Carte entrées / sorties 2 couches 104 × 42 mm, à plat au fond sur 3 entretoises M3 (~16 mm) : JLCPCB pose USB-C, MIDI IN et la protection ; LINE OUT, LEARN et l'embase à la main |
| `*.kicad_pcb` | Les deux cartes, KiCad 7 / 8 |
| `apercu-*.png` | Aperçus |
| `outils/` | Scripts de placement, routage (Freerouting), export et choix des pièces JLCPCB |

## Ce qui change dans cette version
- **Barrette de nappe J2 passée sous la carte principale** (barrette 2×8 non blindée, 2,5 mm de plastique) : elle ne touche plus la façade. Les deux rangées sont inversées par le retournement, donc le brochage de la nappe a été permuté par paires (schéma rev 0.7) et la carte arrière re-routée. La nappe reste une nappe IDC 16 fils standard, broche 1 sur broche 1.
- **LINE OUT : Neutrik NMJ6HCD2** (en stock JLCPCB, même boîtier que le NMJ4HCD2 ; la bague est reliée à la masse).
- **LEARN : C&K PTS645VK392LFS** (même empreinte ; tige de 3,85 mm au lieu de 5,85 mm, donc elle dépasse 2 mm de moins de la paroi).
- **NE5532** à la place du NJM4556A (le NJM4556 n'existe chez JLCPCB qu'en boîtier DMP-8, plus large que l'empreinte SOIC-8).
- Toutes les lignes de BOM ont un numéro LCSC : tolérances respectées (0,1 % là où le schéma le demande), condensateurs C0G pour les petites valeurs, tension ≥ 25 V (≥ 50 V quand le schéma le demande).

## Rev 0.9 : corrections trouvées par la simulation SPICE (voir SIMULATION.md)
- VCO ×3 : la remise à zéro pouvait se bloquer (rampe collée à +10 V, plus de son). Ajout par VCO de 10k + 100p + 330p (réaction positive du comparateur) et JFET branché directement sur le condensateur d'intégration. Routage local refait.
- Échelle RANGE décalée de −4 V (R1/R53/R105 = 14k, R48/R100/R152 = 1k) : DAC à 0 V = ~13 Hz en 8', 1,6 V = 263 Hz (do 4).
- Circuit du sinus non monté (sortie inutilisée) : supprime 3 × 24 mA et un ajustable qui chauffait au-delà de sa puissance.
- Sortie du VCF : R227 1k et C59 22u → plus de « toc » d'enveloppe à l'entrée du VCA.
- VCF : R387 220k équilibre l'échelle → plus d'offset DC qui bouge avec le CUTOFF.

## Rev 0.8 : moins de références « Extended » (72 → 53)
JLCPCB facture des frais de chargement (≈ 3 $) par référence Extended et par commande. Changements :
- Équivalents « Preferred » sans frais : BC847B, BAT54S, BZT52C5V1, BZT52C8V2.
- TL062 → TL072 (Basic, même brochage, ~1 mA de plus par ampli, sur 2 boîtiers seulement).
- 562 Ω → 560 Ω (−0,4 %), 23k7 → 24k (+1,3 %, polarisation de l'expo du VCA).
- 15k / 10k 0,1 % du tampon ×2,5 du DAC → 1 % : le gain est calibré dans le firmware.
- Les deux 14k en 0805 passent en 0603 (même référence que les 14k du VCO).
- Bouton BOOT non posé : un RP2040 neuf démarre tout seul en mode USB, et picotool peut le relancer ensuite. Les pastilles restent si besoin.
- Toutes les pièces traversantes sont à souder à la main (chacune aurait été une référence Extended de plus).
Ce qui reste Extended (50 + 3) : les circuits intégrés, transistors et régulateurs sans équivalent Basic, les 5 ajustables, 5 condensateurs C0G, et les résistances de précision des VCO, du VCF et du VCA (valeurs E96 ou 0,1 % qui fixent l'accord et le gain : je ne les ai pas arrondies).

## Ce que JLCPCB pose
- **Carte principale, dessous** : les 611 pièces de surface (sauf BOOT et le circuit du sinus). Assemblage d'une seule face.
- **Carte arrière, dessus** : USB-C, MIDI IN (PJ-320D), protection ESD, résistances, condensateur.

## À souder soi-même
| Quoi | Qté | Où l'acheter |
|---|---|---|
| Potentiomètres Alpha **RV09AF-40** 9 mm vertical, axe moleté T18 : B10k ×10, B100k ×4, A1M ×4, A10k ×1 — **couper les 2 pattes de fixation** (trous trop petits) ; mesurer une pièce avant de commander (voir plus bas) | 19 | Thonk |
| Commutateur rotatif Alpha SR16 (RANGE) | 2 | Thonk |
| Inverseur Dailywell 2MD6T1B1M2QES (DPDT ON-ON-ON, WAVE) | 3 | Tayda (A-7695) |
| Inverseurs Dailywell 2MS1T1B1M2QES (OSC 3, MOD TO) et 2MD1T1B1M2QES (DECAY) | 3 | LCSC C908280 / C908282, Tayda |
| Barrette 2×8 2,54 mm (J2, **soudée sous la carte**) et embase IDC 2×8 (J3, carte arrière) | 2 | LCSC C68234 / C492443 |
| Jack 6,35 mm Neutrik NMJ6HCD2 (LINE OUT) et bouton C&K PTS645VK392LFS (LEARN) | 2 | LCSC C368502 / C285519 |
| Résistance tempco 1k +3300 ppm/K, 0603 | 3 | Digi-Key / Mouser (ex. Panasonic ERA-S33J102V) |
| LED 3 mm orange + entretoise à la bonne hauteur | 1 | n'importe où |
| Nappe IDC 16 fils ~12 cm | 1 | n'importe où |

Le service « Global Sourcing » de JLCPCB peut acheter des pièces chez Mouser / Digi-Key, mais elles ne se combinent qu'avec des pièces envoyées par le client, pas avec la bibliothèque JLCPCB dans la même commande.

## Autres remarques de coût
- LM13700 (C1346265) : petit stock (≈ 60) ; variante C174050 (LM13700MX/NOPB) si épuisé.

## État (contrôle KiCad)
- Les deux cartes : **0 connexion manquante, 0 erreur de cuivre**, identiques au schéma pastille par pastille (438 nets).
- Restent : avertissements de sérigraphie, et quelques retours thermiques à une seule branche sur des pastilles de masse déjà reliées.

## Commande JLCPCB
- Carte principale : 4 couches, 1,6 mm, assemblage **face « Bottom » seulement**, « PCBA Type : Standard ».
- **Vérifier la rotation des pièces dans l'aperçu JLC** (CPL généré depuis KiCad ; corriger au besoin les SOT-23, SOIC et DPAK dans l'outil en ligne).
- Vérifier dans l'aperçu que le PJ-320D (C431535) et l'USB-C (C165948) tombent bien sur leurs pastilles.

## Consommation (rev 0.9)
Environ 130 mA sur le +12 V et 125 mA sur le −12 V (valeurs typiques), soit ≈ 0,9 A sous 5 V après l'élévateur et les régulateurs.
Il faut un port USB-C qui annonce 1,5 A ou plus (la plupart des portables récents) ; un port USB-A (0,5 / 0,9 A) ne suffira pas. Le RP2040 lit l'annonce du port (CC_SENSE) : le firmware peut avertir.

## À vérifier au montage
- **Potentiomètres** : l'empreinte place les 3 broches à 7,0 mm de l'axe (Alpha RV09). Le modèle Alpha RD901F (Tayda) les a à 7,5 mm : avec lui, l'axe tomberait 0,5 mm à côté du trou de façade. Acheter les pots RV09 et en mesurer un avant de commander.
- Trou des commutateurs RANGE et empreinte du SR16 : approximation, à mesurer sur la pièce reçue.
- Distance carte–façade : fixée par les potentiomètres Alpha 9 mm ; les inverseurs Dailywell et les rotatifs doivent arriver au même niveau.
- Le cœur analogique a été simulé en SPICE (voir SIMULATION.md), mais rien n'a encore été monté : c'est un premier prototype.

## Vérification mécanique façade ↔ carte principale (11 déc. 2026)
- **Alignement** : les 28 commandes (19 pots, 2 RANGE, 6 inverseurs, LED) tombent à moins de 0,01 mm de leur trou de façade. La carte principale (216 × 115 mm) est centrée derrière la façade (220 × 120 mm) ; ses coins entaillés de 10 × 10 mm laissent passer les 4 vis M3 de la façade, sans pièce ni piste autour.
- **LED MIDI corrigée (façade rev 0.2)** : le trou était sous la patte 1 au lieu du centre de la LED (1,27 mm d'écart). Utiliser `octavio-little-moon-facade-gerber.zip` rev 0.2.
- **Hauteur LED** : la carte est à ~7 mm sous la façade (hauteur de montage des Alpha RV09). Souder la LED avec sa collerette ~3,5 mm au-dessus de la carte (entretoise de 3–4 mm) pour que le dôme affleure dans le trou.
- **Tenue de la carte** : elle n'a pas de trou de fixation ; elle est tenue par les écrous des 19 pots, des 2 rotatifs et des 6 inverseurs sur la façade (montage classique). Serrer les écrous à la main, sans forcer (plastique).
- **Bague des pots** : 5 mm de filetage M7 pour 1,6 mm de façade → ~3,4 mm pour la rondelle et l'écrou. OK.
- **J1 (SWD) : ne pas y souder de barrette côté façade** (8,5 mm de haut pour 7 mm d'espace). Pour déboguer, souder des fils ou une barrette par-dessous.
- **Sous la carte** (côté boîtier), le plus haut : J2 + fiche de nappe (~12 mm, compter ~15 mm avec le pli de la nappe), puis l'inductance L1 (4,5 mm), C95 (5,4 mm) et les ajustables (4,8 mm).
- **Reste à mesurer sur les pièces reçues** : écart axe–broches des pots (7,0 mm prévu), diamètre et brochage du SR16, hauteur des inverseurs Dailywell et des SR16 (ils doivent arriver au même niveau que les pots ; d'après les retours de montage les sous-miniatures sont à peu près à la même hauteur que les Alpha 9 mm).
- **Boîtier imprimé : pas encore vérifié** contre ces cartes (le modèle 3D n'est pas dans ce dossier).

## Cotes à respecter par le boîtier (à comparer au modèle 3D)
- Façade 220 × 120 × 1,6 mm encastrée (cadre de 6 mm, jeu de 0,3 mm), 4 vis M3 à 5 mm des coins.
- Carte principale 216 × 115 mm, à ~7 mm derrière la façade ; prévoir ≥ 15 mm libres sous la carte (nappe), et aucune nervure du boîtier dans les entailles de 10 × 10 mm (vis) ni sous les pots.
- Carte arrière 104 × 42 mm, à plat au fond sur 3 entretoises M3 (~16 mm). Trous M3 à (4,0 ; 38,0), (55,0 ; 38,0) et (100,0 ; 38,0) mm depuis le coin avant gauche de la carte (côté connecteurs = bord avant).
- Ouvertures dans la paroi arrière, centres en X depuis le bord gauche de la carte arrière : LEARN 7,8 mm, MIDI IN (jack 3,5 mm) 30,1 mm, USB-C 55,1 mm, LINE OUT (6,35 mm) 98,2 mm. Les hauteurs d'axe au-dessus de la carte arrière sont à prendre sur les fiches techniques (le LINE OUT est nettement plus haut que les autres).
