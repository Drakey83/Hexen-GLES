"""What the setup program does: the same steps with the same tools that made the files the game was tested with."""
import glob,hashlib,os,re,shutil,struct,sys,zipfile
from concurrent.futures import ThreadPoolExecutor
import fetch,songs
HERE=os.path.dirname(os.path.abspath(__file__));SRC=HERE+'/src' if os.path.exists(HERE+'/src/base/info.c') else HERE+'/../../src/hhexen-master'
WAD='f74b857076b3ffe2597d0e05bdecc687496e6e8a9582d7a47db681e0e78e4001'
class Stop(Exception):pass
def checkwad(p):
    """'' or what is wrong with it, for the person"""
    try:b=open(p,'rb').read()
    except OSError:return 'This file cannot be opened.'
    if hashlib.sha256(b).hexdigest()==WAD:return ''
    if b[:4]!=b'IWAD':return 'This is not a Hexen game file.'
    if len(b)==13596228:return 'This is the free demo. The game plays it as it is, without this setup. The setup needs the full game.'
    if b'CLUS1MSG' in b:return "This is Deathkings (hexdd.wad). Choose the main game's hexen.wad here."
    return 'This is not the full Hexen, version 1.1 (20,083,672 bytes). If it is version 1.0, use the 1.1 patch on it first.'
def tool(name,*a):
    """runs one of the tools/ scripts as from a command line"""
    old=sys.argv;sys.argv=[name]+list(a);sys.modules.pop(name,None)
    try:
        m=__import__(name)
        if name in('make_textures','kokak_to_ppc','xarp_to_ppc','thin_models'):m.main()
    finally:sys.argv=old
def glow(p):
    """the soft light round flames: our own picture"""
    import numpy as np,pvrtc
    lv=[];n=128
    for k in range(8):
        w=max(8,n>>k);y,x=np.mgrid[0:w,0:w];d=np.hypot(x-(w-1)/2,y-(w-1)/2)/(w/2);v=255*np.exp(-3.95*d**1.75)*np.clip((1-d)*5,0,1)
        q=pvrtc.encode(np.repeat(np.round(v).astype(np.uint8)[...,None],3,2));lv.append(pvrtc.pack_blocks(*q).tobytes())
    b=b''.join(lv);open(p,'wb').write(struct.pack('<11I',44,n,n,7,0x319,len(b),4,0,0,0,0)+b)
def blocks(p):
    """hexen.txt: its first line, and the lines of each pack"""
    L=open(p).read().split('\n');o={};k=None
    for l in L[1:]:
        if l.startswith('M '):k=l.split()[1].split('/')[0]
        if l:o.setdefault(k,[]).append(l)
    return L[0],o
def build(wad,game,say,zip_=None,xarp=None,dk=None):
    """game: the folder HexenGLES with the program and the models in it. say(what, part done). Returns what could not be done."""
    if not os.path.exists(game+'/HexenGLES.exe'):raise Stop('The folder HexenGLES must be next to this program. Unpack the whole zip file first.')
    e=checkwad(wad)
    if e:raise Stop(e)
    if shutil.disk_usage(game).free<500<<20:raise Stop('Please make 500 MB of room on this drive first.')
    W=os.path.join(os.path.dirname(os.path.abspath(game)),'setup-work');shutil.rmtree(W,ignore_errors=True);os.makedirs(W);left=[]
    try:
        say("Getting Kokak's pack (48 MB)",0);z=zip_ or W+'/kokak.zip'
        if zip_:
            if not fetch.good(zip_):raise Stop("This is not the file _hexen_PVR.zip from Kokak's page.")
        else:
            try:fetch.kokak(z,lambda f:say("Getting Kokak's pack (48 MB)",.35*f))
            except(OSError,fetch.Wrong) as x:raise NoPack(str(x))
        say('Unpacking',.35)
        with zipfile.ZipFile(z) as q:
            for i in q.namelist():
                if i.startswith('/') or '..' in i or ':' in i:raise Stop('A file in the pack has a wrong name.')
            q.extractall(W+'/k')
        H=W+'/hexen';os.makedirs(H);K=W+'/k/OpenGLES2/hexen';wad=os.path.abspath(wad)
        say('Levels',.38);tool('levels_to_ppc',K,H)
        glow(W+'/haze.pvr');say('Skies and pictures',.44);tool('kokak_to_ppc',K,wad,H,W+'/haze.pvr')
        say('Monsters and things',.52);tool('repack_sprites',H,SRC+'/base/info.c')
        for f in os.listdir(H):	# what this game does not use; small and capital letters count: SW_1_UP is a switch
            if re.match(r'(all_spr\d+|font\d+|screen.*|.*_up)\.pvr$',f):os.remove(H+'/'+f)
        say('Walls and floors',.58);os.makedirs(W+'/tex');import make_textures
        n=make_textures.names(wad);n=[x for x in n if not os.path.exists(H+'/'+x+'.pvr')]
        if n:tool('make_textures',wad,W+'/tex',*n)
        for f in os.listdir(W+'/tex'):os.replace(W+'/tex/'+f,H+'/'+f)
        say('Music',.72);M=W+'/Music/hexen';os.makedirs(M);S=sorted(glob.glob(W+'/k/MP3/hexen/*.mp3'))
        try:
            with ThreadPoolExecutor(3) as t:list(t.map(lambda f:songs.song(f,M+'/'+os.path.basename(f)[:-3]+'wav'),S))
        except(songs.NoDecoder,OSError) as x:left.append('Music: %s. On a Windows N version, install the Media Feature Pack and run this again.'%x);shutil.rmtree(W+'/Music')
        D=game+'/OpenGLES/md2'
        if not os.path.exists(D+'/d-barrel/barrel.md2'):
            say('The last 3D models',.85)
            try:
                fetch.nine(W+'/x',lambda f:None,xarp);tool('xarp_to_ppc',W+'/x',wad,SRC,W+'/nine')
                shutil.copytree(D,W+'/md2');h,a=blocks(W+'/md2/hexen.txt');_,b=blocks(W+'/nine/hexen.txt');a.update(b)
                for f in glob.glob(W+'/nine/*/*.*'):t=W+'/md2/'+os.path.relpath(f,W+'/nine');os.makedirs(os.path.dirname(t),exist_ok=True);shutil.copyfile(f,t)
                open(W+'/md2/hexen.txt','w',newline='\n').write('\n'.join([h]+[l for k in sorted(a) for l in a[k]])+'\n');say('The last 3D models',.92);tool('thin_models',W+'/md2')
            except(OSError,fetch.Wrong) as x:left.append('The barrel and 8 items stay flat: XARP could not be fetched (%s). Run this again later to add them.'%x)
        say('Putting it together',.96)	# only now is the game's own folder touched
        put(H,game+'/OpenGLES/hexen')
        if os.path.exists(W+'/Music'):put(M,game+'/Music/hexen')
        if os.path.exists(W+'/md2/thin.bin') and not any('barrel' in x for x in left):put(W+'/md2',D)
        for s,d in((wad,'hexen.wad'),(dk,'hexdd.wad')):
            if s and os.path.abspath(s)!=os.path.abspath(game+'/'+d):shutil.copyfile(s,game+'/'+d)
        say('Done',1);return left
    finally:shutil.rmtree(W,ignore_errors=True)
class NoPack(Exception):pass
def put(a,b):
    """the finished folder a in the place of b"""
    os.makedirs(os.path.dirname(b),exist_ok=True)
    if os.path.exists(b):shutil.rmtree(b)
    shutil.move(a,b)
