#!/usr/bin/env python3
"""Aperçu réaliste d'une carte : PCB noir, sérigraphie blanche, cuivre nu doré, trous transparents.
Usage : python3 render.py carte.kicad_pcb sortie.png [dessus|dessous]"""
import subprocess, sys, os, tempfile
from PIL import Image, ImageChops

pcb, out = sys.argv[1], sys.argv[2]
side = sys.argv[3] if len(sys.argv) > 3 else "dessus"
F = "F" if side == "dessus" else "B"
W = 2400
tmp = tempfile.mkdtemp()


def layer(names, mirror=False):
    svg = os.path.join(tmp, names.replace(",", "_") + ".svg")
    png = svg[:-4] + ".png"
    cmd = ["kicad-cli", "pcb", "export", "svg", "--layers", names, "--black-and-white", "--page-size-mode", "2",
           "--exclude-drawing-sheet", "-o", svg, pcb]
    if mirror:
        cmd.insert(4, "--mirror")
    subprocess.run(cmd, check=True, capture_output=True)
    subprocess.run(["rsvg-convert", "-w", str(W), "-b", "white", "-o", png, svg], check=True)
    return Image.open(png).convert("L").point(lambda v: 255 if v < 128 else 0)   # 255 = dessiné


m = side == "dessous"
edge = layer("Edge.Cuts", m)
cu = layer(f"{F}.Cu", m)
mask = layer(f"{F}.Mask", m)
silk = layer(f"{F}.SilkS", m)
# intérieur de la carte : remplissage du contour à partir des bords de l'image
from PIL import ImageDraw
board = edge.copy()
ImageDraw.floodfill(board, (0, 0), 128)
inside = board.point(lambda v: 255 if v == 0 else 0)   # pixels non atteints depuis l'extérieur et non tracés
holes = Image.new("L", edge.size, 0)
# les trous : zones fermées par un contour à l'intérieur de la carte
# (on remplit depuis un point sûr de la carte, ce qui reste est un trou)
fill = edge.copy()
w, h = fill.size
seed = None
for y in range(h // 2, h):
    if inside.getpixel((w // 2, y)) == 255:
        seed = (w // 2, y); break
ImageDraw.floodfill(fill, (0, 0), 128)
if seed:
    ImageDraw.floodfill(fill, seed, 200)
solid = fill.point(lambda v: 255 if v in (200,) else 0)
img = Image.new("RGB", edge.size, (24, 25, 28))
black = Image.new("RGB", edge.size, (14, 14, 15))
gold = Image.new("RGB", edge.size, (214, 170, 82))
white = Image.new("RGB", edge.size, (240, 238, 232))
greenish = Image.new("RGB", edge.size, (40, 40, 42))
img.paste(black, mask=solid)
img.paste(greenish, mask=ImageChops.multiply(cu, solid))          # cuivre sous le vernis : léger relief
img.paste(gold, mask=ImageChops.multiply(ImageChops.multiply(cu, mask), solid))
img.paste(white, mask=ImageChops.multiply(silk, solid))
img.paste(Image.new("RGB", edge.size, (120, 120, 120)), mask=edge)
img.save(out)
print(out, img.size)
