"""HexenGLES (Android, float) level files to HereticGLES's Pocket PC layout (16.16)."""
import struct,sys,os,glob,shutil
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kokak_fmt import flr,wal
lim=[0.0]
def fx(v):
    o=[]
    for x in v:
        lim[0]=max(lim[0],abs(x));assert abs(x)<32768,x
        o.append(int(round(x*65536)))
    return struct.pack('<%di'%len(o),*o)
def I(*v): return struct.pack('<%di'%len(v),*v)
def main(src,dst):
    os.makedirs(dst,exist_ok=True);n=0
    for p in sorted(glob.glob(src+'/*.flr')):
        o,_=flr(p,0);b=[I(len(o))]
        for h,subs in o:
            b.append(I(len(subs),*h))
            for m,box,vs in subs:
                b.append(I(m,len(vs)//2)+fx(box))
                for v in vs:b.append(fx(v[0:3]+v[7:9]+v[3:7]))   # his Pocket PC order: place, texture, color
        open(os.path.join(dst,os.path.basename(p)),'wb').write(b''.join(b));n+=1
    for p in sorted(glob.glob(src+'/*.wal')):
        o,_=wal(p,0);b=[I(len(o))]
        for L,ps in o:
            b.append(fx([L])+I(len(ps)))
            for g,uv,a,s,k in ps:b.append(fx(g)+fx(uv)+I(a,s)+bytes([k]))
        open(os.path.join(dst,os.path.basename(p)),'wb').write(b''.join(b));n+=1
    for p in sorted(glob.glob(src+'/*.sky')):
        b=open(p,'rb').read();f=struct.unpack('<%df'%(len(b)//4),b);i=struct.unpack('<%di'%(len(b)//4),b)
        # the sixth number is the level's middle + 7 x its size on Android, + a third of it on Pocket PC
        o,_=flr(p[:-4]+'.flr',0);y=[v[2] for _,su in o for _,_,vs in su for v in vs];far=(min(y)+max(y))/2+(max(y)-min(y))/3
        open(os.path.join(dst,os.path.basename(p)),'wb').write(fx(f[:1])+I(*i[1:3])+fx(f[3:5]+(far,)+f[6:]));n+=1
    for e in ('anm','tex'):
        for p in glob.glob(src+'/*.'+e):shutil.copy(p,dst);n+=1
    # read back in the Pocket PC layout and compare
    bad=0
    for e,fn in (('flr',flr),('wal',wal)):
        for p in glob.glob(src+'/*.'+e):
            a,_=fn(p,0);c,r=fn(os.path.join(dst,os.path.basename(p)),1)
            ok=r.o==len(r.b) and len(a)==len(c)
            if e=='wal':
                for (L,x),(M,y) in zip(a,c):
                    ok&=abs(L-M)<1e-3 and all(abs(s-t)<1e-4 for q,w in zip(x,y) for s,t in zip(q[0]+q[1],w[0]+w[1])) and [q[2:] for q in x]==[w[2:] for w in y]
            else:
                for (h,x),(k,y) in zip(a,c):
                    ok&=h==k and all(abs(s-t)<1e-4 for q,w in zip(x,y) for v,z in zip(q[2],w[2]) for s,t in zip(v[0:3]+v[7:9]+v[3:7],z))
            bad+=not ok
    print('written',n,'files; largest number',round(lim[0],1),'; read back wrong:',bad)
main(sys.argv[1],sys.argv[2])
