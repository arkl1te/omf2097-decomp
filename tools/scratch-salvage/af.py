import struct,sys
class R:
    def __init__(s,d): s.d=d; s.p=0
    def u(s,f):
        v=struct.unpack_from('<'+f,s.d,s.p); s.p+=struct.calcsize(f); return v if len(v)>1 else v[0]
    def b(s,n): v=s.d[s.p:s.p+n]; s.p+=n; return v
def anim(r):
    r.u('hhI'); cc=r.u('H'); sc=r.u('B')
    r.b(cc*4)
    n=r.u('H'); a=r.b(n+1)[:-1].decode('latin1')
    ex=[]
    for _ in range(r.u('B')):
        n=r.u('H'); ex.append(r.b(n+1)[:-1].decode('latin1'))
    for _ in range(sc):
        ln,x,y,w,h,idx,miss=r.u('HhhHHBB')
        if not miss: r.b(ln)
    return a,ex
def load(fn):
    r=R(open(fn,'rb').read())
    hdr=r.b(29)
    moves={}
    while True:
        mid=r.u('B')
        if mid>=70: break
        a,ex=anim(r)
        fields=r.b(21)
        ms=r.b(21).split(b'\0')[0].decode('latin1')
        n=r.u('H'); foot=r.b(n)[:-1].decode('latin1') if n else ''
        moves[mid]=dict(anim=a,extra=ex,fields=fields,input=ms,footer=foot)
    return moves,r.p,len(r.d)
if __name__=='__main__':
    for fn in sys.argv[1:]:
        m,p,L=load(fn)
        print('##',fn,'moves',len(m),'end',p,'/',L)
        for k,v in sorted(m.items()):
            if v['extra']:
                print(k,'input=%r'%v['input'],'cat=%d'%v['fields'][16] if len(v['fields'])>16 else '')
                print('   base :',v['anim'])
                for i,e in enumerate(v['extra']): print('   ex[%d]:'%i,e)
