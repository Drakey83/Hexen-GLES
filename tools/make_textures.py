"""Makes the Pocket PC textures from hexen.wad, in HereticGLES's own kinds:
square and solid: PVRTC 4 bpp; the rest: 16-bit with one see-through bit. Every size down to 1x1.
  python tools/make_textures.py hexen.wad out-folder [names]"""
import sys,os,struct
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'pvrtc'))
import numpy as np,pvrtc
from PIL import Image
from concurrent.futures import ProcessPoolExecutor
def p2(x):
    a=1
    while a<x:a*=2
    return a
def half(a):
    h,w=a.shape[:2];a=a.astype(float)
    if h>1:a=(a[0::2]+a[1::2])/2
    if w>1:a=(a[:,0::2]+a[:,1::2])/2
    return a
def job(t):
    name,rgb,al,out=t[:4];plain=len(t)>4;h,w=rgb.shape[:2];W,H=p2(w),p2(h)
    if (W,H)!=(w,h):
        rgb=np.asarray(Image.fromarray(rgb).resize((W,H),Image.BICUBIC));al=np.asarray(Image.fromarray(al).resize((W,H),Image.NEAREST))
    solid=al.min()>0;pv=solid and W==H and W>=8 and not plain;lv=[];q=None
    m=(al>0).astype(float)[...,None];c=rgb.astype(float)*m
    while True:
        im=np.clip(c/np.maximum(m,1e-6),0,255);hh,ww=im.shape[:2]
        if pv:
            a=im.round().astype(np.uint8)
            if ww<8:a=np.tile(a,(8//ww,8//ww,1))
            qa,qb,mod=pvrtc.encode(a)
            if q is None:q=pvrtc.psnr(a,np.clip(pvrtc.decode(qa,qb,mod),0,255))
            if q<28 and not plain:return job((name,t[1],t[2],out,True))	# too rough compressed: keep it 16-bit
            lv.append(pvrtc.pack_blocks(qa,qb,mod).tobytes())
        else:
            v=(im/255*31).round().astype(np.uint16);lv.append((v[...,0]<<11|v[...,1]<<6|v[...,2]<<1|(m[...,0]>=.5)).astype('<u2').tobytes())
        if ww==1 and hh==1:break
        c,m=half(c),half(m)
    b=b''.join(lv);hd=(44,H,W,len(lv)-1,0x319 if pv else 0x111,len(b),4 if pv else 16)+((0,0,0,0) if pv else (0xf800,0x7c0,0x3e,1))
    open(os.path.join(out,name+'.pvr'),'wb').write(struct.pack('<11I',*hd)+b);return name,pv,q,len(b)
def names(wad):	# all the names main() can make from it, near enough: what is not a picture is passed over there
    d=open(wad,'rb').read();n,o=struct.unpack_from('<II',d,4);N=[(d[o+16*i+8:o+16*i+16].split(b'\0')[0],)+struct.unpack_from('<II',d,o+16*i) for i in range(n)];k=[x[0] for x in N]
    F=[(bytes([x[0][0]&127])+x[0][1:]).decode('latin1').upper() for x in N[k.index(b'F_START')+1:k.index(b'F_END')] if x[2]==4096]
    p,l=next(x[1:] for x in N if x[0]==b'TEXTURE1');T=d[p:p+l];return F+[T[q:q+8].split(b'\0')[0].decode().upper() for q in struct.unpack_from('<%di'%struct.unpack_from('<i',T)[0],T,4)]
def main():
    d=open(sys.argv[1],'rb').read();out=sys.argv[2];os.makedirs(out,exist_ok=True);n,o=struct.unpack_from('<II',d,4)
    D=[((bytes([d[o+16*i+8]&127])+d[o+16*i+9:o+16*i+16]).split(b'\0')[0].decode('latin1').upper(),)+struct.unpack_from('<II',d,o+16*i) for i in range(n)]
    L={a:d[p:p+s] for a,p,s in D};pal=np.frombuffer(L['PLAYPAL'][:768],np.uint8).reshape(256,3);J=[];N=[x[0] for x in D]
    for i in range(N.index('F_START'),N.index('F_END')):
        if D[i][2]==4096:J.append((N[i],pal[np.frombuffer(d,np.uint8,4096,D[i][1]).reshape(64,64)],np.full((64,64),255,np.uint8),out))
    pn=L['PNAMES'];P=[pn[4+8*i:12+8*i].split(b'\0')[0].decode().upper() for i in range(struct.unpack_from('<i',pn)[0])];T=L['TEXTURE1'];miss=set()
    for i in range(struct.unpack_from('<i',T)[0]):
        q,=struct.unpack_from('<i',T,4+4*i);nm=T[q:q+8].split(b'\0')[0].decode().upper();w,h=struct.unpack_from('<2h',T,q+12);c,=struct.unpack_from('<h',T,q+20)
        ix=np.zeros((h,w),int);al=np.zeros((h,w),np.uint8)
        for k in range(c):
            x0,y0,pi=struct.unpack_from('<3h',T,q+22+10*k);p=L.get(P[pi])
            if p is None:miss.add(P[pi]);continue
            pw,=struct.unpack_from('<h',p)
            for x in range(pw):
                if not 0<=x0+x<w:continue
                a,=struct.unpack_from('<i',p,8+4*x)
                while p[a]!=255:
                    for y in range(p[a+1]):
                        if 0<=y0+p[a]+y<h:ix[y0+p[a]+y,x0+x]=p[a+3+y];al[y0+p[a]+y,x0+x]=255
                    a+=p[a+1]+4
        if al.any():J.append((nm,pal[ix],al,out))
    if len(sys.argv)>3:J=[j for j in J if j[0] in sys.argv[3:]]
    J.sort(key=lambda t:-t[1].size)
    with ProcessPoolExecutor(5) as e:R=list(e.map(job,J,chunksize=2))
    q=sorted((r[2],r[0]) for r in R if r[1]);print('made',len(R),'compressed',len(q),'16-bit',len(R)-len(q),'KB',sum(r[3] for r in R)>>10,'worst',q[:4],'middle',q[len(q)//2:][:1],'patches missing',len(miss))
if __name__=='__main__':main()
