"""A fake toy and a live_server.py of its own for run.sh: ports 21998/21999, nothing of the real ones touched."""
import sys,os,socket,threading,time,json,subprocess
from http.server import *
S=sys.argv[1]; X=S+'/x'
toy=socket.socket(socket.AF_INET,socket.SOCK_DGRAM); toy.bind(("127.0.0.1",0))
env=dict(os.environ,BEATS_LIST=X+'/docs/beats.json',BEATS_LOG=S+'/fake.log',BEATS_BRIDGE=str(toy.getsockname()[1]),LIVE_PORT='21999')
os.environ.update(env); sys.path.insert(0,X+'/tools')
import beats as B, render_riffs as rr
open(env['BEATS_LOG'],'w').close()
names=["TECHNO","DUBSTEP","BREAKS","MONDAY","INDUSTRIAL","BROKEN","DETROIT","MINIMAL"]
def orig(i):
    bpm,l,_,_=rr.beat_named(names[i]); return B.clean(dict(name='',bpm=bpm,steps=len(l[0][1]),**{'from':i},drums={B.DRUMS[B.NOTES.index(n)]:h for n,h in l}))
O=[orig(i) for i in range(8)]; now=[None]*9; O.append(B.clean(dict(name='',bpm=130,steps=16,**{'from':0},drums={})))
def log(t): open(env['BEATS_LOG'],'a').write(t+'\n')
def tell(i): log(f"OWN   {'y' if now[i] else 'n'} {B.to_line(i,now[i] or O[i])}")
def run():
    while 1:
        l=toy.recv(400).decode()
        if l=='BEAT ?': [tell(i) for i in range(9)]
        elif l.startswith('BEAT'):
            i=int(l[8]); now[i]=None if l.endswith(' -') else B.from_line(l[5:])[1]; tell(i)
threading.Thread(target=run,daemon=True).start()
done=threading.Event()
class H(BaseHTTPRequestHandler):
    def log_message(s,*a): pass
    def do_GET(s):  # holds the page's load event, so the screenshot waits for the tests
        done.wait(25); s.send_response(204); s.end_headers()
    def do_POST(s):
        d=s.rfile.read(int(s.headers['Content-Length'])); open(S+'/result.txt','wb').write(d); done.set(); s.send_response(204); s.send_header('Access-Control-Allow-Origin','*'); s.end_headers()
threading.Thread(target=ThreadingHTTPServer(('127.0.0.1',21998),H).serve_forever,daemon=True).start()
subprocess.run([sys.executable,X+'/tools/live_server.py'],env=env)
