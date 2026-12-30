"""Reads his PowerVR textures (PVR v3 and v2, PVRTC 4 bpp, with see-through parts)."""
import struct,numpy as np
def tw(n):
    a=np.arange(n);r=np.zeros(n,int)
    for i in range(10):r|=((a>>i)&1)<<(2*i)
    return r
def dec(w,bw):
    t=tw(bw);ix=t[:,None]|(t[None,:]<<1);m=w[2*ix];c=w[2*ix+1].astype(np.int64)
    oa=(c>>15)&1;ob=(c>>31)&1
    A=np.where(oa[...,None]==1,np.stack([c>>10&31,c>>5&31,(c>>1&15)<<1|(c>>4&1),np.full_like(c,15)],-1),np.stack([(c>>8&15)<<1|(c>>11&1),(c>>4&15)<<1|(c>>7&1),(c>>1&7)<<2|(c>>2&3),(c>>12&7)<<1],-1))
    B=np.where(ob[...,None]==1,np.stack([c>>26&31,c>>21&31,c>>16&31,np.full_like(c,15)],-1),np.stack([(c>>24&15)<<1|(c>>27&1),(c>>20&15)<<1|(c>>23&1),(c>>16&15)<<1|(c>>19&1),(c>>28&7)<<1],-1))
    n=bw*4;p=(np.arange(n)-2)%n;b0=p//4;b1=(b0+1)%bw;f=(p%4)
    def up(X):
        X=X.astype(float);fy=f[:,None,None]/4;fx=f[None,:,None]/4
        r=(X[b0][:,b0]*(1-fx)+X[b0][:,b1]*fx)*(1-fy)+(X[b1][:,b0]*(1-fx)+X[b1][:,b1]*fx)*fy
        return r/np.array([31,31,31,15])*255
    y,x=np.mgrid[0:n,0:n];mod=(m[y//4,x//4]>>(2*(4*(y&3)+(x&3))).astype(np.uint32))&3;pt=(c&1)[y//4,x//4]
    k=np.where(pt==1,np.array([0,.5,.5,1])[mod],np.array([0,.375,.625,1])[mod])[...,None]
    o=up(A)*(1-k)+up(B)*k;o[...,3]=np.where((pt==1)&(mod==2),0,o[...,3]);return np.clip(o,0,255).astype(np.uint8)
def load(p):
    b=open(p,'rb').read()
    if b[:3]==b'PVR':h,w=struct.unpack_from('<II',b,24);o=52+struct.unpack_from('<I',b,48)[0]
    else:h,w=struct.unpack_from('<II',b,4);o=44
    return dec(np.frombuffer(b,'<u4',w*h//8,o),w//4)
