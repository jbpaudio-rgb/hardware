# PolyProto v2 : firmware avec le bootloader de la Daisy

Version de travail. Elle part exactement de la v1 (`../firmware/`, figée, tag git `polyproto-firmware-v1`)
et sert à ajouter des fonctions sans la limite de 128 Ko.

**Matériel : rien ne change.** Même Seed, mêmes cartes, même boîtier, même câble USB-C.

## Ce qui change par rapport à la v1

| | v1 | v2 |
|---|---|---|
| Où vit le programme | flash interne, 128 Ko | flash QSPI de 8 Mo, exécuté en SRAM, 480 Ko |
| Place utilisée | ~130,9 Ko sur 128 Ko (plein) | ~138 Ko sur 480 Ko |
| Optimisation | `-Os` (taille) + moteur en `-O2` | tout en `-O2` |
| Presets | début de la flash QSPI | fin de la flash QSPI (`0x7F0000`) |
| Menu UPDATE | redémarre dans le DFU de la puce | redémarre dans le bootloader de la Daisy, qui attend le flash |

## Installer (une seule fois)

1. Seed branchée en USB, maintenir **BOOT**, appuyer sur **RESET**, relâcher.
2. `make program-boot` : installe le bootloader de la Daisy dans la flash interne.

## Flasher

À chaque allumage, le bootloader attend environ 2 secondes (LED de la Seed qui pulse) :
lancer `make program-dfu` pendant ce temps, ou passer par MENU → UPDATE, qui le fait attendre sans limite.

```
make LIBDAISY_DIR=../../chemin/vers/libDaisy
make program-dfu
```

## Revenir à la v1

Maintenir BOOT, appuyer sur RESET, puis `make program-dfu` dans `../firmware/` : la v1 réécrit la flash
interne par-dessus le bootloader. Les presets de la v2 restent à la fin de la flash QSPI, sans gêner.

## Idées pour cette version

- Flèches inactives à remplir (page ENVELOPE : sensibilité au toucher, etc.).
- Indicateur de charge du processeur.
- Fonctions qui ne rentraient pas dans 128 Ko.
