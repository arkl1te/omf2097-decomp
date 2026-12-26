# seg.py OUT KIND poses... : colours by the part that each pixel was given to
import sys,numpy as np,colorsys
from PIL import Image,ImageDraw
from stages import *
P,_=load(); out,kind=sys.argv[1],int(sys.argv[2]); ks=[int(x) for x in sys.argv[3].split(',')]; Z=int(sys.argv[4]) if len(sys.argv)>4 else 5; per=int(sys.argv[5]) if len(sys.argv)>5 else 4
C=[(255,255,255),(200,200,60),(150,100,40), (255,40,40),(255,120,120),(255,190,190), (40,90,255),(110,160,255),(180,210,255), (30,170,30),(110,230,110),(190,255,190), (170,40,200),(215,120,240),(240,190,255),(0,220,220),(255,140,0)]
STICK=[(1,0),None,(5,6),(7,8),(8,9),(9,10),(11,12),(12,13),(13,14),(15,16),(16,17),(17,18),(19,20),(20,21),(21,22),(23,24),(25,26)]
def shade(p,q):
    im=np.zeros((H,W,3),np.uint8)+np.array([25,30,45],np.uint8); m=p>0; k=(0.45+0.55*(p%16)/15)
    c=np.array(C+[(0,0,0)]*3)[np.clip(q.astype(int)-1,0,19)]; im[m]=(c*k[...,None])[m]; return im
tiles=[]
for k in ks:
    p,q,js,hid=P[kind,k]; ys,xs=np.nonzero(p); y0,y1,x0,x1=max(0,ys.min()-2),ys.max()+3,max(0,xs.min()-2),xs.max()+3
    a=Image.fromarray(shade(p,q)[y0:y1,x0:x1]).resize(((x1-x0)*Z,(y1-y0)*Z),0); d=ImageDraw.Draw(a)
    f=lambda j:((js[j][0]+82-x0)*Z,(js[j][1]+105-y0)*Z)
    for n,s in enumerate(STICK):
        if s and not hid>>n&1 and tuple(js[s[0]])!=(0,0): d.line([f(s[0]),f(s[1])],fill=(0,0,0),width=1)
    for j in range(23): d.ellipse([f(j)[0]-2,f(j)[1]-2,f(j)[0]+2,f(j)[1]+2],fill=(0,0,0))
    d.text((3,3),f'{NAMES[kind]} {chr(65+k)}',fill='yellow'); tiles.append(a)
w=max(t.size[0] for t in tiles); h=max(t.size[1] for t in tiles); o=Image.new('RGB',(w*per,h*((len(tiles)+per-1)//per)))
for i,t in enumerate(tiles): o.paste(t,(i%per*w,i//per*h))
o.save(out); print(o.size)
