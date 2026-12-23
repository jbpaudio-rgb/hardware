# Drone Unit : moteur sonore en C++

- `nocturne.h` : le moteur, converti de `simulateur/dsp.js`. Aucune allocation dynamique.
- `mems.h` : les 14 mémoires d'usine et 2 cas extrêmes pour les tests.
- `tests/` : comparaison avec la version JavaScript, simulation du cache et estimation des cycles.
- `cortex-m7/` : programme de mesure pour l'émulateur QEMU (carte `mps2-an500`).

**Ce n'est pas encore un firmware** : il manque l'écran, les boutons, le tactile et le MIDI.

## Charge estimée sur la Seed à 480 MHz

| Situation | Charge |
|---|---|
| Mémoires courantes, sans toucher | 25 à 45 % |
| Gouffre et Plein été, sans toucher | 45 à 65 % |
| Plein été, 3 doigts | 60 à 90 % |
| Tout au maximum, jour | 65 à 100 % |

Estimation faite en émulateur, à confirmer sur une vraie Seed. Pistes si elle sature : grains en 16 bits, ou 16 grains au lieu de 24.

Les grands tampons (`BIGMEM`) vont en SDRAM, les lignes de réverbération (`MIDMEM`) en SRAM.

## Mesurer

```
cd cortex-m7
arm-none-eabi-g++ -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard -O3 -ffast-math -fsingle-precision-constant -std=gnu++17 -fno-exceptions -fno-rtti -ffunction-sections main.cpp -T m.ld -nostartfiles -Wl,--gc-sections -o n.elf -lm
qemu-system-arm -M mps2-an500 -nographic -semihosting -icount shift=0 -kernel n.elf
```

`tests/model.py` lit un désassemblage (`m7/t.dis`) et une trace QEMU (`m7/tr.txt`), à produire soi-même : ils sont trop gros pour le dépôt.
