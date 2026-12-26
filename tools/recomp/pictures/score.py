# score.py [stages file] : for each pose change of each move, how the pictures in between really behave
#  biggest = share of the whole change between the two poses that happens in one single step (even = 1/steps)
#  flash   = pixels that one picture has different from both of its neighbours, although these agree: seen as a flicker
#  loose   = pixels not connected with the robot, or holes in it, beyond what the two poses have themselves
import sys,numpy as np
from stages import *
P,M=load(sys.argv[1] if len(sys.argv)>1 else 'st.bin')
SCRIPT={0:'ABCDEDCB',1:'ABCDEDCBA',2:'ABCDEFGHI',3:'ABCDEFGHIJKL'}; EXTRA={3:['KM']}   # behind the last pose: standing, and crouching
def diff(a,b): return (a>0)!=(b>0) if False else ((a>0)!=(b>0))|((a>0)&(b>0)&((a//16!=b//16)|(abs(a.astype(int)%16-b.astype(int)%16)>4)))
def comps(m):
    m=m.copy(); n=[]; 
    for y,x in zip(*np.nonzero(m)):
        if not m[y,x]: continue
        st=[(y,x)]; m[y,x]=False; c=0
        while st:
            v,u=st.pop(); c+=1
            for dv,du in((0,1),(1,0),(0,-1),(-1,0)):
                q,w=v+dv,u+du
                if 0<=q<H and 0<=w<W and m[q,w]: m[q,w]=False; st.append((q,w))
        n.append(c)
    return sorted(n,reverse=True)
def loose(p): 
    a=comps(p>0); b=[c for c in comps(p==0)[1:] if c<40]; return sum(a[1:])+sum(b)
rows=[]
for k,s in SCRIPT.items():
    done=set()
    for a,b in list(zip(s,s[1:]))+EXTRA.get(k,[]):
        a,b=ord(a)-65,ord(b)-65
        if (min(a,b),max(a,b)) in done: continue
        done.add((min(a,b),max(a,b))); seq=[]
        for h,p,o in M:
            if h[0]!=k: continue
            f,t=h[1],h[2]; x=h[3]/h[4]
            if (f,t)==(a,b): seq.append((x,p))
            elif (f,t)==(b,a): seq.append((1-x,p))
        seq=[q for q in seq if abs(q[0]*8-round(q[0]*8))<1e-9] or seq   # there are others for the speeds of tournaments; these are even
        seq.sort(key=lambda q:q[0]); pics=[P[k,a][0]]+[p for _,p in seq]+[P[k,b][0]]; n=len(pics)-1
        whole=diff(pics[0],pics[-1]).sum(); d=[diff(x,y).sum() for x,y in zip(pics,pics[1:])]
        fl=[(diff(pics[i-1],pics[i])&diff(pics[i],pics[i+1])&~diff(pics[i-1],pics[i+1])).sum() for i in range(1,n)]
        own=max(loose(pics[0]),loose(pics[-1])); lo=max([loose(p)-own for p in pics[1:-1]]+[0])
        rows.append((NAMES[k],chr(65+a)+chr(65+b),n,whole,max(d)/whole,1/n,max(fl) if fl else 0,lo))
print('move     change steps  pixels  biggest(even)  flash loose')
for r in rows: print(f'{r[0]:8s} {r[1]:6s} {r[2]:4d} {r[3]:7d}   {r[4]:5.0%} ({r[5]:3.0%})  {r[6]:5d} {r[7]:5d}', '  <-- jumps at once' if r[2]>1 and r[4]>.75 else '')
