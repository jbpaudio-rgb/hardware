import cairosvg,io,numpy as np
from PIL import Image,ImageDraw,ImageFont
import re
def M(c,l,S=8):
    s=open(f'svg/{c}-{l}.svg').read();w=float(re.search(r'width="([\d.]+)mm"',s)[1]);h=float(re.search(r'height="([\d.]+)mm"',s)[1])
    a=Image.open(io.BytesIO(cairosvg.svg2png(bytestring=s.encode(),output_width=int(w*S),output_height=int(h*S),background_color='white'))).convert('L')
    x0,y0,x1,y1=[int(v*S) for v in(150-112.5,120-71,150+112.5,120+71)];return 1-np.asarray(a.crop((x0,y0,x1,y1)))/255.
def vue(c,face,mask,cu,out):
    o='F' if face=='F' else 'B';e=M(c,'Edge.Cuts');H,W=e.shape;im=np.ones((H,W,3))*np.array([232,236,240])
    r=Image.fromarray(((e>.3)*255).astype('uint8'));f=r.copy();ImageDraw.floodfill(f,(0,0),128);ins=np.asarray(f)!=128
    a=np.asarray(f).copy()
    if c=='facade':
        g=Image.fromarray(a);cx,cy=int((112.5-56)*8),int((71-13.5)*8);ImageDraw.floodfill(g,(cx,cy),128);ins=np.asarray(g)!=128
    im[ins]=mask;L=lambda m,col,al=1:im.__setitem__(slice(None),im*(1-(m*al)[...,None])+np.array(col)*(m*al)[...,None])
    L(M(c,o+'.Cu')*ins,cu,.55);L(M(c,o+'.Mask')*ins,(200,205,210) if c=='principale' else mask,1 if c=='principale' else 0);L(M(c,o+'.Silkscreen')*ins,(250,250,246))
    i=Image.fromarray(im.clip(0,255).astype('uint8'));D=ImageDraw.Draw(i)
    H7=[(x,y,7.4 if n<9 else 7) for n,(x,y) in enumerate([(11,47),(32.5,47),(54,47),(75.5,47),(11,21),(32.5,21),(54,21),(75.5,21),(98.5,47),(98.5,21)])] if c=='facade' else []
    P=[(x,y,3.2) for x,y in[(-106.5,64),(106.5,64),(-106.5,-65),(106.5,-65)]+([] if c=='facade' else [(-54.3,-65.5),(0,-65.5),(54.3,-65.5),(-56,-16),(-.5,-11),(-.5,29),(36.75,-4.75),(64.75,34),(6,64.5),(-107,-16),(-107,43),(107,34),(107,-19.75)])]
    for x,y,d in H7+P:X,Y=(112.5+x)*8,(71-y)*8;D.ellipse((X-d*4,Y-d*4,X+d*4,Y+d*4),fill=(232,236,240))
    if c=='facade':X,Y=(112.5-56)*8,(71-13.5)*8;D.rounded_rectangle((X-228,Y-118,X+228,Y+118),8,fill=(232,236,240))
    if o=='B':i=i.transpose(Image.FLIP_LEFT_RIGHT)
    i.save(out)
vue('facade','F',(16,17,20),(60,62,70),'GrainMaster facade devant.png');vue('facade','B',(16,17,20),(120,95,60),'GrainMaster facade derriere.png')
vue('principale','F',(14,70,48),(40,130,90),'GrainMaster principale dessus.png');vue('principale','B',(14,70,48),(40,130,90),'GrainMaster principale dessous.png')
L=[Image.open(f'GrainMaster {n}.png').resize((900,568)) for n in('facade devant','facade derriere','principale dessus','principale dessous')];o=Image.new('RGB',(1810,1146),'white')
for k,i in enumerate(L):o.paste(i,(k%2*910,k//2*578))
o.save('z.png')
