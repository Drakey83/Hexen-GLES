"""Reads a speed test's log (wm/bench_wm.c): python tools/prof.py out/device-log-....txt [test numbers]; needs out/HexenGLES.sym.exe of the same build."""
import sys,re,subprocess,bisect,collections
nm=subprocess.run(['wsl','-e','bash','-c','~/cegcc/bin/arm-mingw32ce-nm -n out/HexenGLES.sym.exe'],capture_output=True,text=True).stdout
S=[(int(a,16),n) for a,t,n in re.findall(r'^([0-9a-f]+) ([tT]) (\S+)$',nm,re.M)];A=[a for a,_ in S]
def fn(a):i=bisect.bisect_right(A,a+15)-1;return S[i][1] if i>=0 else '?'
want=set(map(int,sys.argv[2:]));cur=-1;kind=''
C={}
for l in open(sys.argv[1],errors='replace'):
    m=re.match(r'bench (\d+), (.*)',l)
    if m:cur=int(m[1]);print(l.strip());continue
    if l.startswith('prof '):kind=l.split()[1];continue
    if l.startswith('P ') and cur>=0:
        c=C.setdefault((cur,kind),collections.Counter())
        for x in l[2:].split():a,n=x.split(':');c[fn(int(a,16))]+=int(n)
    elif l.startswith('outside:') and (not want or cur in want):print('  ',l.strip()[:200])
for (t,k),c in sorted(C.items()):
    if want and t not in want:continue
    s=sum(c.values());print('\n== test',t,'in our own code' if k=='own' else 'outside, by who called',s);print('  '.join('%s %.1f%%'%(n,100*v/max(s,1)) for n,v in c.most_common(32)))
