"""Native integration lab. Run in an isolated Windows checkout with legacy/ and signed releases.
Real update/texture code, temporary test executables and local HTTP only. No game or account required.
"""
import collections, hashlib, json, os, shutil, subprocess, sys, tempfile, threading, time
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from zipfile import ZipFile
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat

sys.path.insert(0,str(Path('port/tools').resolve()))
import update_key
from bundle_r5_media import package_name, sha

texture = r'''
#include "gs_texpack.c"
#include <assert.h>
const char *Port_GetEnv(const char *name) { return SDL_getenv(name); }
/* The migration must not access GPU memory. Fail if it ever tries. */
uint32_t Gs_VramRead(uint32_t a,uint32_t b,uint32_t c,uint32_t x,uint32_t y) { abort(); }
const uint8_t *Gs_BlockPtr(uint32_t a,uint32_t b,uint32_t c,uint32_t x,uint32_t y) { abort(); }
int Port_Setting(const char *key,int def) { return !strcmp(key,"modern_renders") ? 1 : def; }
int Port_ZwHdPath(uint32_t key,char *out,int max) { return 0; }
void load_active(const char *name) {
    TexPack_Init();
    assert(sZipCount==1 && sCount==458 && strstr(sEntries[0].path,name));
    fprintf(stderr,"PASS Modern Renders active %s (%u textures)\n",name,sCount);
}
'''
driver = r'''
#include "net_update.c"
#include <assert.h>
void load_active(const char *);
static void wait_for(int expected) {
    for (int i=0;i<60000;i++) {
        int st=SDL_GetAtomicInt(&sU.state);
        if(st!=UPD_CHECKING && st!=UPD_DOWNLOADING && st!=UPD_VERIFYING && st!=UPD_INSTALLING) {
            fprintf(stderr,"state=%d expected=%d reason=%s\n",st,expected,sU.why);
            assert(st==expected);
            return;
        }
        SDL_Delay(5);
    }
    abort();
}
int main(int argc,char **argv) {
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    const char *v=NULL;
    int receipt=Update_LastResult(&v);
#ifdef LEGACY_TEST
    assert(receipt==0);
    load_active("Modern.zip");
    assert(!MoveFileW(L"modern_renders/Modern.zip",L"modern_renders/probe.zip"));
    DWORD code=GetLastError();
    fprintf(stderr,"Original rename error %lu\n",code);
    assert(code==ERROR_SHARING_VIOLATION || code==ERROR_ACCESS_DENIED);
    Update_Check(); wait_for(UPD_AVAILABLE);
    Update_Download(); wait_for(UPD_READY);
    Update_Install(); wait_for(UPD_INSTALLED);
    assert(Update_Relaunch());
#else
    assert(receipt==(argc==1?1:0));
    load_active(BT4_MODERN_NAME);
    Update_Check(); wait_for(UPD_NONE);
    for(int i=0;i<1200 && is_file("modern_renders/Modern.zip");i++) SDL_Delay(100);
    assert(!is_file("modern_renders/Modern.zip"));
    if(argc==1) assert(SDL_SaveFile("relaunch.ok","ok",2));
#endif
    return 0;
}
'''
key=Ed25519PrivateKey.generate()
pub=key.public_key().public_bytes(Encoding.Raw,PublicFormat.Raw).hex()
def compile_test(tmp,old):
    gs=Path('legacy' if old else '.', 'port/src/gs').resolve()
    rev=1 if old else 5
    (tmp/'port_version.h').write_text(f'#define PORT_VERSION "0.1.40.0-R5.{rev}"\n#define PORT_UPDATE_TEST_KEY "{pub}"\n')
    (tmp/'driver.c').write_text(driver)
    (tmp/'texture.c').write_text(texture)
    out=tmp/f'test{rev}.exe'
    subprocess.run(['gcc','-O2','-I',tmp,'-I',gs,'-I',gs.parents[1]/'include',
        *(['-DLEGACY_TEST'] if old else []),tmp/'driver.c',tmp/'texture.c',
        *[gs/f'update_{x}.c' for x in ('sign','crypto','monocypher')],
        '-lSDL3','-lwinhttp','-o',out],check=True)
    return out

