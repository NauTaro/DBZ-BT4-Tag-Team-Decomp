// Run with a disposable empty directory. No network or user profile data.
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include "../../src/gs/supabase_signal.cpp"
namespace fs=std::filesystem;
int main(int argc,char **argv){
    assert(argc==2);
    fs::path root=fs::u8path(argv[1]);assert(fs::is_empty(root));
    auto base=(root/"Instalación").u8string()+"/";
    auto old=(root/"old").u8string(),dest=base+"BT4 Online Profile";
    fs::create_directories(fs::u8path(base));fs::create_directories(old);
    std::string key="/cloudflare-v5-0";
    std::string data=R"({"refresh_token":"test-fixture","user_id":"00000000-0000-4000-8000-000000000000"})";
    auto put=[](std::string file,std::string s){std::ofstream(fs::u8path(file),std::ios::binary)<<s;};
    put(old+key+".json",data);put(old+key+".lock","");put(base+"online_name.txt","Prueba");
    put(old+"/other","keep");put(old+"/online-route.json","{}");
    assert(prepareProfile(base,old)==dest);
    assert(profileRead(dest+"/online_name.txt")=="Prueba"&&profileMissing(base+"online_name.txt"));
    assert(profileRead(dest+"/online-route.json")=="{}");
    assert(profileCode(profileRead(dest+key+".json"),false)==data);
    assert(profileMissing(old+key+".json")&&profileMissing(old+key+".lock"));
    assert(profileRead(old+"/other")=="keep");
    assert(prepareProfile(base,old)==dest);
    auto conflict=R"({"refresh_token":"other"})";
    put(old+key+".json",conflict);
    assert(prepareProfile(base,old)==dest);
    assert(profileRead(old+key+".json")==conflict);
    assert(profileCode(profileRead(dest+key+".json"),false)==data);
    put(old+"/cloudflare-v5-1.json","{");
    assert(prepareProfile(base,old).empty());
    assert(profileRead(old+"/cloudflare-v5-1.json")=="{");
    fs::remove(old+"/cloudflare-v5-1.json");
#ifndef _WIN32
    struct stat st;assert(!stat(dest.c_str(),&st)&& (st.st_mode&0777)==0700);
    assert(!stat((dest+key+".json").c_str(),&st)&&(st.st_mode&0777)==0600);
    int lock=open((old+key+".lock").c_str(),O_CREAT|O_RDWR,0600);
    assert(lock>=0&&flock(lock,LOCK_EX|LOCK_NB)==0);
    assert(!migrateOldSlot(old+key,dest+key));
    close(lock);
    fs::create_symlink(old+"/other",dest+"/trap");
    assert(!profileWrite(dest+"/trap","changed",true)&&profileRead(old+"/other")=="keep");
#else
    assert(profileRead(dest+key+".json").find("test-fixture")==std::string::npos);
#endif
    for(const auto &item:fs::directory_iterator(fs::u8path(dest)))
        assert(item.path().u8string().find(".writing-")==std::string::npos);
    std::cout<<"PASS migration, name, lock, unrelated files, conflict, corrupt source, storage protection, repeated startup\n";
}
