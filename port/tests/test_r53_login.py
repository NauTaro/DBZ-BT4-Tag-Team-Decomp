from pathlib import Path
import subprocess,tempfile,os
os.chdir(Path(__file__).resolve().parents[1]/"src/gs")
s=Path('supabase_signal.cpp').read_text()
a=Path('cloudflare_signal.inc').read_text()
h=r'''
#include <string>
#include <mutex>
#include <cstring>
#include <cassert>
#include <curl/curl.h>
#include "supabase_signal.h"
#include "../../third_party/voice/json.hpp"
using Sj=nlohmann::json;
struct Identity{std::string user,access,refresh;long renewAt=0;} identities[3];
int activeProject=0;
Identity &currentIdentity(){return identities[activeProject];}
struct {std::mutex lock;bool quit=false;int accountCommand,accountStatus;unsigned accountRevision;std::string accountName,accountPassword;}state;
bool identitySlotFor(Identity&,const char*){return true;}
bool identitySlot(){return true;}
bool saveIdentityFor(Identity&){return true;}
void saveIdentity(){}
void cloudRecordBan(const Sj&){}
int SDL_GetTicks(){return 1;}
#define SDL_getenv getenv
int waits=0,calls=0;
void SDL_Delay(int){++waits;}
struct Endpoint{const char *key="",*url="https://fixture.invalid";};
Endpoint endpoint(){return {};}
#define BT4_PROFILE_MEDIA_WIRE_CAP 50000
#define BT4_DIOS_GIF_WIRE 50000
struct Reply {int err;long code;std::string payload;};
std::vector<Reply> replies;
void *sink;
size_t (*writer)(char*,size_t,size_t,void*);
template<class T>void opt(CURL*,CURLoption key,T v){
 if constexpr(std::is_same_v<T,decltype(writer)>)writer=v;
 else if constexpr(std::is_pointer_v<T>)if(key==CURLOPT_WRITEDATA)sink=(void*)v;
}
int perform(){
 auto &r=replies.at(calls++);
 writer(r.payload.data(),1,r.payload.size(),sink);
 return r.err;
}
#undef curl_easy_setopt
#undef curl_easy_getinfo
#define curl_easy_setopt opt
#define curl_easy_perform(q) perform()
#define curl_easy_getinfo(q,k,p) (*(p)=replies.at(calls-1).code)
'''
h+=s[s.index('std::string str('):s.index('struct Job{')]+s[s.index('static bool http('):s.index('static bool authenticate()')]
h+=a[:a.index('static void cloudRecordBan(')]+Path('online_password_client.inc').read_text()
h+=r'''
int run(std::vector<Reply> seq,int action=2){
 replies=seq;calls=waits=0;
 state.accountCommand=action;state.accountStatus=0;
 state.accountPassword="synthetic";state.accountName="fixture";
 int ok=cloudAccountTick();
 assert(calls==seq.size());
 return ok?1:state.accountStatus;
}
int main(){
 Reply dns{6,0,""},conn{7,0,""},ok{0,200,R"({"user":{"id":"aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa"},"access_token":"ok","refresh_token":"r"})"};
 assert(run({dns,ok})==1&&waits==1);
 assert(run({conn,dns})==BT4_ONLINE_LOGIN_DNS&&waits==1);
 assert(run({{60,0,""}})==BT4_ONLINE_LOGIN_TLS&&!waits);
 assert(run({{28,0,""}})==BT4_ONLINE_LOGIN_TIMEOUT&&!waits);
 assert(run({{18,200,"{"}})==BT4_ONLINE_LOGIN_SERVER);
 assert(run({{0,200,"<html>"}})==BT4_ONLINE_LOGIN_SERVER);
 assert(run({{18,429,""}})==BT4_ONLINE_LOGIN_WAIT);
 assert(run({{0,401,R"({"error":"AUTH_INVALID_CREDENTIALS"})"}})==BT4_ONLINE_LOGIN_FAILED);
 assert(run({{0,403,R"({"error":"ACCOUNT_BANNED"})"}})==BT4_ONLINE_LOGIN_DENIED);
 assert(run({{0,403,"<html>Access denied</html>"}})==BT4_ONLINE_LOGIN_FILTER&&!waits);
 assert(run({{0,407,""}})==BT4_ONLINE_LOGIN_FILTER);
 assert(run({{0,200,"{}"}})==BT4_ONLINE_LOGIN_SERVER);
 assert(run({{0,200,R"({"error":"ACCOUNT_BANNED"})"}})==BT4_ONLINE_LOGIN_DENIED);
 assert(run({{0,423,R"({"error":"ACCOUNT_UNAVAILABLE"})"}})==BT4_ONLINE_LOGIN_DENIED);
 assert(run({{0,503,""}})==BT4_ONLINE_LOGIN_SERVER);
 assert(run({{0,408,""}})==BT4_ONLINE_LOGIN_TIMEOUT);
 assert(run({{0,200,"{}"}},BT4_ACCOUNT_RESUME)==BT4_ONLINE_LOGIN_IDLE);
 assert(run({{0,200,R"({"state":"ready"})"}},BT4_ACCOUNT_RESUME)==1);
 assert(run({dns},3)==BT4_ONLINE_LOGIN_DNS&&!waits);
 assert(run({{0,401,R"({"error":"AUTH_REQUIRED"})"}},3)==BT4_ONLINE_LOGIN_REAUTH);
 assert(identities[2].access.empty()&&identities[2].refresh=="r");
 identities[2]={};identities[1].refresh="old";
 Reply stale{0,400,R"({"error_code":"refresh_token_not_found"})"};
 assert(run({stale},4)==BT4_ONLINE_LOGIN_REAUTH);
 identities[0].refresh="other";
 assert(run({stale,{0,503,""}},4)==BT4_ONLINE_LOGIN_SERVER);
 assert(run({stale,ok,ok},4)==1);
 assert(activeProject==0);
 puts("PASS auth and session recovery, simulated curl, no external requests");
}
'''
with tempfile.TemporaryDirectory() as d:
 exe=Path(d)/'test'
 subprocess.run(['g++','-std=c++17','-I.','-x','c++','-','-lcurl','-o',exe],input=h,text=True,check=True)
 subprocess.run([exe],check=True)
