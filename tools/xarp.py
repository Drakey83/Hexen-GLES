"""Reads the XARP pack's models and skins, and Hexen's own sprites, for xarp_to_ppc.py."""
import os,re,glob,struct
import numpy as np
from PIL import Image
class Files:	# names in the .ded differ from the disk in case and ending
    def __init__(s,root):
        s.f={}
        for p in glob.glob(root+'/*/Data/jHexen/Models/**/*',recursive=True):
            if os.path.isfile(p):s.f.setdefault(p.replace('\\','/').split('/Models/',1)[1].lower(),p)
    def find(s,n,ext):
        n=n.replace('\\','/').lower().strip('/');b=n
        for e in('.md2','.dmd','.png','.pcx','.tga'):
            if b.endswith(e):b=b[:-4]
        for e in ext:
            if b+e in s.f:return s.f[b+e]
        return None
class Mesh:pass
def load(path):
    """frames: {name: (V,3)}, tri: (T,3) corners, uvi: (T,3) into uv (0..1), skins"""
    b=open(path,'rb').read();m=Mesh();m.path=path;I=lambda o,n:struct.unpack_from('<%di'%n,b,o)
    if b[:4]==b'IDP2':
        _,_,sw,sh,fs,nsk,nv,nst,nt,ng,nf,osk,ost,otr,ofr,ogl,_=I(0,17)
        T=np.frombuffer(b,'<u2',6*nt,otr).reshape(-1,6).astype(int);m.tri=T[:,:3];m.uvi=T[:,3:]
        m.uv=np.frombuffer(b,'<i2',2*nst,ost).reshape(-1,2)/np.array([sw,sh],float);vs=4
    elif b[:4]==b'DMDM':
        assert I(4,1)[0]==1,path;o=12;h=None
        while True:
            t,l=I(o,2)
            if t==0:break
            if t==1:h=I(o+8,13)
            o+=8+l
        sw,sh,fs,nsk,nv,nst,nf,nl,osk,ost,ofr,olod,_=h
        nt,ng,otr,ogl=I(olod,4);T=np.frombuffer(b,'<u2',6*nt,otr).reshape(-1,6).astype(int);m.tri=T[:,:3];m.uvi=T[:,3:]
        m.uv=np.frombuffer(b,'<i2',2*nst,ost).reshape(-1,2)/np.array([sw,sh],float);vs=5
        if not nst or m.uvi.max()>=nst:raise ValueError('coords '+path)
    else:raise ValueError('not a model '+path)
    m.skins=[b[osk+64*i:osk+64*i+64].split(b'\0')[0].decode('latin1') for i in range(nsk)];m.frames={};m.names=[]
    for i in range(nf):
        o=ofr+i*fs;s=np.frombuffer(b,'<f4',6,o);n=b[o+24:o+40].split(b'\0')[0].decode('latin1').lower()
        v=np.frombuffer(b,np.uint8,vs*nv,o+40).reshape(nv,vs)[:,:3]*s[:3].astype(float)+s[3:]
        m.names.append(n);m.frames.setdefault(n,v)
    return m
def skin(F,m,s):	# the picture one sub-model wears
    d=os.path.dirname(m.path).replace('\\','/').split('/Models/',1)[1];E=('.png','.pcx','.tga')
    n=s.get('skin file')
    if n:
        p=F.find(n,E) or F.find(d+'/'+n,E)
        if p:return p
    k=int(s.get('skin',0));L=m.skins[k:k+1]+m.skins[:1]
    for n in L+[os.path.basename(m.path)[:-4]]:
        p=F.find(d+'/'+os.path.basename(n.replace('\\','/')),E) or F.find(n,E)
        if p:return p
    p=glob.glob(os.path.dirname(m.path)+'/*.png');return p[0] if len(p)==1 else None
def picture(p,C={}):	# a skin as RGBA; the old packs' pure cyan or pink means nothing there
    if p not in C:
        a=np.array(Image.open(p).convert('RGBA'));k=(a[...,0]<40)&(a[...,1]>215)&(a[...,2]>215)|(a[...,0]>215)&(a[...,1]<40)&(a[...,2]>215);a[k]=0;C.clear();C[p]=a
    return C[p]
class Game:	# hexen.wad's sprites and the game's list of states
    def __init__(s,wad,src):
        d=s.d=open(wad,'rb').read();n,o=struct.unpack_from('<II',d,4);s.L=[(d[o+16*i+8:o+16*i+16].split(b'\0')[0].decode('latin1'),)+struct.unpack_from('<II',d,o+16*i) for i in range(n)]
        N=[x[0] for x in s.L];p=s.L[N.index('PLAYPAL')][1];s.pal=np.frombuffer(d,np.uint8,768,p).reshape(256,3);a,e=N.index('S_START')+1,N.index('S_END');s.spr={x[0]:x[1] for x in s.L[a:e]}
        h=open(src+'/include/info.h',encoding='latin1').read();e=h[h.index('S_NULL,'):h.index('NUMSTATES')];s.names=re.findall(r'\b(S_\w+)\s*,',e);s.num={n:i for i,n in enumerate(s.names)}
        c=open(src+'/base/info.c',encoding='latin1').read();s.states=[(a,int(b)&0x7fff,int(b)>>15,int(t)) for a,b,t in re.findall(r'\{\s*SPR_(\w{4})\s*,\s*(\d+)\s*,\s*(-?\d+)\s*,[^}]*\}\s*,?\s*//\s*S_',c)]
        assert len(s.states)==len(s.names),(len(s.states),len(s.names))
    def lump(s,state,rot='1'):
        p,f,_,_=s.states[state];q=p+chr(65+f)
        for r in('0',rot):
            for n in s.spr:
                if n==q+r or n[:4]==p and n[4:6]==q[4]+r or n[:4]==p and n[6:8]==q[4]+r:return n
        return None
    def head(s,l):return struct.unpack_from('<4h',s.d,s.spr[l])	# w, h, left, top
    def picture(s,l):
        q=s.spr[l];w,h=struct.unpack_from('<2h',s.d,q);a=np.zeros((h,w,4),np.uint8)
        for x in range(w):
            r=q+struct.unpack_from('<i',s.d,q+8+4*x)[0]
            while s.d[r]!=255:
                n=s.d[r+1];a[s.d[r]:s.d[r]+n,x,:3]=s.pal[np.frombuffer(s.d,np.uint8,n,r+3)];a[s.d[r]:s.d[r]+n,x,3]=255;r+=n+4
        return a
