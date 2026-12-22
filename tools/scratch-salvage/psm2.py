import struct,sys,collections
EXTRA={0x29:2}
def parse(fn):
    d=open(fn,'rb').read(); p=12; pats=[]; smp=[]; song=None
    while p<len(d):
        cid=d[p:p+4]; ln=struct.unpack_from('<I',d,p+4)[0]; body=d[p+8:p+8+ln]
        if cid==b'PBOD':
            rows=struct.unpack_from('<H',body,8)[0]; q=10; evs=[]
            for r in range(rows):
                rs=struct.unpack_from('<H',body,q)[0]; e=q+2; end=q+rs
                while e<end:
                    fl=body[e]; ch=body[e+1]; e+=2; ev={'r':r,'ch':ch}
                    if fl&0x80: ev['note']=body[e]; e+=1
                    if fl&0x40: ev['ins']=body[e]; e+=1
                    if fl&0x20: ev['vol']=body[e]; e+=1
                    if fl&0x10:
                        c=body[e]; ev['eff']=(c,body[e+1:e+2+EXTRA.get(c,0)].hex()); e+=2+EXTRA.get(c,0)
                    if e>end: print('OVERRUN',body[4:8],r)
                    evs.append(ev)
                q=end
            pats.append((body[4:8],evs))
        elif cid==b'DSMP': smp.append(body)
        elif cid==b'SONG': song=body
        p+=8+ln
    return pats,smp,song
if __name__=='__main__':
    pats,smp,song=parse(sys.argv[1])
    c=collections.Counter(); ins=collections.Counter()
    for n,evs in pats:
        for e in evs:
            if 'eff' in e: c[e['eff'][0]]+=1
            if 'ins' in e: ins[e['ins']]+=1
    print({hex(k):v for k,v in sorted(c.items())})
    print('instruments',sorted(ins.items()))
    for i,s in enumerate(smp):
        print(i, s[:1].hex(), s[1:9], s[9:42].rstrip(b'\0 '), s[42:0x60].hex())
