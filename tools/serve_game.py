"""Offers out/ready/HexenGLES to the installer (get/get.c) on the home network until stopped, and takes the game's log back.
  python tools/serve_game.py [folder] [port]      only answers 192.168.*, 169.254.2.* and this PC; hands out nothing but the folder and the installer"""
import sys,os,zlib,time,urllib.parse
from http.server import ThreadingHTTPServer,BaseHTTPRequestHandler
H=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));A=sys.argv[1:]
R=os.path.abspath(A[0] if A else H+'/out/ready/HexenGLES');PORT=int(A[1]) if len(A)>1 else 8017;OWN={'hexengles.cfg','hexengles.log','installed.txt'}
files={}
for r,d,f in os.walk(R):
    for x in f:
        p=os.path.join(r,x);k=os.path.relpath(p,R).replace(os.sep,'/')
        if x.lower() not in OWN and not x.lower().endswith('.hxs'):files[k]=(p,os.path.getsize(p),zlib.crc32(open(p,'rb').read()))
LIST=''.join('%d %08x %s\n'%(s,c,k) for k,(p,s,c) in sorted(files.items(),key=lambda x:(x[0]=='HexenGLES.exe' and 1 or x[0][:6]=='Music/' and 2 or 0,x[0]))).encode()	# the program after all it needs, then the music, which it can do without
PAGE=b'<html><head><title>Hexen GLES</title></head><body><h3>Hexen GLES</h3><p><a href="/HexenGet.exe">Tap here to get the installer</a></p><p>Then open it.</p></body></html>'
class Q(BaseHTTPRequestHandler):
    def ok(s,b,t='application/octet-stream'):
        s.send_response(200);s.send_header('Content-Type',t);s.send_header('Content-Length',str(len(b)));s.end_headers()
        if s.command!='HEAD':s.wfile.write(b)
    def near(s):
        a=s.client_address[0]
        if a.startswith(('192.168.','169.254.2.','127.')):return True
        s.send_error(403);return False
    def do_GET(s):
        if not s.near():return
        u=urllib.parse.unquote(s.path.split('?')[0])
        if u=='/':s.ok(PAGE,'text/html')
        elif u=='/HexenGet.exe':s.ok(open(H+'/out/HexenGet.exe','rb').read())
        elif u=='/list':s.ok(LIST)
        elif u[:3]=='/f/' and u[3:] in files:
            s.ok(open(files[u[3:]][0],'rb').read())
            if u[3:]=='bench.txt':globals()['LIST']=b''.join(l+b'\n' for l in LIST.split(b'\n') if l and not l.endswith(b' bench.txt'))	# the speed test runs once
        else:s.send_error(404)
    do_HEAD=do_GET
    def do_POST(s):
        if not s.near():return
        n=int(s.headers.get('Content-Length',0))
        if s.path!='/log' or not 0<n<=2000000:return s.send_error(404)
        b=s.rfile.read(n);p=H+'/out/device-log-%s.txt'%time.strftime('%Y%m%d-%H%M%S');open(p,'wb').write(b);print('LOG',p,flush=True);s.ok(b'ok')
    def log_message(s,f,*a):
        if s.path[:3]!='/f/':print(time.strftime('%H:%M:%S'),s.client_address[0],f%a,flush=True)
        else:
            Q.n=getattr(Q,'n',0)+1
            if Q.n%50==1 or 'HexenGLES.exe' in s.path:print(time.strftime('%H:%M:%S'),s.client_address[0],'files sent',Q.n,flush=True)
print(len(files),'files,',sum(f[1] for f in files.values())>>20,'MB, port',PORT,flush=True);ThreadingHTTPServer(('0.0.0.0',PORT),Q).serve_forever()