name='BT4decomp-windows-x64.zip'
count=collections.Counter()
class Local(BaseHTTPRequestHandler):
    def do_GET(self):
        f=self.path.split('/')[-1]
        count[f]+=1
        if f=='latest':
            body=json.dumps({'tag_name':'v0.1.40.0-R5.5','assets':assets}).encode()
        elif f==name+'.sig': body=sig
        elif f==name: body=None
        else: return self.send_error(404)
        self.send_response(200)
        self.send_header('Content-Length',str(len(body) if body is not None else package.stat().st_size))
        self.end_headers()
        if body is None:
            with package.open('rb') as stream: shutil.copyfileobj(stream,self.wfile)
        else: self.wfile.write(body)

assert os.name=='nt' and not sys.flags.optimize
with tempfile.TemporaryDirectory() as td, HTTPServer(('127.0.0.1',0),Local) as srv:
    tmp=Path(td)
    legacy=compile_test(tmp,True)
    current=compile_test(tmp,False)
    for rev in (1,4):
        assert update_key.verify(update_key.header_key(),Path(f'{rev}.zip').read_bytes(),bytes.fromhex(Path(f'{rev}.zip.sig').read_text()))
        print('PASS official signature',rev)
    with ZipFile('1.zip') as z: z.extractall(tmp)
    root=tmp/'BT4decomp'
    exe=root/'BT4decomp.exe'
    shutil.copyfile(legacy,exe)
    old=root/'modern_renders/Modern.zip'
    with old.open('rb') as f: digest=sha(f)
    package=tmp/name
    safe=['saves/game','gamedata/a','mods/old/test','net_session/session','online_name.txt','bt3_settings.txt','bt3_mods.txt']
    for path in safe:
        (root/path).parent.mkdir(parents=True,exist_ok=True)
        (root/path).write_bytes(b'modern_renders=1\n')
    with ZipFile('4.zip') as z,ZipFile(package,'w') as out:
        for item in z.infolist():
            if item.filename=='BT4decomp/BT4decomp.exe':
                out.write(current,item.filename)
            elif item.filename=="BT4decomp/BT4_VERSION.txt":
                out.write("port/release/BT4_VERSION.txt",item.filename)
            else:
                from copy import copy
                dest=copy(item)
                dest.filename=package_name(package,item.filename,digest)
                with z.open(item) as src,out.open(dest,'w') as dst: shutil.copyfileobj(src,dst)
    blob=package.read_bytes()
    sig=key.sign(blob).hex().encode()+b'\n'
    api='http://127.0.0.1:'+str(srv.server_port)
    assets=[dict(name=k,size=len(b),browser_download_url=api+'/'+k,digest='sha256:'+hashlib.sha256(b).hexdigest()) for k,b in ((name,blob),(name+'.sig',sig))]
    del blob
    threading.Thread(target=srv.serve_forever,daemon=True).start()
    env=dict(os.environ,BT3_UPDATE_API=api)
    subprocess.run([exe],cwd=root,env=env,check=True,timeout=420)
    for i in range(140):
        if (root/'relaunch.ok').exists(): break
        time.sleep(1)
    assert (root/'relaunch.ok').read_bytes()==b'ok'
    for _ in range(2): subprocess.run([exe,'again'],cwd=root,env=env,check=True,timeout=100)
    assert count[name]==1 and count['latest']==4
    assert not old.exists()
    with old.with_name('Modern-'+digest[:16]+'.zip').open('rb') as f: assert sha(f)==digest
    assert all((root/p).read_bytes()==b'modern_renders=1\n' for p in safe)
    print('PASS WinHTTP, install, automatic relaunch, three starts, one verified copy, seven files preserved',count)
    srv.shutdown()
