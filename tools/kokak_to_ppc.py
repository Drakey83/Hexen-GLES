"""Kokak's Android files (his _hexen_PVR.zip, unpacked) to his Pocket PC layout: textures, skies, sprite pages.
  python tools/kokak_to_ppc.py kokak2/OpenGLES2/hexen hexen.wad out-folder haze.pvr"""
import sys,os,struct,glob,shutil
from concurrent.futures import ProcessPoolExecutor
import numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)));import pvr3
def one(t):
    src,dst=t;b=open(src,'rb').read();v,fl,pf,cs,ct,h,w,d,ns,nf,mm,md=struct.unpack_from('<IIQIIIIIIIII',b)
    assert pf==3 and w==h,src
    body=b[52+md:];a=pvr3.load(src)[...,3];al=int((a<128).mean()>.002)
    need=sum(max(8,w>>i)**2//2 for i in range(mm));assert len(body)>=need,(src,len(body),need)
    open(dst,'wb').write(struct.pack('<11I',44,h,w,mm-1,0x319|(0x8000 if al else 0),need,4,0,0,0,al)+body[:need]);return os.path.basename(dst),al
def main():
    D,wad,out,haze=sys.argv[1:5];os.makedirs(out,exist_ok=True);J=[]
    for f in glob.glob(D+'/*.pvr'):J.append((f,os.path.join(out,os.path.basename(f))))
    for s in os.listdir(D+'/Skies'):
        os.makedirs(out+'/skies/'+s,exist_ok=True)
        for i,f in enumerate(sorted(os.listdir(D+'/Skies/'+s))):J.append((D+'/Skies/%s/%s'%(s,f),out+'/skies/%s/sky%d.pvr'%(s,i+1)))
    with ProcessPoolExecutor(5) as e:R=list(e.map(one,J,chunksize=8))
    print('textures',len(R),'with see-through parts',sum(a for _,a in R))
    # sprite index: per game sprite: page, x, y, w, h (5 shorts), its glow (r g b, how much of it is bright, where: across and down), 8-letter name
    b=open(D+'/allSprs.spr','rb').read();I=struct.unpack('<%di'%(len(b)//4),b);n=I[0];p=1;P=[]
    for k in range(n):
        w,h,c=I[p:p+3];p+=3;P.append([I[p+5*i:p+5*i+5] for i in range(c)]);p+=5*c;p+=1+5*I[p]
    c=I[p];p+=1;M={}
    for i in range(c-1):
        l,m1,pg,ix=I[p+4*i:p+4*i+4];assert m1==-1
        if 0<=pg<n and 0<=ix<len(P[pg]):x,y,w,h=P[pg][ix][:4];M[l]=(pg,x+1,y+1,w-2,h-2) # his pictures have a one-pixel border
    d=open(wad,'rb').read();nn,o=struct.unpack_from('<II',d,4);L=[(d[o+16*i+8:o+16*i+16].split(b'\0')[0].decode('latin1'),)+struct.unpack_from('<II',d,o+16*i) for i in range(nn)];N=[x[0] for x in L]
    pp=L[N.index('PLAYPAL')][1];pal=np.frombuffer(d,np.uint8,768,pp).reshape(256,3).astype(float);a,e=N.index('S_START')+1,N.index('S_END');ok=bad=0;rec=b'';badl=[]
    for k in range(a,e):
        q=L[k][1];w,h=struct.unpack_from('<2h',d,q);px=[]
        for x in range(w):
            r=q+struct.unpack_from('<i',d,q+8+4*x)[0]
            while d[r]!=255:px+=[(x,d[r]+j,d[r+3+j]) for j in range(d[r+1])];r+=d[r+1]+4
        g=(0,0,0,0,128,128)
        if px:
            c3=pal[np.array([v for _,_,v in px])];lum=c3.max(1);hot=lum>150
            if hot.any():
                wt=np.where(hot,(lum/255)**8,0);m=(c3*wt[:,None]).sum(0)/wt.sum();t=m/max(m.max(),1)*255;xy=np.array([(u,v) for u,v,_ in px]);c=(xy*wt[:,None]).sum(0)/wt.sum()
                g=tuple(int(v) for v in t)+(int(hot.sum()*255/(w*h)),int(c[0]*255/w),min(255,int(c[1]*255/h)))
        s=M.get(k-a)
        if s and s[3:]==(w,h):ok+=1
        else:bad+=1;badl.append((N[k],s,(w,h)));s=(255,0,0,w,h)
        rec+=struct.pack('<5h6B8s',*s,*(min(255,v) for v in g),N[k].encode('latin1'))
    open(out+'/sprites.idx','wb').write(struct.pack('<2i',e-a,n)+rec);print('sprites',e-a,'found on his pages',ok,'not',bad,badl[:6])
    for q in('TFOGA0','TRCHA0','CANDA0','FX00A1','WLTRA0'):
        if q in N:i=N.index(q)-a;print(q,struct.unpack('<5h6B8s',rec[24*i:24*i+24]))
    shutil.copy(haze,out+'/haze.pvr')
if __name__=='__main__':main()
