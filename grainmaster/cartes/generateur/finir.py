"""Apres le trace : plans de masse sur les deux faces, puis vias de couture."""
import sys
from carte import *
import subprocess
p='grainmaster-principale';b=K.LoadBoard(p+'.kicad_pcb')
for z in list(b.Zones()):b.Delete(z)
o=Carte.__new__(Carte);o.b=b;o.nets={'GND':b.FindNet('GND')}
for l in(K.F_Cu,K.B_Cu):o.zone('GND',l,220,135.6,7.5,-.4)
K.ZONE_FILLER(b).Fill(b.Zones());b.BuildConnectivity();K.SaveBoard(p+'.kicad_pcb',b)
subprocess.run([sys.executable,'couture.py',p,'8'])
