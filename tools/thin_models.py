#!/usr/bin/env python3
"""Simpler versions of the models for things far away: out/md2/thin.bin, read by wm/hx_md2.c.
   python -I tools/thin_models.py [folder with hexen.txt and the .md2 files]
   Each version is a list of triangles in the .md2 format's own form over the model's own points, so every pose works with it.
   A point goes onto a neighbor of its own, the one that leaves the surface nearest to where it was (Garland and Heckbert's measure, in three poses); points where the picture is cut (two places in the skin) and those at an open edge only move along them."""
import os,struct,sys,math
from multiprocessing import Pool
FAR=((.5,3.0),(.25,6.0))	# down to what part of the triangles, unless something goes above this: the measure adds up over all planes round a point, so the surface itself moves much less
def cross(a,b):return(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def normal(p,q,r):
    n=cross([q[i]-p[i]for i in range(3)],[r[i]-p[i]for i in range(3)]);l=math.sqrt(sum(x*x for x in n));return(tuple(x/l for x in n),l/2)if l>1e-6 else(None,0)
def thin(path):
    b=open(path,'rb').read();h=struct.unpack('<17i',b[:68]);nv,nt,nf=h[6],h[8],h[10]
    T=[struct.unpack_from('<6H',b,h[13]+12*i)for i in range(nt)]
    uv=[struct.unpack_from('<2h',b,h[12]+4*i)for i in range(h[7])]
    # three poses: the first, one in the middle, the last
    P=[]
    for f in sorted({0,nf//2,nf-1}):
        o=h[14]+h[4]*f;s=struct.unpack_from('<6f',b,o);P.append([[b[o+40+4*v+k]*s[k]+s[3+k]for k in range(3)]for v in range(nv)])
    tri=[[(t[j],uv[t[3+j]])for j in range(3)]for t in T];tid={}
    for t in T:
        for j in range(3):tid.setdefault((t[j],uv[t[3+j]]),t[3+j])
    live=set(i for i,t in enumerate(tri)if len({c[0]for c in t})==3);of={v:set()for v in range(nv)}
    for i in live:
        for c in tri[i]:of[c[0]].add(i)
    # for each pose, each point's planes: of its triangles, and upright ones along open edges
    def plane(q,n,p):
        w=(*n,-sum(x*y for x,y in zip(n,p)));k=0
        for i in range(4):
            for j in range(i,4):q[k]+=w[i]*w[j]*(1 if i==j else 2);k+=1
    def dist(q,p):
        w=(*p,1.);k=0;s=0
        for i in range(4):
            for j in range(i,4):s+=q[k]*w[i]*w[j];k+=1
        return s
    Q=[[[0.]*10 for v in range(nv)]for p in P];ed={}
    for i in live:
        q=[c[0]for c in tri[i]]
        for j in range(3):ed.setdefault(frozenset((q[j],q[(j+1)%3])),[]).append(i)
    for z,p in enumerate(P):
        for i in live:
            q=[c[0]for c in tri[i]];n,_=normal(*[p[k]for k in q])
            if n is None:continue
            for k in q:plane(Q[z][k],n,p[k])
            for j in range(3):
                u,w=q[j],q[(j+1)%3]
                if len(ed[frozenset((u,w))])==1:
                    d=[p[w][k]-p[u][k]for k in range(3)];s=cross(n,d);l=math.sqrt(sum(x*x for x in s))
                    if l>1e-6:
                        s=[x/l for x in s];plane(Q[z][u],s,p[u]);plane(Q[z][w],s,p[u])
    def cost(a):
        """the cheapest neighbor to put point a onto"""
        best=(1e18,None);ring=of[a]
        if not ring:return best
        mine={c for i in ring for c in tri[i]if c[0]==a};around={}
        for i in ring:
            for c in tri[i]:
                if c[0]!=a:around.setdefault(c[0],[]).append((c,i))
        edge={v for v,x in around.items()if len(x)!=2}
        for v,x in around.items():
            if edge and(v not in edge or len(edge)!=2):continue     # an open edge only gets shorter along itself
            c={}
            for k,i in x:
                for j in tri[i]:
                    if j[0]==a:c[j]=k
            if set(c)!=mine:continue        # and a cut only along the cut: each side needs its own place in the skin
            e=0;ok=1
            for z,p in enumerate(P):
                e=max(e,dist(Q[z][a],p[v]))
                for i in ring:
                    q=[k[0]for k in tri[i]]
                    if v in q:continue
                    n0,_=normal(*[p[k]for k in q]);n1,_=normal(*[p[v if k==a else k]for k in q])
                    if n1 is None or n0 is not None and sum(x*y for x,y in zip(n0,n1))<.2:ok=0;break
                if not ok:break
            e+=1e-4*math.dist(P[0][a],P[0][v])
            if ok and e<best[0]:best=(e,c)
        return best
    C={v:cost(v)for v in range(nv)};out=[]
    for part,far in FAR:
        want=int(nt*part)
        while len(live)>want:
            a=min(C,key=lambda v:C[v][0])
            if C[a][1]is None or C[a][0]>far*far:break
            c=C[a][1];v=next(iter(c.values()))[0];touched={k[0]for i in of[a]for k in tri[i]}
            for i in list(of[a]):
                if v in[k[0]for k in tri[i]]:
                    live.discard(i)
                    for k in tri[i]:of[k[0]].discard(i)
                else:
                    tri[i]=[c[k]if k[0]==a else k for k in tri[i]];of[v].add(i)
            of[a]=set();C[a]=(1e18,None)
            for q in Q:q[v]=[x+y for x,y in zip(q[v],q[a])]
            for w in touched-{a}:C[w]=cost(w)
        out.append([[k[0]for k in tri[i]]+[tid[k]for k in tri[i]]for i in sorted(live)])
    return nt,out
def main():
    d=sys.argv[1]if len(sys.argv)>1 else os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','out','md2')
    names=sorted({l.split()[1]for l in open(os.path.join(d,'hexen.txt'))if l.startswith('M ')})
    with Pool(3)as pool:R=pool.map(thin,[os.path.join(d,n+'.md2')for n in names],chunksize=4)
    head=b'HXT1'+struct.pack('<i',len(names));at=len(head)+76*len(names);body=b'';tot=[0,0,0]
    for n,(nt,o)in zip(names,R):
        head+=struct.pack('<64s3i',n.encode(),at+len(body),len(o[0]),len(o[1]))
        for t in o[0]+o[1]:body+=struct.pack('<6H',*t)
        tot[0]+=nt;tot[1]+=len(o[0]);tot[2]+=len(o[1])
    open(os.path.join(d,'thin.bin'),'wb').write(head+body);print(len(names),'models; triangles',tot,'; file',(len(head)+len(body))//1024,'KB')
if __name__=='__main__':main()
