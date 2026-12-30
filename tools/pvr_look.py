import sys,struct,time;sys.path.insert(0,'tools/pvrtc')
import numpy as np,pvrtc
from PIL import Image
b=open(sys.argv[1],'rb').read();h=struct.unpack_from('<11I',b);H,W=h[1],h[2];bw=W//4
w=np.frombuffer(b,'<u4',bw*bw*2,44).reshape(-1,2);out=[]
def tw(x,y,s):
    r=0
    for i in range(10): r|=((x>>i&1)<<(2*i+(1 if s else 0)))|((y>>i&1)<<(2*i+(0 if s else 1)))
    return r
for s in(1,0):
    idx=np.array([[tw(x,y,s) for x in range(bw)] for y in range(bw)]);m=w[idx,0];c=w[idx,1]
    qa=np.stack([c>>10&31,c>>5&31,c>>1&15],-1).astype(int);qb=np.stack([c>>26&31,c>>21&31,c>>16&31],-1).astype(int)
    mod=np.zeros((W,W),int)
    for y in range(4):
        for x in range(4):mod[y::4,x::4]=m>>(2*(4*y+x))&3
    im=np.clip(pvrtc.decode(qa,qb,mod),0,255).astype('uint8');out.append(im);print('x in odd bits' if s else 'y in odd bits','roughness',np.abs(np.diff(im.astype(int),axis=1)).mean().round(2))
Image.fromarray(np.concatenate(out,1)).resize((W*4,W*2),0).save(sys.argv[2])
