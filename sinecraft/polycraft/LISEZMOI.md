# Polycraft

Le Polycraft, c'est le Sinecraft avec un clavier. Il garde le même Raspberry Pi 5, la même carte HAT, le même écran tactile et le même moteur, et ajoute :
- un clavier de 37 mini touches (un iRig Keys 37 démonté, branché en USB-MIDI sur le Pi) ;
- 16 boutons de pas rétroéclairés, pour le séquenceur et la modulation ;
- des boutons OCT − / + à côté des molettes.

Boîtier noir imprimé en 3D, d'environ 43,5 × 22 cm. Sur le dessus, de gauche à droite :
- les parties 1 à 4 ;
- 4 encodeurs ;
- les pages ENGINE à ENV ;
- l'écran ;
- les pages MOD à MIXER ;
- 4 encodeurs ;
- le volume et le joystick.

Sous l'écran se trouve la rangée des 16 pas, et devant, la section clavier.

| Dossier | Contenu | État |
|---|---|---|
| `cartes/facade/` | Carte de façade (RP2040, 8 encodeurs, joystick, 40 boutons, 125 LED) | v1 routée, à vérifier avant commande |
| `cartes/footprints/` | Empreintes partagées (RP2040, LED 2020, joystick) | |
| `boitier/` | Boîtier imprimé en 3D, en deux moitiés (capot, fond, pont de l'écran, éclisses, capuchons des pas) | v1, à ajuster aux mesures du clavier |

Le firmware de la façade reste à adapter à partir de celui du Sinecraft (`sinecraft/box/facade-fw`).
