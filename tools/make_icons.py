"""Icons to choose from: 1, 2 cut from your own game's title art (private builds only), 3, 4 drawn here (free to publish).
  python tools/make_icons.py            writes out/icon/1..4.ico and out/icon/choices.png
Needs out/icon/raw_TITLE.png and out/icon/p_M_HTIC.png for 1 and 2 (taken from the game file)."""
import os,math
import numpy as np
from PIL import Image,ImageDraw,ImageFilter,ImageFont,ImageEnhance
O='out/icon/';N=512
def rounded(im,r=70):
    m=Image.new('L',(N,N));ImageDraw.Draw(m).rounded_rectangle((4,4,N-5,N-5),r,fill=255);im=im.convert('RGBA');im.putalpha(m);return im
def fire(seed,w=N,h=N):
    rng=np.random.default_rng(seed);a=np.zeros((h,w))
    for k,s in((4,1.),(8,.6),(16,.4),(32,.22),(64,.12)):
        a+=s*np.asarray(Image.fromarray((rng.random((k+1,k+1))*255).astype('uint8')).resize((w,h),3),float)/255
    a=(a-a.min())/(a.max()-a.min());y=np.linspace(0,1,h)[:,None];x=np.linspace(-1,1,w)[None]
    v=np.clip(a*1.25-.15+.35*(1-np.abs(y-.5)*2)-.35*x*x,0,1)
    return Image.fromarray(np.dstack([np.clip(v*2.1,0,1)*235,np.clip(v*1.9-.75,0,1)*190,np.clip(v*2-1.5,0,1)*90]).astype('uint8'))
def glow(im,x,y,r,c,p=1.):
    yy,xx=np.mgrid[0:N,0:N];d=np.clip(1-np.hypot(xx-x,yy-y)/r,0,1)**2*p;a=np.asarray(im.convert('RGB'),float);return Image.fromarray(np.clip(a+d[...,None]*np.array(c),0,255).astype('uint8'))
def one():
    t=Image.open(O+'raw_TITLE.png').crop((93,66,223,196)).resize((N,N),Image.LANCZOS);return rounded(ImageEnhance.Contrast(ImageEnhance.Brightness(t).enhance(1.15)).enhance(1.1))
