"""Linux, SDL3, real updater. Local HTTP and disposable Ed25519 signing key only."""
import sys
import io, os, subprocess as sp, tempfile, json, hashlib, zipfile, threading, collections
from http.server import HTTPServer, BaseHTTPRequestHandler
from pathlib import Path
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat

current,dest,tag=sys.argv[1:4]
partial = '--incremental' in sys.argv
gs=Path(__file__).resolve().parents[2]/'src/gs'
driver=r'''
#include <SDL3/SDL.h>
#include <string.h>
/* Emulate a Windows reader without FILE_SHARE_DELETE on Linux CI. */
static bool test_rename(const char *src,const char *dst) {
  if (strstr(src,"modern_renders/Modern.zip") && !strstr(src,".new"))
    return SDL_SetError("simulated ERROR_SHARING_VIOLATION");
  return SDL_RenamePath(src,dst);
}
#define SDL_RenamePath test_rename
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
  assert(state==(op==1||op==5||op==6||op==7 ? UPD_AVAILABLE : UPD_PAUSED));
  if(op==2)return 0;
  if(op==7){assert(!sU.plan);return 0;}
  Update_Download();
  if(op==5){assert(wait_state()==UPD_FAILED);return 0;}
  assert(wait_state()==UPD_READY);
  if(op==6)return 0;
  if(op==8){
    assert(sU.plan);
    assert(remove("modern_renders/static.bin")==0);
  }
  Update_Install();
  assert(wait_state()==(op==1||op==4||op==8?UPD_INSTALL_FAILED:UPD_INSTALLED));
  return 0;
}'''
key=Ed25519PrivateKey.generate()
pub=key.public_key().public_bytes(Encoding.Raw,PublicFormat.Raw).hex()
name='BT4decomp-linux-x64.zip'
safe=['BT4 Online Profile/cloudflare-v5-0.json','BT4 Online Profile/online_name.txt','saves/game','gamedata/a','mods/old/test','net_session/session','online_name.txt','bt3_settings.txt','bt3_mods.txt']
files=['BT4decomp','BT4decomp.dat','BT4decomp.mem']
buf=io.BytesIO()
with zipfile.ZipFile(buf,'w',compression=zipfile.ZIP_DEFLATED) as z:
    z.writestr('BT4decomp/modern_renders/Modern.zip',b'renders')
    z.writestr('BT4decomp/modern_renders/changed.zip',b'ABC')
    for path in files+safe:z.writestr('BT4decomp/'+path,b'new')
data={name:buf.getvalue(),name+'.sig':key.sign(buf.getvalue()).hex().encode()+b'\n'}
count=collections.Counter()
class Local(BaseHTTPRequestHandler):
    def log_message(self,*args):pass
    def do_GET(self):
        f=self.path.split('/')[-1]
        count[f]+=1
        if f=='latest':
            body=json.dumps({'tag_name':tag,'assets':[dict(name=n,size=len(d),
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
    if partial:
        sys.path.insert(0,str(gs.parents[1]/'tools'))
        import hotfix
        (d/'modern_renders').mkdir()
        static=d/'modern_renders/static.bin'
        static.write_bytes(b'x'*8192)
        full=d/name
        with zipfile.ZipFile(full,'w',compression=zipfile.ZIP_STORED) as z:
            for path in files+safe+['BT4_VERSION.txt','tbo/changed.bin']:
                z.writestr('BT4decomp/'+path,b'new')
            z.write(static,'BT4decomp/modern_renders/static.bin')
        assert hotfix.build(full,'v'+current,tag,
                            {'BT4decomp/modern_renders/static.bin':hashlib.sha256(static.read_bytes()).hexdigest()})
        for suffix in ('','.hotfix.zip','.plan'):
            blob=(d/(name+suffix)).read_bytes()
            data[name+suffix]=blob
            data[name+suffix+'.sig']=key.sign(blob).hex().encode()+b'\n'
        full.unlink()
    else:
        (d/'modern_renders').mkdir()
        locked=d/'modern_renders/Modern.zip'
        locked.write_bytes(b'renders')
        inode=locked.stat().st_ino
        changed=d/'modern_renders/changed.zip'
        changed.write_bytes(b'XYZ')
    (d/'driver.c').write_text(driver)
    for rev in (1,4):
        (d/'port_version.h').write_text(f'#define PORT_VERSION "{current if rev==1 else dest}"\n#define PORT_UPDATE_TEST_KEY "{pub}"\n')
        sp.run(['gcc','-O1','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-I',d,'-I',gs,d/'driver.c',
                *[(gs/'../../tests/update/legacy100.c' if rev==1 and current!='1.0.0' and x=='sign' else gs/('update_'+x+'.c')) for x in ('sign','crypto','monocypher')],'-lSDL3','-lm','-lpthread','-ldl','-o',d/str(rev)],check=True)
    for path in files+safe:
        (d/path).parent.mkdir(exist_ok=True,parents=True)
        (d/path).write_bytes(b'old')
    def run(op,receipt=0):
        env=dict(os.environ,BT3_UPDATE_API=api,NO_PROXY='127.0.0.1',no_proxy='127.0.0.1')
        env.pop('BT3_UPDATE_FAIL_AT',None)
        if op in (1,4):env['BT3_UPDATE_FAIL_AT']='2'
        sp.run([d/('1' if op else '4'),str(op),str(receipt)],env=env,cwd=d,check=True,timeout=30)
        if not partial:
            assert locked.read_bytes()==b'renders' and locked.stat().st_ino==inode
            assert changed.read_bytes()==(b'ABC' if op in (0,3) else b'XYZ')
        assert all((d/p).read_bytes()==b'old' for p in safe)
        assert all((d/p).read_bytes()==(b'old' if op in (1,2,4,5,6,7,8) else b'new') for p in files)
    if partial:
        original=name
        name+='.hotfix.zip'
        static.write_bytes(b'changed')
        run(7)
        static.write_bytes(b'x'*8192)
        assert count[original]==count[name]==0
    sig=data[name+'.sig']
    data[name+'.sig']=b'00'*64
    run(5)
    data[name+'.sig']=sig
    run(2);run(2)
    assert count[name]==1
    (d/'update/attempt.txt').unlink()
    run(1);run(2);run(2)
    assert count[name]==2
    if partial:
        run(8)
        assert not static.exists()
        static.write_bytes(b'x'*8192)
    run(4);run(3)
    if partial:
        assert count[original]==0
        assert (d/'tbo/changed.bin').read_bytes()==b'new'
        assert static.read_bytes()==b'x'*8192
    assert count[name]==2
    run(0,1);run(0);run(0)
    assert count[name]==2
    print(f'PASS bad signature refused, executable swap failed twice, cache reverified, {len(safe)} user files kept, 3 restarts',dict(count))
    srv.shutdown()
