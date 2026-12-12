# Polycraft : carte clavier v1

Carte de 100 × 55 mm, 4 couches (In1 GND, In2 +3V3). Un RP2040 balaie un clavier Fatar de 37 touches (TP/8S ou TP/9S, carte de contacts à diodes). Il envoie les notes, avec leur vélocité, au Teensy par l'UART (Serial4 du Teensy, J14 de la carte principale).

## Balayage
- 8 lignes de commande T0 à T7, mises à 0 V une à la fois (GPIO2 à GPIO9).
- 8 lignes MK (deuxième contact) : GPIO10 à GPIO17.
- 8 lignes BR (premier contact) : GPIO18, 19, 20, 26, 27, 23, 24 et 25, dans l'ordre BR0 à BR7.
- Chaque ligne MK et BR a un pull-up de 10 k.
- La vélocité se calcule avec le temps entre la fermeture de BR et celle de MK.
- Les 37 touches utilisent 5 groupes de 8 (T0 à T4), plus le do aigu sur T5. T6 et T7 restent libres, par exemple pour un futur 49 touches.

## Connexions
| Repère | Rôle | Brochage |
|---|---|---|
| J1 (JST PH 4) | Carte principale J14 | 1 5V, 2 GND, 3 RX (venant du TX4 du Teensy), 4 TX (vers le RX4 du Teensy) |
| J2 (IDC 2×13) | Clavier | 1-8 T0-T7, 9-16 MK0-MK7, 17-24 BR0-BR7, 25-26 GND |
| J7 (USB-C) | Programmation du RP2040 | |
| J6 (SWD) | Débogage, non monté | |

## À vérifier avant commande
- **Le connecteur du clavier.** Fatar livre ses claviers avec une ou deux nappes, et le brochage dépend de la version. J2 regroupe les lignes dans un ordre simple. Il faut faire une nappe ou une petite carte d'adaptation d'après la fiche technique du clavier reçu.
- **Le sens des diodes.** Le firmware suppose des diodes « forward » : T à 0 V, touche fermée, la ligne MK ou BR passe à 0 V. Si les diodes du clavier sont dans l'autre sens, on inverse la logique dans le firmware ; la carte ne change pas.
- La position des trous de fixation.
