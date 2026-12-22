import sys,glob,re
# Highlighted menu row per frame: row band with the brightest pixel sum in the menu box.
def ppm(p):
    d=open(p,'rb').read(); parts=d.split(b'\n',3); w,h=map(int,parts[1].split()); return w,h,parts[3]
out=[]
for p in sorted(glob.glob(sys.argv[1]+'/*.ppm')):
    w,h,px=ppm(p)
    sx=w/320; sy=h/200
    best=None
    for r in range(10):
        y0=int((11+r*10.9)*sy); y1=int((11+(r+1)*10.9)*sy)
        s=0
        for y in range(y0,y1):
            row=px[(y*w+int(235*sx))*3:(y*w+int(305*sx))*3]
            s+=sum(row[1::3])
        if best is None or s>best[0]: best=(s,r)
    out.append((int(re.findall(r'\d+',p.split('/')[-1])[0]),best[1]))
prev=None
for f,r in out:
    if r!=prev: print(f,r); prev=r
