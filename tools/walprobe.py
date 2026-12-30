import struct,sys
W=sys.argv[1]
d=open(W+'/HERETIC.WAD','rb').read();n,o=struct.unpack_from('<II',d,4)
N=[d[o+16*i+8:o+16*i+16].rstrip(b'\0') for i in range(n)];P=[struct.unpack_from('<II',d,o+16*i) for i in range(n)]
m=N.index(b'E1M1');lump=lambda k:d[P[m+k][0]:P[m+k][0]+P[m+k][1]]
ld=list(struct.iter_unpack('<7h',lump(2)));sd=list(struct.iter_unpack('<2h8s8s8sh',lump(3)));vx=list(struct.iter_unpack('<2h',lump(4)));sc=list(struct.iter_unpack('<2h8s8s3h',lump(8)))
b=open(W+'/OpenGLES/heretic/E1M1.wal','rb').read()
import math
for l in ld[:8]:
    a,c=vx[l[0]],vx[l[1]];print(l,a,c,'len %.3f'%math.dist(a,c),'front',sd[l[5]][:2],[x.rstrip(b'\0') for x in sd[l[5]][2:5]],sc[sd[l[5]][5]][:2],'back',None if l[6]<0 else (sd[l[6]][:2],[x.rstrip(b'\0') for x in sd[l[6]][2:5]],sc[sd[l[6]][5]][:2]))
# offsets where a line's length appears
o=4
for l in ld[:40]:
    L=int(math.dist(vx[l[0]],vx[l[1]])*65536);j=-1
    for t in range(o,o+900):
        if abs(struct.unpack_from('<i',b,t)[0]-L)<=80: j=t;break
    print(j-o,('2s' if l[6]>=0 else '1s'),end=' ')
    if j<0:break
    o=j
print();print(b[4:4+61].hex(' '));print(b[65:65+61].hex(' '))
