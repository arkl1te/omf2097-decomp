import sys,array
d=open(sys.argv[1],'rb').read()
fmt=sys.argv[2] if len(sys.argv)>2 else 'h'
a=array.array(fmt,d)
if fmt=='f': a=[int(x*32768) for x in a]
R=44100
for t in range(18,80):
    seg=a[t*R//10*2:(t+1)*R//10*2]
    if not seg: break
    clip=sum(1 for x in seg if x>=32767 or x<=-32768)
    jumps=sum(1 for i in range(2,len(seg),2) if abs(seg[i]-seg[i-2])>8000)
    print(f'{t/10:4.1f}s peak {max(map(abs,seg)):6d} clipped {clip:5d} bigjumps {jumps}')
