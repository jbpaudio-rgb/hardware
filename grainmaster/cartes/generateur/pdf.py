import json
from pypdf import PdfReader,PdfWriter,Transformation
from pypdf.generic import RectangleObject
import copy
A=json.load(open('attendu.json'));w=PdfWriter();K=72/25.4
for p,f in(('grainmaster-principale','principale.pdf'),('grainmaster-facade','facade.pdf')):
    fr=A[p]['frames'];H=float(PdfReader(f).pages[0].mediabox.height)
    # l'encadre des encodeurs est coupe en deux pages
    L=[]
    for t,x,y,W,h in fr:L+=[(t,x,y,W/2+5,h),(t+' (suite)',x+W/2-5,y,W/2+5,h)] if W>500 else [(t,x,y,W,h)]
    for t,x,y,W,h in L:
        g=PdfReader(f).pages[0];b=RectangleObject([(x-3)*K,H-(y+h+3)*K,(x+W+3)*K,H-(y-3)*K]);g.mediabox=g.cropbox=g.trimbox=g.artbox=g.bleedbox=b;w.add_page(g)
        w.add_outline_item(t,len(w.pages)-1)
w.compress_identical_objects(remove_identicals=True,remove_orphans=True);w.write('GrainMaster schema.pdf');print(len(w.pages))
