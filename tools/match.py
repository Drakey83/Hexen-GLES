"""Do his converted levels belong to this hexen.wad? Lines, places, sectors, and what the wall kinds mean."""
import sys,struct,collections,math
sys.path.insert(0,'tools')
from kokak_fmt import flr,wal
d=open(sys.argv[1],'rb').read();n,o=struct.unpack_from('<II',d,4)
N=[(bytes([d[o+16*i+8]&127])+d[o+16*i+9:o+16*i+16]).split(b'\0')[0].decode('latin1') for i in range(n)];P=[struct.unpack_from('<II',d,o+16*i) for i in range(n)]
print('level lumps',[x for x in N if x.startswith('MAP') and len(x)==5])
for M in [x for x in N if x.startswith('MAP') and len(x)==5]:
    m=N.index(M);G=lambda k:d[P[m+k][0]:P[m+k][0]+P[m+k][1]]
    ld=list(struct.iter_unpack('<3h6B2h',G(2)));sd=list(struct.iter_unpack('<2h8s8s8sh',G(3)));vx=list(struct.iter_unpack('<2h',G(4)));sc=list(struct.iter_unpack('<2h8s8s3h',G(8)))
    try:w,_=wal('kokak/OpenGLES2/hexen/%s.wal'%M.lower(),0);f,_=flr('kokak/OpenGLES2/hexen/%s.flr'%M.lower(),0)
    except FileNotFoundError:print(M,'no file');continue
    pos=0;K=collections.defaultdict(collections.Counter)
    for l,(L,ps) in zip(ld,w):
        a,b=vx[l[0]],vx[l[1]];pos+=abs(math.dist(a,b)-L)<.2
        F=sc[sd[l[9]][5]];B=sc[sd[l[10]][5]] if l[10]>=0 else None
        for g,uv,t,s,k in ps:
            top,bot=g[1],g[4];r='?'
            if B is None:r='solid' if (top,bot)==(F[1],F[0]) else '?'
            else:
                if top==max(F[1],B[1]) and bot==min(F[1],B[1]):r='upper'
                elif top==max(F[0],B[0]) and bot==min(F[0],B[0]):r='lower'
                elif top<=min(F[1],B[1]) and bot>=max(F[0],B[0]):r='middle'
            side='front' if abs(abs(g[0])-abs(a[0]))<.1 and abs(g[2]-a[1])<.1 else 'back'
            K[k][r+' '+side+(' b=F' if s==sd[l[9]][5] else '')]+=1
    fl=sum(all(abs(v[1]-sc[i][0])<.1 for v in vs[:len(vs)//2]) and all(abs(v[1]-sc[i][1])<.1 for v in vs[len(vs)//2:]) for i,(h,su) in enumerate(f) if i<len(sc) for _,_,vs in su)
    print(M,'lines',len(ld),len(w),'same place',pos,'sectors',len(sc),len(f),'floor pieces right',fl,'of',sum(len(s) for _,s in f));print('  kinds',{k:c.most_common(5) for k,c in K.items()})
    print('  line0',vx[ld[0][0]],vx[ld[0][1]],w[0]);print('  first floor vertex',f[0][1][0][2][0])