def two():
    x=Image.open(O+'p_M_HTIC.png').crop((38,0,94,52));s=max(x.size);q=Image.new('RGBA',(s,s));a=np.array(x);hot=(a[...,0]>1.7*a[...,1]+8)&(a[...,0]>60)&(a[...,3]>0);near=np.asarray(Image.fromarray((hot*255).astype('uint8')).filter(ImageFilter.MedianFilter(3)).filter(ImageFilter.MaxFilter(3)))>0;red=near&(hot|(a[...,:3].sum(2)<70));a[...,3]=np.where(red,a[...,3],0)
    q.paste(Image.fromarray(a),((s-x.width)//2,(s-x.height)//2));q=q.resize((470,470),Image.LANCZOS)
    b=Image.new('RGB',(N,N),(26,20,17));b=glow(b,256,256,330,(110,60,28));b=b.convert('RGBA');b.alpha_composite(q,(21,21));return rounded(b)
def three():
    b=fire(7);b=glow(b,256,170,300,(120,30,0));d=ImageDraw.Draw(b)
    d.polygon([(40,512),(64,400),(118,330),(178,286),(166,190),(196,108),(256,62),(316,108),(346,190),(334,286),(394,330),(448,400),(472,512)],fill=(16,9,9))
    d.line([(178,286),(166,190),(196,108),(256,62),(316,108),(346,190),(334,286)],fill=(120,52,24),width=11,joint='curve')
    d.line([(64,400),(118,330),(178,286)],fill=(96,38,18),width=10,joint='curve');d.line([(448,400),(394,330),(334,286)],fill=(96,38,18),width=10,joint='curve')
    d.polygon([(200,190),(222,122),(256,96),(290,122),(312,190),(296,262),(256,296),(216,262)],fill=(3,2,2))
    for s in(-1,1):d.polygon([(256+s*12,204),(256+s*48,182),(256+s*42,208),(256+s*22,216)],fill=(255,66,24))
    b=glow(b,226,200,46,(230,30,10),.8);b=glow(b,286,200,46,(230,30,10),.8);b=glow(b,256,404,170,(30,210,50));b=glow(b,256,404,66,(230,255,190),1.6);return rounded(b)
def four():
    b=Image.new('RGB',(N,N),(20,20,26));b=glow(b,256,256,340,(50,56,96));b=b.convert('RGBA');d=ImageDraw.Draw(b);c=256
    P=lambda r,k,n=6,o=0:(c+r*math.cos(math.pi*2*(k+o)/n-math.pi/2),c+r*math.sin(math.pi*2*(k+o)/n-math.pi/2))
    for k in range(6):
        f=lambda r,o:P(r,k,6,o);L=(1.25,1.0,.7,.5,.72,1.05)[k];m=lambda *v:tuple(int(min(255,x*L)) for x in v)
        d.polygon([P(236,k),P(236,k+1),P(160,k+1),P(160,k)],fill=m(142,136,128));d.polygon([P(182,k),P(182,k+1),P(160,k+1),P(160,k)],fill=m(74,68,66))
        d.polygon([P(160,k),P(160,k+1),P(88,k+1),P(88,k)],fill=m(28,66,196))
    d.polygon([P(88,k) for k in range(6)],fill=(46,104,236));d.polygon([P(88,5),P(88,0),P(88,1),(c+20,c-10)],fill=(112,166,255))
    for k in range(6):
        x,y=P(209,k);d.ellipse((x-24,y-24,x+24,y+24),fill=(58,52,50));d.ellipse((x-19,y-21,x+15,y+13),fill=(184,176,164));d.line([P(88,k),P(160,k)],fill=(120,170,255),width=5)
    r=glow(b,190,150,120,(150,170,200),.7).convert('RGBA');return rounded(r)
def small(im,s):
    q=im.resize((s,s),Image.LANCZOS);a=q.getchannel('A').point(lambda v:255 if v>127 else 0);r=q.convert('RGB').filter(ImageFilter.UnsharpMask(.6,70,0)).convert('RGBA');r.putalpha(a);return r
def ico(ims,p):	# plain pictures, no PNG: Windows Mobile knows no other
    import struct
    h=struct.pack('<HHH',0,1,len(ims));o=6+16*len(ims);D=b''
    for im in ims:
        s=im.width;a=np.array(im)[::-1];x=np.dstack([a[...,2],a[...,1],a[...,0]]);x[a[...,3]==0]=0;pad=(-3*s)%4;px=b''.join(r.tobytes()+b'\0'*pad for r in x)
        w=(s+31)//32*4;m=b''.join(np.packbits(r==0).tobytes().ljust(w,b'\0') for r in a[...,3]);q=struct.pack('<IiiHHIIiiII',40,s,2*s,1,24,0,len(px)+len(m),0,0,0,0)+px+m
        h+=struct.pack('<BBBBHHII',s,s,0,0,1,24,len(q),o+len(D));D+=q
    open(p,'wb').write(h+D)
if __name__=='__main__':
    os.makedirs(O,exist_ok=True);S=Image.new('RGB',(1240,470),(38,52,84));d=ImageDraw.Draw(S);F=lambda s:ImageFont.truetype('arial.ttf',s)
    for i,f in enumerate((one,two,three,four)):
        im=f();v=[small(im,s) for s in(64,32,16)];ico(v,O+'%d.ico'%(i+1));x=20+305*i;S.paste(v[0].resize((256,256),0),(x,60),v[0].resize((256,256),0))
        d.text((x,15),'%d'%(i+1),font=F(32),fill='white');S.paste(v[0],(x,350),v[0]);S.paste(v[1],(x+90,366),v[1]);d.text((x,424),'real size, big and small',font=F(15),fill=(190,200,220))
    S.save(O+'choices.png')
