"""XARP's models for Hexen (Doomsday packs) to small standard MD2 files, PVRTC skins and hexen.txt, for wm/hx_md2.c.
  python -I tools/xarp_to_ppc.py dl-xarp/x wadfull/hexen.wad src/hhexen-master <folder: OpenGLES/md2> [packs...]
The parts of a model become one mesh with one skin; its size and place are worked into the MD2's own frames.
hexen.txt:  M model skin                       the model the next lines mean
            S state sprite frame from flags alpha   flags as in wm/hx_md2.c; from: 0-255, which part of the state it starts at; a line more = drawn over it
            L sprite cut forward left up scale      a flame: his sprite above the row "cut" (counted from its foot), while it is lit; cut below 0: always"""
import sys,os,glob,struct,re,math,collections
for v in('OPENBLAS_NUM_THREADS','OMP_NUM_THREADS','MKL_NUM_THREADS'):os.environ[v]='1'	# three jobs, one core each
H_=os.path.dirname(os.path.abspath(__file__));sys.path[:0]=[H_,H_+'/pvrtc']
import numpy as np
from PIL import Image
from concurrent.futures import ProcessPoolExecutor
import ded,xarp,mesh_cut
# what stays his flat sprite, and why
SKIP={'D-Leafs':'tiny','D-Dirt':'tiny','D-Lights':'no models','D-XmasTree':'a flat cross','I-CrystalVial_Psy':'the other vial','I-Flask_Psy':'the other flask','D-Gargoyles':'loses its legs when cut down, his is better'}
TINT={'D-Gargoyles':150}	# one gray skin for many colors: made this bright, then colored as each sprite is
NOSTATE=re.compile(r'S_ZARMORCHUNK8$|S_ZTREEDES_[XD][1-9]$|S_POISONBAG[2-9]|S_FIREBOMB[3-9]')	# single states that stay flat: out of place, or his explosion is better
FIX={'decor/firething/firething.md2':-.52,'decor/firething/firething_head.md2':-.52}	# the fire skull floats over its foot: down onto it
FRONT={'D-Firebull':90,'D-Armor':270,'D-Banner':270,'D-Gargoyles':90}	# things with a front, and where it points in the model: the game sets their back to the wall
LEVEL=('I-Quietus','I-Bloodscourge','I-Wraithverge')	# pieces that float far above his sprites: down to the same height
HIDE=('brightshadow','brightshadow2','darkshadow','shadow1','shadow2')	# painted-on glows: the game has its own
BUDGET={'A':420,'D':170,'I':130};MORE={'A-Korax':560,'A-Ettin':460,'A-Afrit':420,'A-Pig':240,'D-Gargoyles':260,'D-Firebull':300,'D-Chandelier':300,'D-TreeDestruct':260,'D-TreeSwamp':240,'D-TwinedTorch':240,'D-Corpses':240,'D-Armor':240,'D-Bell':240}
SIZE={'A':256,'D':256,'I':128}
FL={'D-Walltorch':[('BRTR',30,0,0,28,.75)],'D-TwinedTorch':[('BRTR',30,0,0,54,1)],'D-Brasstorch':[('BRTR',30,0,0,31,1)],'D-Firething':[('BRTR',30,0,0,28,1)],'D-BlueCandle':[('CAND',22,0,0,21,1)],
 'D-Firebull':[('BRTR',30,0,14,24,1.3)]}
pol=lambda r,a,z,s:('BRTR',30,r*math.cos(math.radians(a)),r*math.sin(math.radians(a)),z,s)
FL['I-Firestorm']=[('BRTR',30,0,0,8,.8)];FL['A-Afrit']=[('BRTR',30,-2,0,2,1.1),('BRTR',30,3,5,-2,.8),('BRTR',30,3,-5,-2,.8)];FL['D-Candles']=[pol(-4.7,3.4,3.6-2,.32),pol(1.8,90,10.7-2,.32),pol(4.3,-14,7.5-2,.32)];FL['D-Chandelier']=[(q[0],-q[1])+q[2:] for q in(pol(25,a,20,.35) for a in(0,90,180,270))];FL['D-Cauldron']=[pol(15,a,-2,.45) for a in range(0,360,60)]
i_=np.arange(162);z_=1-(2*i_+1)/162;r_=np.sqrt(1-z_*z_);a_=i_*2.399963;DIR=np.stack([r_*np.cos(a_),r_*np.sin(a_),z_],1)
def normals(V,tri):
    n=np.cross(V[tri[:,1]]-V[tri[:,0]],V[tri[:,2]]-V[tri[:,0]]);o=np.zeros_like(V)
    for c in range(3):np.add.at(o,tri[:,c],n)
    return np.argmax(o@DIR.T,1)
