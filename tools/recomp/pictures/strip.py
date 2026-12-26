import sys,numpy as np
from PIL import Image,ImageDraw
from stages import *
out,Z=sys.argv[1],int(sys.argv[2]); rows=[]
for spec in sys.argv[3:]:
    fn,k,a,b=spec.split(':'); P,M=load(fn); k,a,b=int(k),int(a),int(b)
    seq=sorted([(h[3]/h[4],p) for h,p,o in M if h[0]==k and (h[1],h[2])==(a,b)],key=lambda q:q[0]); pics=[P[k,a][0]]+[p for _,p in seq]+[P[k,b][0]]
    row=[]
    for p in pics:
        g=np.zeros((H,W,3),np.uint8)+np.array([25,35,60],np.uint8); c=(p%16).astype(int)*13+45; q=p//16%3; m=p>0
        g[m]=np.stack([np.where(q==1,c,np.where(q==2,c*.5,c)),np.where(q==1,c*.6,c*.95),np.where(q==0,c*.55,c)],-1).clip(0,255).astype(np.uint8)[m]; row.append(g[18:108,45:135])
    rows.append(np.concatenate(row,1))
w=max(r.shape[1] for r in rows); im=np.concatenate([np.pad(r,((0,0),(0,w-r.shape[1]),(0,0))) for r in rows]); Image.fromarray(im).resize((im.shape[1]*Z,im.shape[0]*Z),0).save(out); print(im.shape)
