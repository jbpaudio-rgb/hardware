import cairosvg, io, json, numpy as np, sys
from PIL import Image, ImageDraw
DPI=12  # px per mm
def lay(n):
    png=cairosvg.svg2png(url=f'/tmp/L_{n}.svg', output_width=int(220*DPI), output_height=int(120*DPI), background_color='white')
    a=np.array(Image.open(io.BytesIO(png)).convert('L'))<128
    return a
silk,mask=lay('F.SilkS'),lay('F.Mask')
h,w=silk.shape
img=np.zeros((h,w,3),np.uint8); img[:]=(22,22,22)
img[mask]=(214,178,90)
img[silk]=(240,240,240)
im=Image.fromarray(img); d=ImageDraw.Draw(im)
C=json.load(open('panel/controls.json'))
for c in C['controls']:
    r={'POT':3.6,'RANGE':4.7,'TOG':3.1,'LED':1.6,'SCREW':1.6}[c['kind']]*DPI
    d.ellipse([c['x']*DPI-r,c['y']*DPI-r,c['x']*DPI+r,c['y']*DPI+r],fill=(120,118,112))
im.save(sys.argv[1])
