# ocTavio hardware

| Dossier | Instrument |
| --- | --- |
| [`sinecraft/`](sinecraft/README.md) | **Sinecraft** (Octavio Synth) : synthé de table à 4 parties, Raspberry Pi 5, carte HAT audio, façade RP2040, écran tactile, boîtier imprimé en 3D |
| [`polycraft/`](polycraft/LISEZMOI.md) | **Polycraft** : le grand frère du Sinecraft (même Pi, même HAT, même façade) avec un clavier 37 mini touches, 16 boutons de pas rétroéclairés et un joystick ; carte de façade, boîtier, visuels 3D et feuille de route |
| [`polymoon/`](polymoon/README.md) | **Polymoon** : voie de synthé analogique minimale (VCO AS3340 · ADSR AS3310 · VCA LM13700) sur une mini carte |
| [`polyproto/`](polyproto/README.md) | **PolyProto** : synthé virtual analog 4 voix sur Daisy Seed 3, 19 potentiomètres, écran OLED, façade PCB noire et dorée, boîtier imprimé |
| [`polymoon/synth-6-voix/`](polymoon/synth-6-voix/LISEZMOI.md) | **Polymoon 6 voix** (anciennement Polycraft v1) : synthé polyphonique analogique 6 voix, clavier 37 touches, boîtier bois |
| [`littlemoon/`](littlemoon/README.md) | **Little Moon** : petit synthé analogique tout-en-un façon mini Minimoog (3 VCO, filtre ladder, VCA), joué en MIDI par un RP2040, façade PCB noire et dorée, USB-C |
| [`granular-unit/`](granular-unit/LISEZMOI.md) | **Granular unit** (MIETTES) : looper granulaire stéréo sur Daisy Seed3, anneau tactile autour de l'écran, simulateur web, cartes KiCad, boîtier imprimé ; prototype pas encore fabriqué |

Installer le Sinecraft sur un Raspberry Pi :

```
curl -sL https://raw.githubusercontent.com/jbpaudio-rgb/hardware/main/sinecraft/box/systeme/installer.sh | bash
```
