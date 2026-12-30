"""Prints the state lists for pc/gallery.sh from hexen.txt: looks.py <hexen.txt> [all|pack...]: one state for each look; for a monster (a-...) its spread of states."""
import sys,re,collections;sys.path.insert(0,'tools')
import xarp
G=xarp.Game('wadfull/hexen.wad','src/hhexen-master');by=collections.OrderedDict();mdl=None;first={}
for l in open(sys.argv[1]):
    q=l.split()
    if q[0]=='M':mdl=q[1]
    elif q[0]=='S':first.setdefault(int(q[1]),(mdl,q[3]))
pk=sys.argv[2:]
for s,(m,f) in sorted(first.items()):by.setdefault(m,[]).append(s)
o=[]
for m,L in by.items():
    if pk and pk!=['all'] and not any(m.startswith(p.lower()) for p in pk):continue
    n=min(len(L),9) if m[0]=='a' else 1
    for i in range(n):
        s=L[i*len(L)//n];w,h,_,_=G.head(G.lump(s));o.append('%d:%d'%(s,max(int(w*1.15),h,12)))
print(','.join(o))
