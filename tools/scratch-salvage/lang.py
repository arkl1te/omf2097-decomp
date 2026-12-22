import struct,sys
d=open(sys.argv[1],'rb').read()
ents=[]
p=0
first=None
while True:
    off,=struct.unpack_from('<I',d,p); desc=d[p+4:p+36].split(b'\0')[0]
    if first is None: first=off
    ents.append((off,desc)); p+=36
    if p>=first: break
for i,(off,desc) in enumerate(ents):
    end=ents[i+1][0] if i+1<len(ents) else len(d)
    raw=d[off:end]; k=len(raw)&0xff
    s=bytes(((b^((k+j)&0xff))) for j,b in enumerate(raw))
    print(i,desc.decode('latin1'),'|',s.decode('latin1').replace('\n','\\n'))
