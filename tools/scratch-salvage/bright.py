import sys,os
d=sys.argv[1]; prev=None
for f in sorted(os.listdir(d)):
    b=open(os.path.join(d,f),'rb').read()
    # skip header (3 lines)
    i=0
    for _ in range(3): i=b.index(b'\n',i)+1
    px=b[i:]
    m=sum(px[::97])/len(px[::97])
    m=round(m,1)
    if m!=prev: print(f[6:11], m)
    prev=m