# Run the WinHTTP branch with a deterministic stand-in for the Windows API.
win=r'''
#define _WIN32
using DWORD=unsigned;
using HINTERNET=void*;
#define WinHttpOpen(...) ((void*)1)
#define WinHttpConnect(...) ((void*)2)
#define WinHttpOpenRequest(...) ((void*)3)
#define WinHttpSetTimeouts(...) ((void)0)
#define WinHttpSetOption(...) true
#define WinHttpCloseHandle(...) ((void)0)
#define WINHTTP_OPTION_REDIRECT_POLICY_NEVER 0
#define ERROR_WINHTTP_NAME_NOT_RESOLVED 12007
#define ERROR_WINHTTP_CANNOT_CONNECT 12029
#define SetLastError(x) ((void)0)
#define GetLastError() replies.at(calls-1).err
#define WinHttpSendRequest(...) sendfake()
#define WinHttpReceiveResponse(...) (GetLastError()!=12002)
#define WinHttpQueryHeaders(a,b,c,p,d,e) ((*(p)=replies.at(calls-1).code),true)
bool delivered;
bool sendfake(){
 delivered=false;
 auto err=replies.at(calls++).err;
 return err!=12007 && err!=12029 && err!=12175;
}
bool WinHttpReadData(void*,char* buf,size_t size,DWORD* n){
 auto &r=replies.at(calls-1);
 if(delivered){*n=0;return !r.err;}
 assert(r.payload.size()<size);
 *n=r.payload.size();memcpy(buf,r.payload.data(),*n);delivered=true;return true;
}
'''
h=h.replace('static bool http(',win+'\nstatic bool http(').replace('dns{6,','dns{12007,').replace('conn{7,','conn{12029,').replace('{{60,','{{12175,').replace('{{28,','{{12002,').replace('simulated curl','simulated WinHTTP')
with tempfile.TemporaryDirectory() as d:
 exe=Path(d)/'test'
 subprocess.run(['g++','-std=c++17','-I.','-x','c++','-','-o',exe],input=h,text=True,check=True)
 subprocess.run([exe],check=True)
