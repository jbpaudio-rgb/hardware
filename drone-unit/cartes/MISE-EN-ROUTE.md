# NOCTURNE, carte v0.6 : mise en route

À faire avec un multimètre, dans cet ordre. Si une mesure est mauvaise, débranche et arrête là.

## 1. Sans courant, sans la Seed
- Entre **GND** et **5V**, **3V3**, **3V3A**, **ECRAN** : pas de bip en mode continuité (un bip très court au début est normal).
- R30 doit rester **vide**. R29 est en place.

## 2. Sous tension, sans la Seed ni l'écran
| Point | Attendu |
|---|---|
| 5V | 4,75 à 5,25 V (vérifier le signe : inversé, ne pas continuer) |
| ECRAN | 3,2 à 3,4 V |
| 3V3 et 3V3A | proche de 0 V |

## 3. Avec la Seed, sans l'écran
| Point | Attendu |
|---|---|
| 3V3 et 3V3A | environ 3,3 V |
| VREF et AIN | environ 1,65 V |
| SCL, SDA, MIDI | environ 3,3 V |

## 4. Le reste, une chose à la fois
Écran, puis joystick, encodeurs, audio, MIDI, et la façade tactile en dernier.

## À savoir
- L'écran a son propre régulateur (U6). Il ne s'allume que si le 5 V arrière est branché : l'USB de la Seed seul ne suffit pas.
- Secours : retirer R29 et poser 0 ohm en R30 fait alimenter l'écran par la Seed. **Jamais les deux en même temps.**
- La prise USB-C arrière doit avoir ses deux résistances de 5,1 k (CC1 et CC2).
