"""The models that go into the download, and who made them: those of out/md2 whose XARP pack gives a license.
  python3 -I tools/share_models.py out/md2 dl-xarp/x <folder: OpenGLES/md2> <credits file>
Packs without a license, or marked as Raven Software's own, stay out: those things stay the game file's flat sprites. Run thin_models.py on the folder afterwards."""
import os,re,shutil,sys
def main():
    src,packs,out,cred=sys.argv[1:5];info={}
    for p in sorted(os.listdir(packs)):
        if not os.path.exists(os.path.join(packs,p,'info')):continue
        t=open(os.path.join(packs,p,'info'),encoding='latin1').read();g=lambda k:(re.search(r'(?m)^[ \t]*%s:[ \t]*(.*?)[ \t]*$'%k,t)or['',''])[1].strip().rstrip('.')
        info[p.lower()]=(p,g('author'),g('copyright').replace('\xa9','(c)'),g('license'))
    ok=lambda n:bool(info[n][3])and'raven' not in(info[n][1]+info[n][2]).lower()
    L=open(os.path.join(src,'hexen.txt')).read().split('\n');keep=True;o=[];used=set();left=set()
    for l in L:
        if l.startswith('M '):
            n=l.split()[1].split('/')[0];keep=ok(n);(used if keep else left).add(n)
            if keep:
                for f,x in zip(l.split()[1:],('.md2','.pvr')):
                    os.makedirs(os.path.dirname(os.path.join(out,f)),exist_ok=True);shutil.copyfile(os.path.join(src,f+x),os.path.join(out,f+x))
        if keep:o.append(l)
    open(os.path.join(out,'hexen.txt'),'w',newline='\n').write('\n'.join(o))
    c=['The 3D models in OpenGLES/md2 are not part of the Hexen GLES program and not under its license (GPL).',
       'They come from XARP 0.13, the Hexen model pack for the Doomsday engine (dengine.net), and belong to the people named here. Thank you to all of them.','',
       'Changed for Hexen GLES: parts joined, triangles cut down, skins made smaller and packed into one compressed picture, some made brighter or darker.',
       'The makers have not taken part in Hexen GLES and do not endorse it.','',
       'They may not be used or passed on for money. Those marked CC BY-NC-SA 3.0 stay under that license, also as changed here:','https://creativecommons.org/licenses/by-nc-sa/3.0/',
       'If one of these is yours and you want it changed, credited differently or taken out: please open an issue at https://github.com/Drakey83/Hexen-GLES/issues','']
    for n in sorted(used):
        p,a,r,l=info[n];l='CC BY-NC-SA 3.0' if 'by-nc-sa/3.0' in l else l;c+=[p,'  Made by: '+a,'  '+r,'  License: '+l,'']
    open(cred,'w',encoding='ascii',newline='\r\n').write('\n'.join(c));print(len(used),'packs in; left out:',*sorted(left))
main()
