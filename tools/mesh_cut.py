"""Cuts a moving mesh down to a number of triangles: edges are pulled together onto corners that exist already, cheapest first,
the cost measured over several frames at once (quadrics), the picture's coordinates followed across its seams."""
import heapq
import numpy as np
def weld(V,tri):	# corners at the same place in every frame are one
    k=np.round(V.transpose(1,0,2).reshape(V.shape[1],-1),3);_,a,i=np.unique(k,axis=0,return_index=True,return_inverse=True);return V[:,a],i.reshape(-1)[tri]
def cut(V,tri,uv,uvi,want,eps=.01,sample=10):
    """V (frames, corners, 3), uv in 0..1; gives the triangles left: corner numbers, uv numbers"""
    ok=(tri[:,0]!=tri[:,1])&(tri[:,1]!=tri[:,2])&(tri[:,0]!=tri[:,2]);tri=tri[ok];uvi=uvi[ok]
    F=len(V);P=V[np.unique(np.linspace(0,F-1,min(F,sample)).round().astype(int))].astype(float);K,N=P.shape[:2];X=P[np.unique(np.linspace(0,K-1,min(K,4)).round().astype(int))]
    T=tri.tolist();U=uvi.tolist();alive=[True]*len(T);left=len(T);own=[set() for _ in range(N)]
    for i,t in enumerate(T):
        for v in t:own[v].add(i)
    A,B,C=(P[:,tri[:,c]] for c in range(3));n=np.cross(B-A,C-A);L=np.linalg.norm(n,axis=2);n/=np.maximum(L,1e-9)[...,None]
    pl=np.concatenate([n,-(n*A).sum(2)[...,None]],2);Q=np.zeros((N,K,4,4));q=pl[...,:,None]*pl[...,None,:]*(L[...,None,None]/2)
    for c in range(3):np.add.at(Q,tri[:,c],q.transpose(1,0,2,3))
    E={}
    for i,t in enumerate(T):
        for a,b in((0,1),(1,2),(2,0)):E.setdefault((min(t[a],t[b]),max(t[a],t[b])),[]).append(i)
    for (a,b),l in E.items():	# an open edge holds its place, and so does the rim of a sheet with two sides
        if len(l)==1 or (n[0,l].sum(0)**2).sum()<.05:
            e=P[:,b]-P[:,a];m=np.cross(e,n[:,l[0]]);w=np.linalg.norm(m,axis=1);m/=np.maximum(w,1e-9)[:,None]
            p=np.concatenate([m,-(m*P[:,a]).sum(1)[:,None]],1);g=p[:,:,None]*p[:,None,:]*(e**2).sum(1)[:,None,None];Q[a]+=g;Q[b]+=g
    H=np.concatenate([P,np.ones((K,N,1))],2).transpose(1,0,2);ver=[0]*N;face=lambda r:np.cross(X[:,r[:,1]]-X[:,r[:,0]],X[:,r[:,2]]-X[:,r[:,0]])
    def cost(u,v):
        h=H[v];return float(((Q[u]@h[:,:,None])[:,:,0]*h).sum()/K)+1e-5*float(((P[:,u]-P[:,v])**2).sum()/K)
    for lim,strict in [(8.**k*1e-3,s) for k in range(9) for s in(True,False)]:	# the least that shows first; for each step also across seams and sharper turns
        if left<=want and lim>eps:break
        heap=[]
        def push(u,v):heapq.heappush(heap,(cost(u,v),u,v,ver[u],ver[v]))
        for a,b in {(a,b) for i,t in enumerate(T) if alive[i] for a in t for b in t if a!=b}:push(a,b)
        while heap:
            c,u,v,a,b=heapq.heappop(heap)
            if a!=ver[u] or b!=ver[v] or not own[u]:continue
            if c>lim or left<=want and c>eps:break
            sh=own[u]&own[v]
            if not sh:continue
            rest=own[u]-sh;m={U[i][T[i].index(u)]:U[i][T[i].index(v)] for i in sh};bad=False
            for x in {U[i][T[i].index(u)] for i in rest}-set(m):
                if strict:bad=True;break
                o=[U[j][T[j].index(v)] for j in own[v]];d=[abs(uv[y]-uv[x]).sum() for y in o];k=int(np.argmin(d))
                if d[k]>.1:bad=True;break
                m[x]=o[k]
            if bad:continue
            nu={w for i in own[u] for w in T[i]};nv={w for i in own[v] for w in T[i]}
            if strict and len((nu&nv)-{u,v})>len(sh):continue
            if rest:
                r=np.array([T[i] for i in rest]);n0,n1=face(r),face(np.where(r==u,v,r));l=np.linalg.norm(n0,axis=2)*np.linalg.norm(n1,axis=2)
                if ((n0*n1).sum(2)<(.2 if strict else -.2)*l).any():continue
            for i in sh:
                alive[i]=False;left-=1
                for w in T[i]:own[w].discard(i)
            for i in rest:k=T[i].index(u);T[i][k]=v;U[i][k]=m[U[i][k]];own[v].add(i)
            own[u]=set();Q[v]+=Q[u];ver[u]+=1;ver[v]+=1
            for w in {w for i in own[v] for w in T[i]}-{v}:push(v,w);push(w,v)
    k=[i for i in range(len(T)) if alive[i]];return np.array([T[i] for i in k],int).reshape(-1,3),np.array([U[i] for i in k],int).reshape(-1,3)
