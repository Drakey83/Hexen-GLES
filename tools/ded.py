"""Reads Doomsday definition files (.ded): their Model and Generator blocks.
models(path) gives a list of dicts, a copied model ("*Model" or "Copy Model") already filled in from the one before it:
  state, inter, flags (a set), scale (3 numbers: forward, up, left), offset (3: forward, up, left), subs: a list of
  dicts with file, skin file, frame, flags, transparent, offset ...
  python -I tools/ded.py <folder of packs>      lists what is in them"""
import re,glob,os,sys
def tokens(t):
    # strings, #> block comments <#, # comments to the end of the line, punctuation, words
    out=[]
    for m in re.finditer(r'"([^"\n]*)"|#>.*?(?:<#|\Z)|#[^\n]*|^[ \t]*SkipIf[^\n]*|([{}=;|*])|([^\s{}=;|*"#]+)',t,re.S|re.M|re.I):
        if m[1] is not None:out.append(('s',m[1]))
        elif m[2]:out.append((m[2],m[2]))
        elif m[3]:out.append(('w',m[3]))
    return out
NUM=re.compile(r'[-+]?(\d+\.?\d*|\.\d+)$')
def value(T,i):	# after '=' or at '{': a word, words joined by |, or { numbers }
    if T[i][0]=='{':
        i+=1;v=[]
        while T[i][0]!='}':
            if T[i][0]!=';':v.append(T[i][1])
            i+=1
        return [float(x) if NUM.match(x) else x for x in v],i+1
    v=[T[i][1]];i+=1
    while i<len(T) and T[i][0]=='|':v.append(T[i+1][1]);i+=2
    return (v if len(v)>1 else v[0]),i
def block(T,i):	# after '{': [(key, value or sub-block)] to its '}'
    out=[];key=[]
    while i<len(T):
        k,t=T[i]
        if k=='}':return out,i+1
        if k in';*':key=[];i+=1;continue
        if k=='=':v,i=value(T,i+1);out.append((' '.join(key).lower(),v));key=[];continue
        if k=='{':
            j=i+1	# only numbers in it: a value; else a block of its own
            while T[j][0] in'w;' and(T[j][0]==';' or NUM.match(T[j][1])):j+=1
            v,i=value(T,i) if T[j][0]=='}' and j>i+1 else block(T,i+1)
            out.append((' '.join(key).lower(),v));key=[];continue
        key.append(t);i+=1
    return out,i
def top(path):
    T=tokens(open(path,encoding='latin1').read());i=0;key=[];star=False
    while i<len(T):
        k,t=T[i]
        if k=='{':b,i=block(T,i+1);w=' '.join(key).lower();yield w.replace('copy ',''),star or w.startswith('copy '),b;key=[];star=False;continue
        if k=='*':star=True
        elif k in'=;}':key=[]
        else:key.append(t)
        i+=1
num=lambda v:float(v if not isinstance(v,list) else v[0])
fset=lambda v:{x.lower() for x in(v if isinstance(v,list) else [v]) if x}
def vec(d,k,v):
    if k.endswith(' xyz'):d[k[:-4]]=[float(x) for x in v]
    elif k=='scale':d[k]=[num(v)]*3
    elif k=='offset':d[k]=[d.get(k,[0,0,0])[0],num(v),d.get(k,[0,0,0])[2]]
    else:return False
    return True
def models(path):
    res=[];prev=None
    for kind,star,b in top(path):
        if kind!='model':continue
        if star and prev:m=dict(prev);m['subs']=[dict(s) for s in prev['subs']]
        else:m={'state':'','inter':0.,'flags':set(),'scale':[1.,1.,1.],'offset':[0.,0.,0.],'subs':[]}
        n=0
        for k,v in b:
            if k in('md2','sub','dmd'):
                while len(m['subs'])<=n:m['subs'].append({'flags':set(),'offset':[0.,0.,0.]})
                s=m['subs'][n];n+=1
                for a,x in v:
                    if vec(s,a,x):continue
                    s[a]=fset(x) if a=='flags' else num(x) if a in('transparent','shiny','skin') else x
            elif vec(m,k,v):pass
            elif k=='flags':m[k]=fset(v)
            elif k=='inter':m[k]=num(v)
            else:m[k]=v
        res.append(m);prev=m
    return res
def generators(path):
    res=[];prev=None
    for kind,star,b in top(path):
        if kind!='generator':continue
        g=dict(prev) if star and prev else {};g.update({k:v for k,v in b if k!='stage'});st=[dict(v) for k,v in b if k=='stage']
        if st:g['stages']=st
        res.append(g);prev=g
    return res
if __name__=='__main__':
    for f in sorted(glob.glob(sys.argv[1]+'/*/*.ded')):
        M=models(f);F=sorted({os.path.basename(s.get('file','?')) for m in M for s in m['subs']});G=generators(f)
        print(os.path.basename(f)[:-4],len(M),'states;',len(F),'files',F[:8],'; flags',sorted(set().union(*[m['flags'] for m in M],*[s['flags'] for m in M for s in m['subs']])) if M else '','; particles',[(g.get('mobj',g.get('state')),g.get('center')) for g in G][:5])
