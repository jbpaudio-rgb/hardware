# ocTavio Polycraft

Synthé polyphonique hybride à 6 voix, avec un clavier 37 touches à vélocité. Un Teensy 4.1 calcule les oscillateurs, les enveloppes et le LFO. Chaque voix passe ensuite dans son propre filtre et son propre VCA analogiques (SSI2164).

| Dossier | Contenu | État |
|---|---|---|
| `cartes/voix/` | Carte voix (2 voix par carte, 3 cartes au total) | v1 routée, à vérifier avant commande |
| `simulation/` | Simulation ngspice d'une voix (filtre et résonance) | fait |
| `cartes/principale/` | Teensy 4.1, DAC audio et CV, mixage stéréo SPREAD, MIDI, sorties, alimentation | v1 routée, à vérifier avant commande |
| `cartes/facade-gauche/` | LFO, VCO, MIX, RP2040 qui lit toute la façade, molettes | v1 routée, à vérifier avant commande |
| `cartes/facade-droite/` | VCF, ENV, MASTER, 6 LED de voix (lue par la carte gauche) | v1 routée, à vérifier avant commande |
| `cartes/clavier/` | Lecture du clavier Fatar 37 touches avec vélocité (RP2040) | v1 routée, à vérifier avant commande |

Choix principaux :
- Alimentation : adaptateur 12 V externe.
- Sortie stéréo avec un knob SPREAD qui écarte les voix à gauche et à droite.
- Prises à l'arrière : sorties L/R, casque, pédale de sustain, MIDI IN/OUT, USB.
