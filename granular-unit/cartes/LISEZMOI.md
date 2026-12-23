# Granular unit : cartes électroniques v0.3

| Dossier | Carte |
|---|---|
| `facade/` | Façade 223 × 140 mm, noire, sérigraphie blanche. Touches en cuivre sous le vernis ; 3 MPR121 au dos (adresses 0x5A, 0x5B, 0x5C) |
| `principale/` | Daisy Seed3, entrées et sorties audio, 9 encodeurs lus par 4 × 74HC165, volume, écran, alimentation |

`schema.pdf` contient tout le schéma, un bloc par page. Les deux cartes sont reliées par un petit câble Qwiic à 4 fils.

![Façade](images/facade-devant.png)
![Carte principale](images/principale-dessus.png)

## Broches de la Daisy

| Broche | Rôle |
|---|---|
| D2, D3, D4 | Encodeurs : CLK, LATCH, DATA |
| D5, D7, D8, D9, D10 | Écran : RST, CS, CLK, DC, DIN |
| D6 | POWER |
| D11, D12 | SCL, SDA vers la façade |
| D15 (A0) | Volume |
| D0, D1, D13, D14 | Connecteur d'extension |

## Contrôles

- Netlist relue par KiCad : identique aux connexions voulues.
- Aucune liaison manquante sur les deux cartes.
- DRC : aucune erreur électrique. Restent 6 remarques de sérigraphie sur la carte principale et 1 sur la façade, un frein thermique incomplet (J6, broche 2, masse) et des avis de bibliothèque d'empreintes.
- Audio OUT L et IN R éloignés l'un de l'autre dans cette version.

**Pas de Gerbers ici, exprès** : voir les mesures à faire dans la [notice principale](../LISEZMOI.md).

## Générateur

`generateur/` écrit le schéma, place les composants et importe le tracé. Il demande KiCad 7 (pcbnew, kicad-cli), shapely et matplotlib ; Freerouting 1.9 seulement pour `tracer.py`. À lancer depuis une **copie** du dossier :

```
python3 gen.py
kicad-cli sch export netlist miettes-principale.kicad_sch -o principale.net
kicad-cli sch export netlist miettes-facade.kicad_sch -o facade.net
python3 verif.py
python3 place.py
cp traces/*.ses .
python3 imp.py miettes-principale miettes-facade
python3 drc.py
```

Le résultat a les mêmes placements et zéro liaison manquante, mais **les fichiers de `principale/` et `facade/` font foi** : le plan de masse, ses vias et des retouches de sérigraphie y ont été ajoutés ensuite.

La police Gabarito est sous licence SIL OFL (`gabarito-OFL.txt`).