def pack(sz,W):	# rectangles (w,h) with their border into W x W: places, or None
    sky=[0]*W;o=[None]*len(sz)
    for i in sorted(range(len(sz)),key=lambda i:(-sz[i][1],-sz[i][0])):
        w,h=sz[i];b=None
        if w>W:return None
        for x in range(0,W-w+1,4):
            y=max(sky[x:x+w])
            if y+h<=W and(b is None or y<b[0]):b=(y,x)
        if not b:return None
        y,x=b;sky[x:x+w]=[y+h]*w;o[i]=(x,y)
    return o
def area(a,b,c):return np.linalg.norm(np.cross(b-a,c-a),axis=-1).sum()/2 if a.shape[-1]==3 else abs((b-a)[:,0]*(c-a)[:,1]-(b-a)[:,1]*(c-a)[:,0]).sum()/2
def write_md2(path,V,tri,st,sti,W,nrm):
    F,N=V.shape[:2];fr=b''
    for f in range(F):
        lo=V[f].min(0);s=np.maximum((V[f].max(0)-lo)/255,1e-6);q=np.clip(((V[f]-lo)/s).round(),0,255).astype(np.uint8)
        fr+=struct.pack('<6f16s',*s,*lo,b'f%d'%f)+np.concatenate([q,nrm[f][:,None].astype(np.uint8)],1).tobytes()
    fs=40+4*N;t=np.concatenate([tri,sti],1).astype('<u2').tobytes();s=st.round().astype('<i2').tobytes();a=68;b=a+len(s);c=b+len(t);e=c+len(fr)
    open(path,'wb').write(struct.pack('<17I',0x32504449,8,W,W,fs,0,N,len(st),len(tri),0,F,a,a,b,c,e,e)+s+t+fr);return e
