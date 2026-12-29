"""Exercise the production cleanup in an isolated directory. Pass the official Windows ZIP.
Windows uses real handles (MinGW with SDL3). Linux substitutes lock and disposition calls.
"""
from pathlib import Path
import tempfile, subprocess, shutil, os, sys, zipfile
src = Path(__file__).resolve().parents[2] / 'src/gs'
mock = r"""
#include <stdio.h>
#include <wchar.h>
#include <sys/stat.h>
typedef FILE *HANDLE;
typedef unsigned int DWORD;
typedef struct { unsigned dwFileAttributes; } BY_HANDLE_FILE_INFORMATION;
typedef struct { int DeleteFile; } FILE_DISPOSITION_INFO;
enum { TRUE=1, FILE_ATTRIBUTE_REPARSE_POINT=1, FILE_ATTRIBUTE_DIRECTORY=2,
       FILE_READ_ATTRIBUTES=4, FILE_SHARE_READ=8, FILE_SHARE_WRITE=16,
       GENERIC_READ=32, DELETE=64, ERROR_SHARING_VIOLATION=32, FileDispositionInfo=4 };
#define INVALID_HANDLE_VALUE NULL
#define MultiByteToWideChar(a,b,x,c,y,z) (mbstowcs(y,x,z)!=(size_t)-1)
#define CloseHandle fclose
#define GetLastError() (getenv("LOCK") ? 32 : 2)
#define CreateFileW(path,access,share,a,b,c,d) open_test(path,access,share)
static FILE *open_test(const wchar_t *path,int access,int share) {
    char name[1600];
    if (wcstombs(name,path,sizeof name)==(size_t)-1) return NULL;
    if (access&DELETE && (getenv("LOCK") || share!=FILE_SHARE_READ)) return NULL;
    struct stat s;
    if (lstat(name,&s) || S_ISLNK(s.st_mode)) return NULL;
    return fopen(name,"rb");
}
static int GetFileInformationByHandle(FILE *f,BY_HANDLE_FILE_INFORMATION *i) {
    struct stat s;
    if (fstat(fileno(f),&s)) return 0;
    i->dwFileAttributes=S_ISDIR(s.st_mode)?2:0;
    return 1;
}
static int ReadFile(FILE *f,void *p,size_t n,DWORD *got,void *unused) {
    *got=fread(p,1,n,f);
    return !ferror(f);
}
static int SetFileInformationByHandle(FILE *f,int op,FILE_DISPOSITION_INFO *i,size_t n) {
    struct stat a,b;
    return op==4 && i->DeleteFile && !fstat(fileno(f),&a) &&
           !stat("modern_renders/Modern.zip",&b) && a.st_ino==b.st_ino &&
           !remove("modern_renders/Modern.zip");
}
"""
driver = r"""
#include <stdlib.h>
#include <SDL3/SDL.h>
#ifndef _WIN32
#define _WIN32
#define LAB
#endif
#include "modern_cleanup.h"
int main(int argc,char **argv) {
#ifndef LAB
    HANDLE lock = INVALID_HANDLE_VALUE;
    if (getenv("LOCK")) {
        lock=CreateFileW(L"modern_renders/Modern.zip",GENERIC_READ,FILE_SHARE_READ,
                         NULL,OPEN_EXISTING,0,NULL);
        if (lock==INVALID_HANDLE_VALUE) return 3;
    }
#endif
    int result=modern_prune("./",BT4_MODERN_SHA);
#ifndef LAB
    if (lock!=INVALID_HANDLE_VALUE) CloseHandle(lock);
#endif
    return result==atoi(argv[1])?0:2;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    if os.name!='nt':
        (d/'windows.h').write_text(mock)
    (d/'test.c').write_text(driver)
    exe=d/'test.exe'
    subprocess.run(['gcc','-O2','-I',d,'-I',src,d/'test.c',src/'update_sign.c','-lSDL3','-o',exe],check=True)
    old=d/'modern_renders/Modern.zip'
    old.parent.mkdir()
    live=old.with_name('Modern-70c5c23db0e2bca1.zip')
    def run(result=0,locked=False):
        env=os.environ.copy()
        env.pop('LOCK',None)
        if locked: env['LOCK']='1'
        subprocess.run([exe,str(result)],cwd=d,env=env,check=True)
    with zipfile.ZipFile(sys.argv[1]) as z, z.open('BT4decomp/modern_renders/Modern.zip') as a, old.open('wb') as b:
        shutil.copyfileobj(a,b)
    size=old.stat().st_size
    run()
    assert old.exists()
    live.write_bytes(b'incomplete')
    run()
    assert old.exists()
    shutil.copyfile(old,live)
    run(-1,True)
    assert old.exists()
    with old.open('ab') as f: f.write(b'custom')
    run()
    assert old.stat().st_size==size+6
    with old.open('rb+') as f: f.truncate(size)
    run(1)
    run()
    assert not old.exists() and live.stat().st_size==size
    print('PASS',os.name,'missing, incomplete, locked, custom, verified, repeat. Removed',size,'bytes')
