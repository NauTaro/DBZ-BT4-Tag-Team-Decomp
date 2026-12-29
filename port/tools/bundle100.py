"""Merge validated resources only, preserving each platform's signed runtime."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from hashlib import sha256
import json,sys,shutil,os
from copy import copy
def digest(f):
 h=sha256()
 for b in iter(lambda:f.read(1048576),b''): h.update(b)
 return h.hexdigest()
def require(ok,why):
 if not ok:raise ValueError(why)
def merge(archive,media):
 with media.open('rb') as f:require(digest(f)=='77c678a272fd7c226d9ec64ea5c276cc97df9990c062a73cd98d9300f71cc1a6','wrong tester ZIP')
 prefix='BT4decomp/'
 ref=json.loads(Path(__file__).with_name('assets100.json').read_text())
 win='windows-x64' in archive.name
 modern=ref['modern_renders/modern.zip'][2]
 live='modern_renders/Modern-'+modern[:16]+'.zip'
 tmp=archive.with_suffix('.candidate')
 try:
  with ZipFile(media) as src,ZipFile(archive) as base,ZipFile(tmp,'w',ZIP_DEFLATED,compresslevel=4) as out:
   names=set()
   def put(n,item,z):
    require(n.casefold() not in names and n.startswith(prefix) and '..' not in n.split('/') and '\\' not in n,n)
    names.add(n.casefold())
    info=copy(item);info.filename=n
    with z.open(item) as a,out.open(info,'w') as b:shutil.copyfileobj(a,b,1048576)
   for i in base.infolist():
    if i.is_dir(): continue
    if i.filename.startswith(prefix+'modern_renders/'):continue
    put(i.filename,i,base)
   require(prefix.lower()+('bt4decomp.exe' if win else 'bt4decomp') in names,'missing native runtime')
   require(base.read(prefix+'BT4_VERSION.txt').splitlines()[0]==b'BT4Decomp 1.0.0 | B14 Rev2','wrong package version')
   targets={}
   for k,(path,size,sha) in ref.items():
    require(k.startswith(('modern_renders/','gamedata/')),k)
    item=src.getinfo('BT4Decomp-1.0.0-Windows-x64-1-Juego/'+path)
    target=prefix+('bt4-content-100/' if k.startswith('gamedata/') else '')+(live if win and k=='modern_renders/modern.zip' else path)
    put(target,item,src);targets[target]=sha
   require(len(targets)==1654,'incomplete resources')
   out.writestr(prefix+'bt4-content-100/pending',b'1.0.0\n')
  with ZipFile(tmp) as z:
   require(z.testzip() is None and len(z.infolist())<4096,'integrity or capacity')
   for path,h in targets.items():
    with z.open(path) as f:require(digest(f)==h,path)
   if win:require(prefix+'modern_renders/Modern.zip' not in z.namelist(),'legacy lock')
  os.replace(tmp,archive)
 finally: tmp.unlink(missing_ok=True)
if __name__=='__main__':
 for name in sys.argv[2:]:merge(Path(name),Path(sys.argv[1]))