def write_skin(path,rgb,al,holes):
    import pvrtc
    W=len(rgb);c=rgb.astype(float);m=al.astype(float);lv=[]
    while True:
        w=len(c)
        if holes:v=(np.clip(c,0,255)/255*31).round().astype(np.uint16);lv.append((v[...,0]<<11|v[...,1]<<6|v[...,2]<<1|(m>=.4)).astype('<u2').tobytes())
        else:
            a=np.clip(c,0,255).round().astype(np.uint8);a=np.tile(a,(8//w,8//w,1)) if w<8 else a;lv.append(pvrtc.pack_blocks(*pvrtc.encode(a)).tobytes())
        if w==1:break
        h=lambda x:(x[0::2,0::2]+x[1::2,0::2]+x[0::2,1::2]+x[1::2,1::2])/4
        if holes:k=np.maximum(m,.01)[...,None];c=h(c*k)/h(k);m=h(m)
        else:c=h(c)
    b=b''.join(lv);open(path,'wb').write(struct.pack('<11I',44,W,W,len(lv)-1,0x111 if holes else 0x319,len(b),16 if holes else 4,*((0xf800,0x7c0,0x3e,1) if holes else (0,0,0,0)))+b);return len(b)
def job(a):	# done before with the same input and the same tools: the same answer
    import hashlib,json
    h=hashlib.sha1(repr(a).encode()+TOOLS).hexdigest();c=a[1]+'/../md2-done/'+a[0].replace('/','-')+'.json'
    if os.path.exists(c):
        d=json.load(open(c))
        if d[0]==h and all(os.path.exists(a[1]+'/'+a[0]+e) for e in('.md2','.pvr')):return tuple(d[1])
    r=make(a);os.makedirs(os.path.dirname(c),exist_ok=True);json.dump([h,r],open(c,'w'),default=float);return r
def make(a):
    """one output model: parts [(mesh file, skin file)], frames [(frame name per part, scale, offset, per-part offset)]"""
    name,out,parts,frames,want,W,holes,gn=a;M=[xarp.load(p) for p,_ in parts];Vs=[];base=0;tri=[];uv=[];uvi=[];pid=[];nu=0;miss=set();rects=[]
    for k,m in enumerate(M):
        X=[]
        for fr,sc,of,so in frames:
            v=m.frames.get(fr[k])
            if v is None:miss.add(fr[k]);v=m.frames[m.names[0]]
            X.append((v+np.array(so[k])[[0,2,1]])*np.array(sc)[[0,2,1]]+np.array(of)[[0,2,1]])
        X=np.array(X);use=np.unique(m.tri);re_=np.zeros(X.shape[1],int);re_[use]=np.arange(len(use));X,t=mesh_cut.weld(X[:,use],re_[m.tri])
        Vs.append(X);tri.append(t+base);uk,ui=np.unique(np.round(m.uv*2048).astype(int),axis=0,return_inverse=True);uv.append(uk/2048);uvi.append(ui.reshape(-1)[m.uvi]+nu);pid+=[k]*len(t);base+=X.shape[1];nu+=len(uk)
    V=np.concatenate(Vs,1);tri=np.concatenate(tri);uv=np.concatenate(uv);uvi=np.concatenate(uvi);n0=len(tri);part=np.zeros(base,int)
    part[tri.reshape(-1)]=np.repeat(pid,3);full=np.array([normals(v,tri) for v in V]);T,U=mesh_cut.cut(V,tri,uv,uvi,want)
    pc=part[T[:,0]];K=[k for k in range(len(M)) if (pc==k).any()];img=[xarp.picture(p) for _,p in parts];box=[];den=[]
    for k in K:	# the part of each skin that is used, and how finely
        t=T[pc==k];u=uv[U[pc==k]];lo=u.reshape(-1,2).min(0);hi=u.reshape(-1,2).max(0);h,w=img[k].shape[:2];lo=np.floor(lo*[w,h]);hi=np.maximum(np.ceil(hi*[w,h]),lo+1);box.append((lo,hi))
        p=V[0];a3=area(p[t[:,0]],p[t[:,1]],p[t[:,2]]);a2=area(*(u[:,c]*[w,h] for c in range(3)));den.append(math.sqrt(a3/max(a2,1e-6)))
    def sizes(d):
        o=[]
        for (lo,hi),e in zip(box,den):s=min(1,d*e);o.append([min(W,int(math.ceil((x*s+(4 if len(box)>1 else 0))/4))*4) for x in hi-lo])
        return o
    a,b=1e-5,64.
    for _ in range(26):
        d=(a*b)**.5
        if pack(sizes(d),W):a=d
        else:b=d
    sz=sizes(a);at=pack(sz,W);g=2 if len(box)>1 else 0;rgb=np.zeros((W,W,3));al=np.zeros((W,W));seen=np.zeros((W,W),bool);st=np.zeros((len(uv),2));mal=[]
    if not at:raise ValueError('does not fit '+name+' '+repr((len(T),sz)))
    for k,(lo,hi),(w,h),(x,y) in zip(K,box,sz,at):
        im=img[k];ih,iw=im.shape[:2];lo=lo.astype(int);hi=hi.astype(int);c=im[np.arange(lo[1],hi[1])%ih][:,np.arange(lo[0],hi[0])%iw].astype(float);w-=2*g;h-=2*g
        q=c[...,3:]/255;pm=Image.fromarray;r=lambda z:np.asarray(pm(z.astype(np.float32)).resize((w,h),Image.BOX if w*2<=z.shape[1] else Image.LANCZOS))
        A=r(q[...,0]);C=np.stack([r(c[...,i]*np.maximum(q[...,0],.004)) for i in range(3)],-1)/np.maximum(r(np.maximum(q[...,0],.004)),.004)[...,None]
        C=np.pad(C,((g,g),(g,g),(0,0)),'edge');A=np.pad(A,g,'edge');rgb[y:y+h+2*g,x:x+w+2*g]=C;al[y:y+h+2*g,x:x+w+2*g]=A;seen[y:y+h+2*g,x:x+w+2*g]=True
        u=np.unique(U[pc==k]);st[u]=(uv[u]*[iw,ih]-lo)/(hi-lo)*[w,h]+[x+g,y+g];mal.append(q.mean())
    seen[:]=False	# what no triangle wears takes the color next to it
    for q in st[U]:
        (x0,y0),(x1,y1)=np.maximum(np.floor(q.min(0)),0).astype(int),np.minimum(np.ceil(q.max(0)),W).astype(int);X,Y=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5);D=(q[1,0]-q[0,0])*(q[2,1]-q[0,1])-(q[2,0]-q[0,0])*(q[1,1]-q[0,1])
        if abs(D)<1e-6:continue
        a=((q[1,0]-X)*(q[2,1]-Y)-(q[2,0]-X)*(q[1,1]-Y))/D;b=((q[2,0]-X)*(q[0,1]-Y)-(q[0,0]-X)*(q[2,1]-Y))/D;seen[y0:y1,x0:x1]|=(a>=0)&(b>=0)&(a+b<=1)
    seen&=al>.3
    if not seen.any():seen[:]=True
    mean=rgb[seen].mean(0);known=seen.astype(float)
    for _ in range(24):
        n=sum(np.roll(known,s,a) for s,a in((1,0),(-1,0),(1,1),(-1,1)));c=sum(np.roll(rgb*known[...,None],s,a) for s,a in((1,0),(-1,0),(1,1),(-1,1)));k=(known==0)&(n>0);rgb[k]=c[k]/n[k][:,None];known[k]=1
    rgb[known==0]=mean
    vu,T=np.unique(T,return_inverse=True);T=T.reshape(-1,3);uu,U=np.unique(U,return_inverse=True);U=U.reshape(-1,3)
    os.makedirs(os.path.dirname(out+'/'+name),exist_ok=True)
    k1=write_md2(out+'/'+name+'.md2',V[:,vu],T,st[uu],U,W,full[:,vu]);k2=write_skin(out+'/'+name+'.pvr',np.clip(255*(1-(1-np.clip(rgb,0,255)/255)**gn) if gn>1 else rgb*gn,0,255),np.clip(al,0,1),holes)
    return name,n0,len(T),len(vu),len(uu),len(V),k1,k2,sorted(miss)
_s=open(os.path.abspath(__file__),encoding='utf8').read();CODE=_s[_s.index('def normals'):_s.index('def '+'plan')]
TOOLS=CODE.encode()+b''.join(open(H_+'/'+f,'rb').read() for f in('mesh_cut.py','xarp.py'))	# as they were when this started
def gain(G,st,pk,q):	# how much brighter or darker the skin is made, to look like the sprite did
    if pk in TINT or pk in FL or G.states[st][2] or q[0][0] not in('','c'):return 1.
    a=G.picture(G.lump(st));w=[len(MESH[x[1]].tri) for x in q];r=a[a[...,3]>0][:,:3].mean()/max(1,sum(LUM[x[1],x[2]]*n for x,n in zip(q,w))/sum(w))
    return round(float(min(max(r,.8 if pk[0]=='A' else .5),1.5 if pk[0]=='A' else 2.4)),2)
def bright(sk,to,dir):	# a skin made brighter, as a file of its own
    a=xarp.picture(sk).copy();o=dir+'/'+os.path.basename(sk)[:-4]+'_%d.png'%to;os.makedirs(dir,exist_ok=True);k=a[...,3]>99;m=a[k][:,:3].mean()
    a[...,:3]=np.clip(a[...,:3].astype(float).mean(2,keepdims=True)*to/max(m,1),0,255);Image.fromarray(a).save(o);return o
def plan(root,G,F,only):
    J={};S=[];L={};gone=collections.Counter()
    for f in sorted(glob.glob(root+'/[ADI]-*/*.ded')):
        pk=os.path.basename(os.path.dirname(f))
        if pk in SKIP or only and pk not in only:continue
        n0=0;auto=None;firstskin={}
        for m in ded.models(f):
            s_='S_'+m['state']
            if s_ not in G.num:gone[pk]+=1;continue
            if NOSTATE.match(s_):continue
            subs=[]
            for s in m['subs']:
                fn=s.get('file','').strip()
                rune='runes' in fn.lower() and 'brightshadow' in s['flags']	# glowing signs on black: cut out and bright
                if not fn or s['flags']&set(HIDE) and not rune or 'glow' in fn.lower() and 'noz' in s['flags']:continue
                p=F.find(fn,('.dmd','.md2'))
                if not p or 'null.' in p:continue
                if p not in MESH:MESH[p]=xarp.load(p)
                sk=xarp.skin(F,MESH[p],s)
                if not sk:print('no skin',pk,fn);continue
                sk=firstskin.setdefault((p,re.sub(r'\d+\.','.',sk)),sk)	# skins that only flicker: the first
                if pk in TINT:sk=BR.setdefault(sk,None) or BR.update({sk:bright(sk,TINT[pk],OUT[0]+'/../md2-skins')}) or BR[sk]
                if rune:sk=BR.get(sk+'*') or BR.setdefault(sk+'*',cut_black(sk,OUT[0]+'/../md2-skins'))
                fr=str(s.get('frame','')).lower()
                if fr not in MESH[p].frames:fr=MESH[p].names[int(fr) if fr.isdigit() and int(fr)<len(MESH[p].names) else 0]
                if (p,sk) not in ALPHA:	# how much of what the model wears is holes
                    a=xarp.picture(sk)[...,3];q=MESH[p];c=q.uv[q.uvi];b=np.array([[x/12,y/12,1-(x+y)/12] for x in range(1,12) for y in range(1,12-x)]);u=np.einsum('sk,tkd->tsd',b,c);e=a[(u[...,1]*a.shape[0]).astype(int)%a.shape[0],(u[...,0]*a.shape[1]).astype(int)%a.shape[1]]
                    w=np.abs(np.cross(np.c_[c[:,1]-c[:,0],np.zeros(len(c))],np.c_[c[:,2]-c[:,0],np.zeros(len(c))])[:,2]);w/=max(w.sum(),1e-9);ALPHA[p,sk]=((e<100).mean(1)@w,e.mean(1)@w/255);r=xarp.picture(sk);LUM[p,sk]=float(r[(u[...,1]*a.shape[0]).astype(int)%a.shape[0],(u[...,0]*a.shape[1]).astype(int)%a.shape[1]][...,:3].mean((1,2))@w)
                h,ma=ALPHA[p,sk];t=float(s.get('transparent',0));glass=not rune and(t>0 or 'noz' in s['flags'])
                kind='g' if glass else ('b' if rune or 'fullbright' in s['flags'] else '')+('c' if h>.01 else '')
                subs.append((kind,p,sk,fr,tuple(np.add(s['offset'],(0,FIX.get(fn.lower(),0),0)).tolist()),(1-t)*(ma if glass else 1)))
            if not subs:continue
            st=G.num[s_];sc=tuple(m['scale']);of=tuple(m['offset'])
            if 'autoscale' in m['flags']:	# as tall as its sprite, on the same foot
                key=tuple(x[1] for x in subs)
                if auto is None or auto[0]!=key:
                    z=np.concatenate([MESH[p].frames[fr][np.unique(MESH[p].tri)][:,2]+o[1] for _,p,_,fr,o,_ in subs]);w,h,_,t=G.head(G.lump(st));k=h/max(z.max()-z.min(),1e-6)
                    if t-h>-8:z0=max(t-h,0)
                    else:z0=t-h
                    k=(t-z0)/max(z.max()-z.min(),1e-6);auto=(key,(k,k,k),(of[0],z0-z.min()*k,of[2]))
                sc,of=auto[1:]
            if pk in LEVEL:
                z=np.concatenate([MESH[p].frames[fr][np.unique(MESH[p].tri)][:,2]+o[1] for _,p,_,fr,o,_ in subs])*sc[1];w,h,_,t=G.head(G.lump(st));of=(of[0],round(t-h/2-(z.max()+z.min())/2,2),of[2])
            for kind in sorted({x[0] for x in subs},key=lambda k:(k=='g',k)):
                q=[x for x in subs if x[0]==kind];key=(pk,kind,tuple((x[1],x[2]) for x in q))
                if key not in J:
                    base=re.sub(r'\W+','_',os.path.basename(q[0][1])[:-4]).lower();n=pk.lower()+'/'+base+('_'+kind if kind else '')
                    while n in {j['name'] for j in J.values()}:n+='x'
                    J[key]={'name':n,'pk':pk,'tall':G.head(G.lump(st))[1],'gain':gain(G,st,pk,q),'frames':{},'holes':'c' in kind,'nt':sum(len(MESH[x[1]].tri) for x in q)}
                fk=(tuple(x[3] for x in q),sc,of,tuple(x[4] for x in q));fi=J[key]['frames'].setdefault(fk,len(J[key]['frames']))
                fl=kind+('s' if 'spin' in m['flags'] else 'y' if 'alignyaw' in m['flags'] else 'w%d'%FRONT[pk] if pk in FRONT else '')
                if pk in TINT:
                    a=G.picture(G.lump(st));fl+='t%02x%02x%02x'%tuple(int(min(255,x*255/TINT[pk])) for x in a[a[...,3]>0][:,:3].mean(0))
                S.append((st,int(m['inter']*256),fl or '-',int(255*min(x[5] for x in q)) if kind=='g' else 255,key,fi))
    B=collections.defaultdict(set)	# parts of a state must start at its beginning; some packs count through the whole move
    for s in S:B[s[0]].add(s[1])
    B={k:sorted(v) for k,v in B.items()};S=[(s[0],s[1] if B[s[0]][0]==0 else B[s[0]].index(s[1])*256//len(B[s[0]]))+s[2:] for s in S]
    return J,S,gone
def cut_black(sk,dir):
    a=xarp.picture(sk).copy();o=dir+'/'+os.path.basename(sk)[:-4]+'_signs.png';os.makedirs(dir,exist_ok=True);a[...,3]=np.where(a[...,:3].max(2)>70,255,0);Image.fromarray(a).save(o);return o
def lay_first(S,J,k):	# the flames go with the first layer drawn
    s=next(s for s in S if s[4]==k);return next(x for x in S if x[:2]==s[:2])[4]==k
MESH={};ALPHA={};LUM={};BR={};OUT=['']
def main():
    root,wad,src,out=sys.argv[1:5];OUT[0]=out;only=set(sys.argv[5:]);F=xarp.Files(root);G=xarp.Game(wad,src);J,S,gone=plan(root,G,F,only);os.makedirs(out,exist_ok=True);work=[]
    lay=collections.defaultdict(dict)	# a pack's budget is shared by the layers drawn together
    for s in S:lay[(s[0],s[1])][s[4]]=1
    share={}
    for d in lay.values():
        t=sum(J[k]['nt'] for k in d)
        for k in d:share[k]=min(share.get(k,1),J[k]['nt']/t)
    for k,j in J.items():
        pk=j['pk'];b=MORE.get(pk,BUDGET[pk[0]]);want=max(8,int(b*max(share[k],.08)));W=SIZE[pk[0]] if pk[0]!='D' or j['tall']>62 else 128	# small things: a small picture
        if j['holes']:want=max(want,min(j['nt'],48))
        if (j['holes'] or k[1]=='g' or 'b' in k[1]) and pk[0]!='A':W=min(W,128)
        work.append((j['name'],out,k[2],list(j['frames']),want,W,j['holes'],j['gain']))
    work.sort(key=lambda w:-len(w[3])*J[[k for k in J if J[k]['name']==w[0]][0]]['nt']);tot=[0,0]
    # states the pack leaves out but whose sprite picture it has: the same model
    by=collections.defaultdict(list);have=set();pic={}
    for s in S:by[s[0]].append(s);have.add(s[0])
    for i in sorted(have):pic.setdefault(G.states[i][:2],i)
    add=0
    for i,g in enumerate(G.states):
        if i and i not in have and g[:2] in pic:
            q=by[pic[g[:2]]];f=min(s[1] for s in q);S+=[(i,0)+s[2:] for s in q if s[1]==f];add+=1
    part={G.states[i][0] for i in have};hole=collections.Counter(G.states[i][0] for i in range(len(G.states)) if G.states[i][0] in part and i not in {s[0] for s in S})
    o=['# made by tools/xarp_to_ppc.py: see there'];order={k:n for n,k in enumerate(J)}
    for k,j in J.items():
        o.append('M %s %s'%(j['name'],j['name']))
        if j['pk'] in FL and lay_first(S,J,k):
            for l in FL.get(j['pk'],[]):o.append('L %s %d %.1f %.1f %.1f %.2f'%l)
        for s in sorted((s for s in S if s[4]==k),key=lambda s:s[:2]):o.append('S %d %s %d %d %s %d'%(s[0],G.states[s[0]][0],s[5],s[1],s[2],s[3]))
    open(out+'/hexen.txt','w',newline='\n').write('\n'.join(o)+'\n')
    if os.environ.get('TABLE'):print('table only');return
    with ProcessPoolExecutor(3) as e:
        for r in e.map(job,work):print('%-46s %5d -> %4d triangles, %4d corners, %3d frames, %3d KB + skin %3d KB %s'%(r[0],r[1],r[2],r[4],r[5],r[6]>>10,r[7]>>10,'no frame '+str(r[8]) if r[8] else ''),flush=True);tot[0]+=r[6];tot[1]+=r[7]
    print(len(J),'models',tot[0]>>10,'KB, skins',tot[1]>>10,'KB,',len(S),'state lines,',add,'states filled in; states not in the game',dict(gone));print('sprites with some states still flat',dict(hole))
if __name__=='__main__':main()
