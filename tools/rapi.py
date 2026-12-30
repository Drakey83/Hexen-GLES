"""Talks to a Windows Mobile device over ActiveSync / Windows Mobile Device Center (rapi.dll).
  python tools/rapi.py info | ls <folder> | get <device file> <pc file> | put <pc file or folder> <device path> | run <device exe>
put of one file never replaces one that is there, unless --over is given; put of a folder skips files of the same size and replaces the others."""
import ctypes as C,sys,os
from ctypes import wintypes as W
R=C.WinDLL('rapi.dll');INV=C.c_void_p(-1).value
class INIT(C.Structure):_fields_=[('cb',W.DWORD),('ev',W.HANDLE),('hr',C.c_long)]
class FIND(C.Structure):_fields_=[('attr',W.DWORD),('t',W.DWORD*6),('hi',W.DWORD),('lo',W.DWORD),('oid',W.DWORD),('name',C.c_wchar*260)]
class STORE(C.Structure):_fields_=[('size',W.DWORD),('free',W.DWORD)]
class VER(C.Structure):_fields_=[('cb',W.DWORD),('maj',W.DWORD),('min',W.DWORD),('build',W.DWORD),('plat',W.DWORD),('csd',C.c_wchar*128)]
class MEM(C.Structure):_fields_=[(n,W.DWORD) for n in('cb','load','phys','physfree','page','pagefree','virt','virtfree')]
def f(n,res,*a):g=getattr(R,n);g.restype=res;g.argtypes=a;return g
S=C.c_wchar_p;P=C.c_void_p;D=W.DWORD
create=f('CeCreateFile',P,S,D,D,P,D,D,P);close=f('CeCloseHandle',C.c_int,P);read=f('CeReadFile',C.c_int,P,P,D,C.POINTER(D),P);write=f('CeWriteFile',C.c_int,P,P,D,C.POINTER(D),P)
first=f('CeFindFirstFile',P,S,C.POINTER(FIND));nxt=f('CeFindNextFile',C.c_int,P,C.POINTER(FIND));fclose=f('CeFindClose',C.c_int,P);mkdir=f('CeCreateDirectory',C.c_int,S,P)
err=f('CeGetLastError',D);store=f('CeGetStoreInformation',C.c_int,C.POINTER(STORE));ver=f('CeGetVersionEx',C.c_int,C.POINTER(VER));mem=f('CeGlobalMemoryStatus',None,C.POINTER(MEM));proc=f('CeCreateProcess',C.c_int,S,S,P,P,C.c_int,D,P,S,P,P)
def connect(ms=6000):
    i=INIT(C.sizeof(INIT));k=C.windll.kernel32;k.WaitForSingleObject.argtypes=[W.HANDLE,D];R.CeRapiInitEx.restype=C.c_long
    if R.CeRapiInitEx(C.byref(i)) or k.WaitForSingleObject(i.ev,ms) or i.hr:R.CeRapiUninit();sys.exit('no device connected (Windows Mobile Device Center must say Connected)')
def ls(p):
    d=FIND();h=first(p.rstrip('\\')+'\\*',C.byref(d));o=[]
    if h in(None,INV):return o
    while True:
        o.append((d.name,bool(d.attr&16),d.lo,d.attr))
        if not nxt(h,C.byref(d)):break
    fclose(h);return o
def get(a,b):
    h=create(a,0x80000000,3,None,3,0,None)
    if h in(None,INV):sys.exit('cannot open %s: %d'%(a,err()))
    q=C.create_string_buffer(65536);n=D()
    with open(b,'wb') as o:
        while read(h,q,65536,C.byref(n),None) and n.value:o.write(q.raw[:n.value])
    close(h)
def put(a,b,over):
    s=open(a,'rb').read();h=create(b,0x40000000,0,None,2 if over else 1,0x80,None)
    if h in(None,INV):sys.exit('cannot write %s: %d'%(b,err()))
    n=D()
    for i in range(0,len(s),65536):
        t=s[i:i+65536]
        if not write(h,t,len(t),C.byref(n),None) or n.value!=len(t):close(h);sys.exit('write failed %s: %d'%(b,err()))
    close(h);return len(s)
if __name__=='__main__':
    a=[x for x in sys.argv[1:] if x!='--over'];over='--over' in sys.argv
    if not a:sys.exit(__doc__)
    connect()
    if a[0]=='info':
        v=VER();v.cb=C.sizeof(v);ver(C.byref(v));s=STORE();store(C.byref(s));m=MEM();m.cb=C.sizeof(m);mem(C.byref(m))
        print('Windows CE %d.%d build %d; own storage %d KB, free %d KB; memory %d KB, free %d KB'%(v.maj,v.min,v.build,s.size>>10,s.free>>10,m.phys>>10,m.physfree>>10));print([n for n,dr,_,at in ls('\\') if dr])
    elif a[0]=='ls':
        for n,dr,z,_ in ls(a[1]):print('%10s %s'%('folder' if dr else z,n))
    elif a[0]=='get':get(a[1],a[2])
    elif a[0]=='run':print('started' if proc(a[1],None,None,None,0,0,None,None,None,None) else 'failed %d'%err())
    elif a[0]=='put':
        if os.path.isfile(a[1]):print(put(a[1],a[2],over),'bytes')
        else:
            t=n=0
            for r,ds,fs in os.walk(a[1]):
                q=a[2] if r==a[1] else a[2]+'\\'+os.path.relpath(r,a[1]);mkdir(q,None);have={x[0].lower():x[2] for x in ls(q)}
                for x in fs:
                    p=os.path.join(r,x)
                    if have.get(x.lower())==os.path.getsize(p) and not over:continue	# there already: a broken-off copy goes on
                    t+=put(p,q+'\\'+x,over or x.lower() in have);n+=1
            print(n,'files,',t,'bytes')
    R.CeRapiUninit()
