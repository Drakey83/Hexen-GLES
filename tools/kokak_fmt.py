"""Reads the converted level files of HereticGLES (16.16) and HexenGLES (float).

.wal  lines; each line: length, parts; each part (49 bytes): x1 top y1 x2 bottom y2, u1 v1 u2 v2, a, b, kind(byte)
.flr  sectors; each: count, floor texture, ceiling texture, then count pieces:
      GL mode (4 triangles, 5 strip, 6 fan), points, box, points for the floor then for the ceiling
"""
import struct,sys,os,glob
class R:
    def __init__(s,p,fx): s.b=open(p,'rb').read();s.o=0;s.fx=fx
    def i(s): v,=struct.unpack_from('<i',s.b,s.o);s.o+=4;return v
    def B(s): v=s.b[s.o];s.o+=1;return v
    def ns(s,k):
        v=struct.unpack_from('<%d%s'%(k,'i' if s.fx else 'f'),s.b,s.o);s.o+=4*k
        return [x/65536 for x in v] if s.fx else list(v)
def flr(p,fx):
    r=R(p,fx);out=[]
    for _ in range(r.i()):
        c=r.i();h=(r.i(),r.i());subs=[]
        assert 0<=c<5000,(r.o,'count',c)
        for _ in range(c):
            m,k=r.i(),r.i();assert m in(4,5,6) and 3<=k<2000,(r.o,'piece',m,k)
            box=r.ns(4);subs.append((m,box,[r.ns(9) for _ in range(2*k)]))
        out.append((h,subs))
    return out,r
def wal(p,fx):
    r=R(p,fx);out=[]
    for _ in range(r.i()):
        L=r.ns(1)[0];c=r.i();assert 0<=c<16,(r.o,'parts',c)
        out.append((L,[(r.ns(6),r.ns(4),r.i(),r.i(),r.B()) for _ in range(c)]))
    return out,r
if __name__=='__main__':
    for name,d,fx in (('HERETIC',sys.argv[1],1),('HEXEN',sys.argv[2],0)):
        for ext,fn in (('flr',flr),('wal',wal)):
            ok=0;bad=[];tot=0
            for p in sorted(glob.glob(d+'/*.'+ext)):
                try:
                    o,r=fn(p,fx)
                    if r.o==len(r.b): ok+=1;tot+=len(o)
                    else: bad.append((os.path.basename(p),'left',len(r.b)-r.o,'read',len(o)))
                except Exception as e: bad.append((os.path.basename(p),str(e)[-90:]))
            print(name,ext,'exact',ok,'items',tot,'not',len(bad),bad[:4])
