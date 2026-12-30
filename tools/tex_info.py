"""His textures against the game file's: names, kinds, sizes; and his Heretic PVRs."""
import struct,sys,glob,os,collections
d=open(sys.argv[1],'rb').read();n,o=struct.unpack_from('<II',d,4)
D=[((bytes([d[o+16*i+8]&127])+d[o+16*i+9:o+16*i+16]).split(b'\0')[0].decode('latin1').upper(),)+struct.unpack_from('<II',d,o+16*i) for i in range(n)]
L={a:(p,s) for a,p,s in D};p,s=L['TEXTURE1'];c,=struct.unpack_from('<i',d,p);T={}
for i in range(c):
    q,=struct.unpack_from('<i',d,p+4+4*i);T[d[p+q:p+q+8].split(b'\0')[0].decode().upper()]=struct.unpack_from('<2h',d,p+q+12)
N=[x[0] for x in D];fl=[x for x in N[N.index('F_START')+1:N.index('F_END')]] if 'F_START' in N else []
print('game: textures',len(T),'floors',len(fl))
C=collections.Counter();Z=collections.Counter();un=[]
for f in glob.glob(sys.argv[2]+'/*.ktx'):
    b=open(f,'rb').read();h=struct.unpack_from('<13I',b,12);nm=os.path.basename(f)[:-4].upper();k='tex' if nm in T else 'flat' if nm in fl else 'sprite/other'
    C[(k,hex(h[4]),h[11])]+=1;w=T.get(nm,(64,64) if k=='flat' else None)
    if w:Z[(round(h[6]/w[0],2),round(h[7]/w[1],2))]+=1
    else:un.append((nm,h[6],h[7]))
print('kinds (what, GL kind, mip levels)',dict(C));print('size against the game',dict(Z));print('not in this game file',len(un),un[:25]);print('game textures he lacks',[x for x in T if not os.path.exists(sys.argv[2]+'/'+x+'.ktx')][:30],'floors he lacks',[x for x in fl if not os.path.exists(sys.argv[2]+'/'+x+'.ktx')][:20])
H=collections.Counter();ex={}
for f in glob.glob(sys.argv[3]+'/*.pvr'):
    b=open(f,'rb').read();h=struct.unpack_from('<13I',b[:52]);H[(h[0],hex(h[4]),h[3]>0)]+=1;ex.setdefault(hex(h[4]),[]).append((os.path.basename(f),h[2],h[1],h[3],h[5],len(b)))
print('Heretic pvr (head, flags, mips)',dict(H));[print(k,v[:5]) for k,v in ex.items()]
