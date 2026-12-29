// Portable profile. Legacy paths are read only to migrate known files.
// Never log tokens. All new writes are private, staged beside their destination.
static bool profileOrdinary(const std::string &p,bool dir=false){
#ifdef _WIN32
    DWORD a=GetFileAttributesW(pathWide(p).c_str());
    return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_REPARSE_POINT) &&
        bool(a&FILE_ATTRIBUTE_DIRECTORY)==dir;
#else
    struct stat st;
    return lstat(p.c_str(),&st)==0 && (dir?S_ISDIR(st.st_mode):S_ISREG(st.st_mode)) && st.st_uid==geteuid();
#endif
}
static bool profileMissing(const std::string &p){
#ifdef _WIN32
    return GetFileAttributesW(pathWide(p).c_str())==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_FILE_NOT_FOUND;
#else
    struct stat st;
    return lstat(p.c_str(),&st)!=0 && errno==ENOENT;
#endif
}
static std::string profileRead(const std::string &p){
    if(!profileOrdinary(p))return {};
    auto f=SDL_IOFromFile(p.c_str(),"rb");if(!f)return {};
    auto n=SDL_GetIOSize(f);std::string data;
    if(n>0&&n<=16384){
        data.resize(size_t(n));
        if(SDL_ReadIO(f,data.data(),data.size())!=data.size())data.clear();
    }
    SDL_CloseIO(f);return data;
}
static bool profileWrite(const std::string &p,const std::string &data,bool replace){
    if(data.empty()||data.size()>16384||(!profileMissing(p)&&(!replace||!profileOrdinary(p))))return false;
    const auto stage=p+".writing-"+std::to_string(SDL_GetTicksNS());
#ifdef _WIN32
    auto tmp=pathWide(stage);
    HANDLE h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    DWORD n=0;bool ok=WriteFile(h,data.data(),DWORD(data.size()),&n,nullptr)&&n==data.size()&&FlushFileBuffers(h);
    CloseHandle(h);
    ok=ok&&profileRead(stage)==data&&MoveFileExW(tmp.c_str(),pathWide(p).c_str(),MOVEFILE_WRITE_THROUGH|(replace?MOVEFILE_REPLACE_EXISTING:0));
    if(!ok)DeleteFileW(tmp.c_str());
#else
    int fd=open(stage.c_str(),O_CREAT|O_EXCL|O_WRONLY|O_NOFOLLOW,0600);if(fd<0)return false;
    bool ok=write(fd,data.data(),data.size())==ssize_t(data.size())&&fsync(fd)==0;
    ok=close(fd)==0&&ok;
    ok=ok&&profileRead(stage)==data&&(replace?rename(stage.c_str(),p.c_str()):link(stage.c_str(),p.c_str()))==0;
    unlink(stage.c_str());
    if(ok){
        int dir=open(p.substr(0,p.rfind('/')).c_str(),O_RDONLY|O_DIRECTORY);
        if(dir<0)return false;
        ok=fsync(dir)==0;close(dir);
    }
#endif
    return ok&&profileRead(p)==data;
}
static std::string profileCode(const std::string &data,bool protect){
    if(data.empty())return {};
#ifdef _WIN32
    DATA_BLOB src={DWORD(data.size()),(BYTE*)data.data()},out={};
    BOOL ok=protect?CryptProtectData(&src,L"BT4 Online Profile",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out):
        CryptUnprotectData(&src,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out);
    if(!ok)return {};
    std::string result((char*)out.pbData,out.cbData);
    SecureZeroMemory(out.pbData,out.cbData);LocalFree(out.pbData);
    return result;
#else
    (void)protect;return data;
#endif
}
static bool validSession(const std::string &data){
    if(data.empty()||data.size()>=4096)return false;
    auto j=Sj::parse(data,nullptr,false);
    if(!j.is_object())return false;
    auto t=str(j,"refresh_token"),u=str(j,"user_id");
    return !t.empty()&&t.size()<=1024&&(!j.contains("user_id")||u.empty()||u.size()==36);
}
static bool migrateProfileFile(const std::string &src,const std::string &dst,bool session){
    if(profileMissing(src))return true;
    const auto data=profileRead(src);
    if(session?!validSession(data):data.empty())return false;
    if(profileMissing(dst)&&!profileWrite(dst,session?profileCode(data,true):data,false))return false;
    const auto stored=profileRead(dst);
    if((session?profileCode(stored,false):stored)!=data||profileRead(src)!=data)return false;
    return SDL_RemovePath(src.c_str());
}
static std::string oldNetwork(){
#ifdef _WIN32
    const char *root=SDL_getenv("APPDATA");
    return root&&*root?std::string(root)+"/NauTaro/BT4decomp/network":"";
#else
    const char *home=SDL_getenv("HOME");
#ifdef __APPLE__
    return home&&*home?std::string(home)+"/Library/Application Support/NauTaro/BT4decomp/network":"";
#else
    const char *xdg=SDL_getenv("XDG_DATA_HOME");
    const std::string root=xdg&&*xdg?xdg:home&&*home?std::string(home)+"/.local/share":"";
    return root.empty()?"":root+"/NauTaro/BT4decomp/network";
#endif
#endif
}
static bool migrateOldSlot(const std::string &old,const std::string &dest){
    const auto key=old+".lock",src=old+".json";
    if(profileMissing(key)&&profileMissing(src))return true;
    if(!profileMissing(key)&&!profileOrdinary(key))return false;
#ifdef _WIN32
    HANDLE h=CreateFileW(pathWide(key).c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER size={};bool empty=GetFileSizeEx(h,&size)&&!size.QuadPart;
#else
    int h=open(key.c_str(),O_RDWR|O_CREAT|O_NOFOLLOW,0600);if(h<0)return false;
    if(flock(h,LOCK_EX|LOCK_NB)){close(h);return false;}
    struct stat st;bool empty=fstat(h,&st)==0&&!st.st_size;
#endif
    bool ok=migrateProfileFile(src,dest+".json",true);
#ifdef _WIN32
    CloseHandle(h);
#else
    close(h);
#endif
    if(empty&&ok)SDL_RemovePath(key.c_str());
    return ok;
}
static std::string prepareProfile(const std::string &base,const std::string &old){
    if(base.empty())return {};
    const auto dir=base+"BT4 Online Profile";
#ifdef _WIN32
    if(!CreateDirectoryW(pathWide(dir).c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return {};
#else
    if(mkdir(dir.c_str(),0700)&&errno!=EEXIST)return {};
#endif
    if(!profileOrdinary(dir,true))return {};
#ifndef _WIN32
    if(chmod(dir.c_str(),0700))return {};
#endif
    const auto name=dir+"/online_name.txt";
    if(!profileMissing(base+"online_name.txt"))migrateProfileFile(base+"online_name.txt",name,false);
    if(!old.empty()&&profileOrdinary(old,true)){
        std::vector<std::string> refs={"cloudflare-v5","cloudflare-v5-diostube-preview"};
        for(const auto &endpoint:bt4route::endpoints){
            std::string host=endpoint.host;refs.push_back(host.substr(0,host.find('.')));
        }
        for(const auto &ref:refs)for(int i=0;i<16;i++){
            auto suffix="/"+ref+"-"+std::to_string(i);
            if(!migrateOldSlot(old+suffix,dir+suffix)&&profileMissing(dir+suffix+".json"))return {};
        }
        migrateProfileFile(old+"/online-route.json",dir+"/online-route.json",false);
        SDL_RemovePath(old.c_str()); // succeeds only for an empty directory
    }
    return dir;
}
static std::string sessionFolder(){
#ifdef BT4_DEVELOPMENT_BUILD
    const char *override=SDL_getenv("BT4_SIGNAL_SESSION_DIR");if(override&&*override)return override;
#endif
    static const std::string dir=[](){
        const char *b=SDL_GetBasePath();
        return b?prepareProfile(b,oldNetwork()):std::string();
    }();
    return dir;
}
extern "C" void Bt4ProfileName(char *buf,size_t size,const char *save){
    auto dir=sessionFolder();if(dir.empty())return;
    auto path=dir+"/online_name.txt";
    if(save){profileWrite(path,save,true);return;}
    if(buf&&size)SDL_strlcpy(buf,profileRead(path).c_str(),size);
}
