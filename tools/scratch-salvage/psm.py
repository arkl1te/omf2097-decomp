import struct,sys
d=open(sys.argv[1],'rb').read()
assert d[:4]==b'PSM '
p=12
pats={}
while p<len(d):
    cid=d[p:p+4]; ln=struct.unpack_from('<I',d,p+4)[0]; body=d[p+8:p+8+ln]
    if cid==b'PBOD':
        name=body[4:8]; rows=struct.unpack_from('<H',body,8)[0]; q=10; evs=[]
        for r in range(rows):
            rs=struct.unpack_from('<H',body,q)[0]; e=q+2; end=q+rs
            while e<end:
                fl=body[e]; ch=body[e+1]; e+=2; ev={'r':r,'ch':ch,'fl':fl}
                if fl&0x80: ev['note']=body[e]; e+=1
                if fl&0x40: ev['ins']=body[e]; e+=1
                if fl&0x20: ev['vol']=body[e]; e+=1
                if fl&0x10: ev['eff']=(body[e],body[e+1]); e+=2
                if fl&0x0F: ev['xx']=fl&0xF
                evs.append(ev)
            q=end
        pats[name]=evs
        print(cid,name,rows,len(evs),'events', 'chans',sorted({x['ch'] for x in evs}))
    elif cid==b'SONG':
        print('SONG',ln, body[:11], body[11:].hex()[:600])
    elif cid==b'DSMP':
        fl,sid,name=body[0],body[1:9],body[9:42]
        print('DSMP',sid,body[:0x60].hex())
    else: print(cid,ln)
    p+=8+ln
