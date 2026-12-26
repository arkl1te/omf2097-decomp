import re,sys,collections
MOVES={1:'jump',20:'suplex',24:'roundhouse',32:'crouch punch',33:'sweep'}
tot=collections.Counter(); ex=collections.defaultdict(list)
for fn in sys.argv[1:]:
    frames={}; cur=None; last={}; L=[l.rstrip('\n') for l in open(fn,errors='replace')]
    order=[]
    for i,l in enumerate(L):
        if l[0]=='F':
            m=re.match(r'F (\d+) t ([\d.]+) before: progress ([\d.]+) lasted ([\d.]+) of ([\d.]+) \| wanted (\d) \| (.*?) \| (.*)',l)
            if not m: continue
            n=int(m[1]); rob=[re.match(r'model (\d+) move (\d+) tick (-?\d+) (.) (\w+) steps (\d+) first (-?\d+) frozen (\d+) dir (\d+) speed (-?\d+)',x) for x in (m[7],m[8])]
            frames[n]=dict(t=float(m[2]),prog=float(m[3]),lasted=float(m[4]),est=float(m[5]),wanted=int(m[6]),rob=rob,seen=[[],[]],own=0,put=0); order.append(n)
        elif l[0]=='W':
            n=int(l.split()[1]); f=frames.get(n)
            if f: f['put' if l.split()[4]=='PUT' else 'own']+=1
            if 'GIVES' in l: tot['window gives up putting it together']+=1; ex['gives'].append((fn,l))
        elif l[0]=='S':
            w=l.split(); f=frames.get(int(w[1])); f and f['seen'][int(w[3])].append((w[5],int(w[7]),int(w[8])))
        elif l[0]=='O':
            m=re.search(r'over it: (\d+) pixels in (.*), with colours of robots: (\d+) and (\d+)',l); tot['refreshes with something painted over']+=1
            if int(m[3])+int(m[4])>20: tot['  of them with robot colours']+=1; ex['over'].append((fn,l,L[i-1][:0]))
    st=collections.defaultdict(lambda: collections.Counter())
    for a,b in zip(order,order[1:]+[None]):
        f=frames[a]
        for s in (0,1):
            r=f['rob'][s]
            if not r or r[1]!='0' or int(r[2]) not in MOVES: continue
            mv=MOVES[int(r[2])]; c=st[mv]; c['frames']+=1; steps=int(r[6])
            if not f['put'] and not f['own']: c['frame never on the window']+=1
            if f['own']: c['shown as the game draws it']+=1; ex['own '+mv].append((fn,a,r[0]))
            k=[x[0] for x in f['seen'][s]]; 
            if steps>1:
                n=[int(x.split('/')[0]) for x in k]
                if n!=sorted(n): c['steps back in time']+=1; ex['back'].append((fn,a,mv,n))
                c['steps made']+=steps; c['steps seen']+=len(set(n))
                if n: c['first step seen %d'%n[0]]+=1
    for mv,c in st.items():
        for k,v in c.items(): tot[mv+': '+k]+=v
    d=[f['lasted']-f['est'] for f in frames.values() if 0<f['lasted']<200]; d.sort()
    print(fn,len(order),'frames; real length minus expected, ms: 5%% %.1f median %.1f 95%% %.1f'%(d[len(d)//20],d[len(d)//2],d[-len(d)//20]))
for k,v in sorted(tot.items()): print('%6d  %s'%(v,k))
for k,v in ex.items(): print('--',k,len(v)); [print('    ',x) for x in v[:4]]
