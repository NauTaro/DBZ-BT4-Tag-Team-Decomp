"""Linux, SDL3, real updater. Local HTTP and disposable Ed25519 signing key only."""
import io, os, subprocess as sp, tempfile, json, hashlib, zipfile, threading, collections
from http.server import HTTPServer, BaseHTTPRequestHandler
from pathlib import Path
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat

gs=Path(__file__).resolve().parents[2]/'src/gs'
driver=r'''
#include "net_update.c"
#include <assert.h>
static int wait_state(void) {
  for (int i=0;i<4000;i++) {
    int st=SDL_GetAtomicInt(&sU.state);
    if(st!=UPD_CHECKING && st!=UPD_DOWNLOADING && st!=UPD_VERIFYING && st!=UPD_INSTALLING) {
      fprintf(stderr,"state=%d reason=%s\n",st,sU.why);
      return st;
    }
    SDL_Delay(5);
  }
  abort();
}
int main(int argc, char **argv) {
  const char *v=NULL;
  assert(argc==3);
  int op=atoi(argv[1]);
  assert(Update_LastResult(&v)==atoi(argv[2]));
  Update_Check();
  int state=wait_state();
  if(op==0){assert(state==UPD_NONE); return 0;}
  assert(state==(op==1||op==5||op==6 ? UPD_AVAILABLE : UPD_PAUSED));
  if(op==2)return 0;
  Update_Download();
  if(op==5){assert(wait_state()==UPD_FAILED);return 0;}
  assert(wait_state()==UPD_READY);
  if(op==6)return 0;
  Update_Install();
  assert(wait_state()==(op==1||op==4?UPD_INSTALL_FAILED:UPD_INSTALLED));
  return 0;
}'''
key=Ed25519PrivateKey.generate()
pub=key.public_key().public_bytes(Encoding.Raw,PublicFormat.Raw).hex()
name='BT4decomp-linux-x64.zip'
safe=['saves/game','gamedata/a','mods/old/test','net_session/session','online_name.txt','bt3_settings.txt','bt3_mods.txt']
files=['BT4decomp','BT4decomp.dat','BT4decomp.mem']
buf=io.BytesIO()
with zipfile.ZipFile(buf,'w',compression=zipfile.ZIP_DEFLATED) as z:
    for path in files+safe:z.writestr('BT4decomp/'+path,b'new')
data={name:buf.getvalue(),name+'.sig':key.sign(buf.getvalue()).hex().encode()+b'\n'}
count=collections.Counter()
class Local(BaseHTTPRequestHandler):
    def log_message(self,*args):pass
    def do_GET(self):
        f=self.path.split('/')[-1]
        count[f]+=1
        if f=='latest':
            body=json.dumps({'tag_name':'v0.1.40.0-R5.3','assets':[dict(name=n,size=len(d),
                browser_download_url=api+'/'+n,digest='sha256:'+hashlib.sha256(d).hexdigest()) for n,d in data.items()]}).encode()
        else:body=data[f]
        self.send_response(200)
        self.send_header('Content-Length',str(len(body)))
        self.end_headers()
        self.wfile.write(body)

with tempfile.TemporaryDirectory() as td, HTTPServer(('127.0.0.1',0),Local) as srv:
    api='http://127.0.0.1:'+str(srv.server_port)
    threading.Thread(target=srv.serve_forever,daemon=True).start()
    d=Path(td)
    (d/'driver.c').write_text(driver)
    for rev in (1,3):
        (d/'port_version.h').write_text(f'#define PORT_VERSION "0.1.40.0-R5.{rev}"\n#define PORT_UPDATE_TEST_KEY "{pub}"\n')
        sp.run(['gcc','-O1','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-I',d,'-I',gs,d/'driver.c',
                *[gs/('update_'+x+'.c') for x in ('sign','crypto','monocypher')],'-lSDL3','-lm','-lpthread','-ldl','-o',d/str(rev)],check=True)
    for path in files+safe:
        (d/path).parent.mkdir(exist_ok=True,parents=True)
        (d/path).write_bytes(b'old')
    def run(op,receipt=0):
        env=dict(os.environ,BT3_UPDATE_API=api,NO_PROXY='127.0.0.1',no_proxy='127.0.0.1')
        env.pop('BT3_UPDATE_FAIL_AT',None)
        if op in (1,4):env['BT3_UPDATE_FAIL_AT']='2'
        sp.run([d/('1' if op else '3'),str(op),str(receipt)],env=env,cwd=d,check=True,timeout=30)
        assert all((d/p).read_bytes()==b'old' for p in safe)
        assert all((d/p).read_bytes()==(b'old' if op in (1,2,4,5,6) else b'new') for p in files)
    sig=data[name+'.sig']
    data[name+'.sig']=b'00'*64
    run(5)
    data[name+'.sig']=sig
    run(2);run(2)
    assert count[name]==1
    (d/'update/attempt.txt').unlink()
    run(1);run(2);run(2)
    assert count[name]==2
    run(4);run(3)
    assert count[name]==2
    run(0,1);run(0);run(0)
    assert count[name]==2
    print('PASS bad signature refused, executable swap failed twice, cache reverified, 7 user files kept, 3 restarts',dict(count))
    srv.shutdown()
