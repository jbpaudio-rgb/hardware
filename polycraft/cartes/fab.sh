#!/bin/sh
# Final fabrication step for one Polycraft board: fill zones, DRC, Gerbers + drill (zip), schematic PDF.
# Usage: ./fab.sh <board folder> <file stem>, e.g. ./fab.sh facade-gauche polycraft-facade-gauche
set -e
cd "$(dirname "$0")/$1"
S=$2
cp generateur/build/$S.kicad_pcb generateur/build/$S.kicad_sch .
cp generateur/build/jlcpcb-bom.csv generateur/build/jlcpcb-cpl.csv generateur/build/$S-preview.png .
[ -f generateur/build/pieces-a-souder.csv ] && cp generateur/build/pieces-a-souder.csv .
[ -f $S.kicad_pro ] || sed "s/octavio-facade/$S/g" ../../../sinecraft/box/cartes/facade/octavio-facade.kicad_pro > $S.kicad_pro
T=$(mktemp -d)
python3 - "$S" "$T" <<'EOF'
import sys, pcbnew
s, t = sys.argv[1], sys.argv[2]
b = pcbnew.LoadBoard(s + ".kicad_pcb")
pcbnew.ZONE_FILLER(b).Fill(b.Zones())
b.Save(t + "/" + s + "-filled.kicad_pcb")
pcbnew.WriteDRCReport(b, t + "/drc.txt", pcbnew.EDA_UNITS_MILLIMETRES, True)
EOF
grep -E "Found [0-9]+ (DRC violations|unconnected)" $T/drc.txt || true
grep -A2 "^\[" $T/drc.txt | grep -vi silk | grep -E "^\[" | sort | uniq -c | head -20 || true
mkdir $T/g
kicad-cli pcb export gerbers -o $T/g/ -l F.Cu,In1.Cu,In2.Cu,B.Cu,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,F.Mask,B.Mask,Edge.Cuts \
  --subtract-soldermask --no-x2 $T/$S-filled.kicad_pcb >/dev/null
kicad-cli pcb export drill -o $T/g/ --format excellon --excellon-separate-th --generate-map --map-format gerberx2 $T/$S-filled.kicad_pcb >/dev/null
rm -f $T/g/*-drl_map.g*
rm -f $S-gerbers-jlcpcb.zip
(cd $T/g && zip -q ../$S-gerbers-jlcpcb.zip *) && mv $T/$S-gerbers-jlcpcb.zip .
kicad-cli sch export pdf -o $S-schema.pdf $S.kicad_sch >/dev/null
ls -la $S-gerbers-jlcpcb.zip $S-schema.pdf
