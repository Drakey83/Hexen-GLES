import sys;sys.path.insert(0,'tools')
from kokak_fmt import *
import collections
W=sys.argv[1];d=open(W+'/HERETIC.WAD','rb').read();n,o=struct.unpack_from('<II',d,4)
N=[d[o+16*i+8:o+16*i+16].rstrip(b'\0') for i in range(n)];P=[struct.unpack_from('<II',d,o+16*i) for i in range(n)]
K=collections.Counter()
for M in ('E1M1','E1M2','E2M3'):
    m=N.index(M.encode());lump=lambda k:d[P[m+k][0]:P[m+k][0]+P[m+k][1]]
    ld=list(struct.iter_unpack('<7h',lump(2)));sd=list(struct.iter_unpack('<2h8s8s8sh',lump(3)));sc=list(struct.iter_unpack('<2h8s8s3h',lump(8)))
    try: w,_=wal(W+'/OpenGLES/heretic/'+M+'.wal',1)
    except Exception as e: print(M,e);continue
    ta=collections.defaultdict(collections.Counter);hits=0;tot=0
    for l,(L,ps) in zip(ld,w):
        for g,uv,a,b,k in ps:
            K[k]+=1;tot+=1
            secs=[sd[s][5] for s in l[5:7] if s>=0];hits+=b in secs
            for s in l[5:7]:
                if s>=0:
                    for t in sd[s][2:5]:
                        t=t.rstrip(b'\0')
                        if t!=b'-':ta[a][t]+=1
    print(M,'parts',tot,'b is a sector of the line',hits);print('  a ->',{a:c.most_common(2) for a,c in list(ta.items())[:6]})
    f,_=flr(W+'/OpenGLES/heretic/'+M+'.flr',1)
    fl=collections.defaultdict(collections.Counter)
    for (h,_),s in zip(f,sc): fl[h[0]][s[2].rstrip(b'\0')]+=1;fl[h[1]][s[3].rstrip(b'\0')]+=1
    print('  floor ids clean',sum(len(c)==1 for c in fl.values()),'of',len(fl))
print('kinds',K)
