"""A standard MD2 made by numbers, to test wm/hx_md2.c: a body with its nose toward the way it faces, two frames. Not for the game.
  python tools/test_model.py <folder: OpenGLES/md2>"""
import struct,sys,os,math
D=sys.argv[1];os.makedirs(D,exist_ok=True);V=[];T=[]
def box(x0,x1,y0,y1,z0,z1):
    b=len(V);V.extend((x,y,z) for z in(z0,z1) for x,y in((x0,y0),(x1,y0),(x1,y1),(x0,y1)))
    for q in((0,1,2,3),(7,6,5,4),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)):T.append((b+q[0],b+q[1],b+q[2]));T.append((b+q[0],b+q[2],b+q[3]))
box(-8,8,-14,14,20,52);box(-5,5,-12,-4,0,20);box(-5,5,4,12,0,20);box(-6,6,-6,6,52,66);box(6,30,-2,2,56,60)
st=[(0,0),(255,0),(255,255),(0,255)];tr=b''.join(struct.pack('<6H',*t,*(v%4 for v in t)) for t in T);fr=b''
for k in range(2):
    W=[(x+(6*k if z<=20 and y<0 else 0),y,z+4*k) for x,y,z in V];lo=[min(v[i] for v in W) for i in range(3)];s=[(max(v[i] for v in W)-lo[i])/255 for i in range(3)]
    fr+=struct.pack('<6f16s',*s,*lo,b'f%d'%k)+b''.join(struct.pack('<4B',*(round((v[i]-lo[i])/s[i]) for i in range(3)),j%162) for j,v in enumerate(W))
fs=len(fr)//2;a=68;b=a+16;c=b+len(tr);h=[0x32504449,8,256,256,fs,0,len(V),4,len(T),0,2,a,a,b,c,c+len(fr),c+len(fr)]
open(D+'/test.md2','wb').write(struct.pack('<17I',*h)+b''.join(struct.pack('<2H',*s) for s in st)+tr+fr);print(len(V),len(T),fs)
