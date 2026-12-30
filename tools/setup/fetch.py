"""Gets the two packs from where their makers put them: Kokak's whole, and of XARP only the nine models the download leaves out. What arrives is compared with known sums."""
import hashlib,io,os,struct,urllib.request,zipfile,zlib
KOKAK='http://kokak.free.fr/HexenGLES/_hexen_PVR.zip';KSUM='7f54ff6351b5b4da4522579698c144504e623ec4c8c76afd634a87a0f57f4fb1'
XARP='https://filedn.com/llnKciHa4tkbyeQtz8QoRlj/xarp_013.box.zip'
NINE={'D-Barrel':'7dca90ff5ba94d7f916be0eb175bc32bb0c5fa6aa8ecf240753e1d80588b2d6a',
 'I-Amulet':'4a1ba57a33fc73928489fd7f0586ff51c3eeff98903bf6ae9581b114d5d86e2f',
 'I-Armor':'632b7a1637fa1d5f66158789f72477acb6dd5c5f6480eb78d5a4a48617af9226',
 'I-Books':'f44d7e54b3be2bae0665cdb95da5c9b24859d030ff66c011fa05e136774ba678',
 'I-Boots':'ebfb2326f41fc118e0cd009bd0aa71b776565c794d282e12d03e9d28b46bbee5',
 'I-Bracers':'aa59721ec72343d76ce02db1d6aae1475b3e566635a7a4fea0dd6b55523711e2',
 'I-Defender':'ac699d16aebf5a55cbfa43b13ec3a8165a95c2c5ba88ce1dcba2ef47ceee3103',
 'I-Helm':'32d340a400b5939610b9a392c2fc0b89fee21b92a15f40f9e3dffd806dd952ee',
 'I-Krater':'c42852422e005d250f8274d13682ca99a845c3dbca8e383bf6a0e1c1d27719bf'}
class Wrong(Exception):pass
def ask(u,a=None,b=None):
    h={'User-Agent':'HexenGLES-Setup'}
    if a is not None:h['Range']='bytes=%d-%d'%(a,b)
    return urllib.request.urlopen(urllib.request.Request(u,headers=h),timeout=40)
def good(p):
    h=hashlib.sha256()
    with open(p,'rb') as f:
        for b in iter(lambda:f.read(1<<20),b''):h.update(b)
    return h.hexdigest()==KSUM
def kokak(to,say):
    if os.path.exists(to) and good(to):return
    r=ask(KOKAK);n=int(r.headers.get('Content-Length')or 48514999);k=0
    with open(to+'.part','wb') as f:
        while True:
            b=r.read(1<<17)
            if not b:break
            f.write(b);k+=len(b);say(k/n)
    if not good(to+'.part'):raise Wrong("Kokak's pack did not arrive whole, or it has changed.")
    os.replace(to+'.part',to)
def unzip(b,to):
    z=zipfile.ZipFile(io.BytesIO(b));root=os.path.realpath(to)
    for i in z.infolist():
        p=os.path.realpath(os.path.join(root,i.filename))
        if not(p+os.sep).startswith(root+os.sep):raise Wrong('A file in a pack has a wrong name.')
        if i.is_dir():continue
        os.makedirs(os.path.dirname(p),exist_ok=True);open(p,'wb').write(z.read(i))
def nine(to,say,own=None):
    """own: a copy of xarp_013.box.zip that is already there"""
    if own:
        size=os.path.getsize(own);f=open(own,'rb')
        def get(a,b):f.seek(a);return f.read(b-a+1)
    else:
        size=int(ask(XARP,0,0).headers['Content-Range'].split('/')[1])
        def get(a,b):
            r=ask(XARP,a,b)
            if r.status!=206:raise Wrong('The XARP server does not send parts of a file.')
            return r.read()
    t=get(max(0,size-65557),size-1);e=t.rfind(b'PK\5\6')
    if e<0:raise Wrong('This is not the XARP 0.13 pack.')
    n,cs,co=struct.unpack_from('<HII',t,e+10);d=get(co,co+cs-1);o=0;at={}
    for _ in range(n):
        s=struct.unpack_from('<4s6H3I5H2I',d,o);nm=d[o+46:o+46+s[10]].decode('latin1');at[os.path.basename(nm)]=(s[4],s[8],s[16]);o+=46+s[10]+s[11]+s[12]
    for k,(p,sm) in enumerate(NINE.items()):
        if p+'.pk3' not in at:raise Wrong('This is not the XARP 0.13 pack.')
        m,c,lo=at[p+'.pk3'];h=get(lo,lo+29);q=lo+30+sum(struct.unpack_from('<2H',h,26));b=get(q,q+c-1)
        if m==8:b=zlib.decompress(b,-15)
        if hashlib.sha256(b).hexdigest()!=sm:raise Wrong('The XARP pack has changed: '+p)
        unzip(b,os.path.join(to,p));say((k+1)/9)
