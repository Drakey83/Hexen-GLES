"""His 12 sprite pages (1024 square, 683 KB each) as many 512 square ones (128 KB), things that belong together on one page.
The compressed blocks are moved as they are, each picture with every block its pixels are made from: not one pixel changes.
  python tools/repack_sprites.py out/kk/hexen src/hhexen-master/base/info.c"""
import sys,os,re,struct,glob
import numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)));import pvr3
D,info=sys.argv[1:3];N=128
def mort(n):t=pvr3.tw(n);return t[:,None]|(t[None,:]<<1)
b=open(D+'/sprites.idx','rb').read();n,np_=struct.unpack_from('<2i',b);R=[list(struct.unpack_from('<5h6B8s',b,8+24*i)) for i in range(n)]
P=[np.frombuffer(open(D+'/all_spr%d.pvr'%k,'rb').read(),'<u8',65536,44)[mort(256)] for k in range(12)]
t=open(info,encoding='latin1').read();O={s:i for i,s in enumerate(re.findall(r'"([A-Z0-9]{4})"',t[t.index('sprnames'):]))}
F={};old=[]
for i,r in enumerate(R):
    old.append(tuple(r[:5]))
    if r[0]>=12:continue
    x,y,w,h=r[1:5];bx=(x-3)//4;by=(y-3)//4;F.setdefault(r[-1][:4].decode('latin1'),[]).append((i,bx,by,(x+w-2)//4+2-bx,(y+h-2)//4+2-by))
class Page:
    def __init__(s):s.sky=[0]*N;s.put=[];s.area=0
    def find(s,w,h):
        best=None
        for x in range(N-w+1):
            y=max(s.sky[x:x+w])
            if y+h<=N and(best is None or y<best[0]):best=(y,x)
        return best
    def add(s,it):
        q=s.find(it[3],it[4])
        if not q:return False
        y,x=q;s.sky[x:x+it[3]]=[y+it[4]]*it[3];s.put.append((it,x,y));s.area+=it[3]*it[4];return True
pages=[]
for f in sorted(F,key=lambda f:O.get(f,999)):
    L=sorted(F[f],key=lambda a:(-a[4],-a[3]));a=sum(i[3]*i[4] for i in L)
    if a<N*N*.8:	# whole on one page if one of the last few has room
        done=False
        for p in pages[-4:]:
            sv=(p.sky[:],p.put[:],p.area)
            if all(p.add(i) for i in L):done=True;break
            p.sky,p.put,p.area=sv
        if done:continue
        p=Page();sv=None
        if all(p.add(i) for i in L):pages.append(p);continue
    p=Page();pages.append(p);L=sorted(F[f],key=lambda a:R[a[0]][-1])	# a big one: frame after frame
    for i in L:
        if not p.add(i):p=Page();pages.append(p);assert p.add(i)
os.makedirs(D+'/spr',exist_ok=True);[os.remove(f) for f in glob.glob(D+'/spr/*.pvr')];m=mort(N)
for k,p in enumerate(pages):
    g=np.zeros((N,N),'<u8')
    for (i,bx,by,w,h),x,y in p.put:
        r=R[i];src=P[r[0]];g[y:y+h,x:x+w]=src[np.ix_(np.arange(by,by+h)%256,np.arange(bx,bx+w)%256)];r[0]=k;r[1]+=(x-bx)*4;r[2]+=(y-by)*4
    o=np.zeros(N*N,'<u8');o[m]=g;open(D+'/spr/%d.pvr'%k,'wb').write(struct.pack('<11I',44,512,512,0,0x8319,N*N*8,4,0,0,0,1)+o.tobytes())
open(D+'/sprites.idx','wb').write(struct.pack('<2i',n,len(pages))+b''.join(struct.pack('<5h6B8s',*r) for r in R))
print('pages',len(pages),'of 128 KB =',len(pages)*128,'KB; filled',round(sum(p.area for p in pages)/len(pages)/N/N,2))
A=[pvr3.load(D+'/all_spr%d.pvr'%k) for k in range(12)];B=[pvr3.load(D+'/spr/%d.pvr'%k) for k in range(len(pages))];bad=0
for r,q in zip(R,old):
    if q[0]>=12:continue
    k,x,y,w,h=q;K,X,Y=r[:3]
    a=A[k][max(0,y-1):y+h+1,max(0,x-1):x+w+1];c=B[K][Y-min(1,y):Y+h+1,X-min(1,x):X+w+1]
    bad+=not np.array_equal(a,c[:a.shape[0],:a.shape[1]])
print('pictures not exactly his:',bad)
