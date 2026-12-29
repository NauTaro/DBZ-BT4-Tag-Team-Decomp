// The Worker grants display to both peers, selection only to the owner.
// Never persist payloads or make partial downloads visible to the loader.
struct ModelSpec { size_t bytes; const char *sha; };
static const ModelSpec duelSpecs[]={
    {534528,"042533c50a8de5d37c12547370534a40326fe81d740d8c0e05ae072b8314883a"},
    {567296,"abbcf4a0ac5b6482d37b0c014887268644cb70caf1cea9e7262986b25810c3bc"},
    {573440,"d087d8cc13ded1655a4d39d626a2e9267cdcd50becd173dc9afebf9463c8bb45"},
    {647168,"d883e9d8c68cfb25b24e3ca0658ee3ae6b85cb2c88cec9eac7d47ab12094e1c6"},
    {714752,"ba636826ff230e4d393ebaedcdc33e7922ae18af2579c26b401c890f61b5e5ba"},
    {976896,"b800bd6f64304f3da4ed3669fc6a1dae41359679f648285f9364595a59518406"},
};
struct DuelCache {
    std::mutex mutex;
    std::string generation;
    unsigned mask=0;
    Uint64 epoch=0, deadline=0;
    bool pending=false, ready=false, busy=false;
    SDL_Thread *thread=nullptr;
    std::array<std::string,6> data;
    void reset(){
        ++epoch; generation.clear(); mask=0; ready=pending=false;
        for(auto &s:data){std::fill(s.begin(),s.end(),0);s.clear();}
    }
    bool current(Uint64 id) const {return pending && epoch==id && SDL_GetTicks()<deadline;}
};
static DuelCache wardrobe;
struct ModelJob { Uint64 epoch; unsigned mask; std::string generation,access; };
static int SDLCALL loadDuel(void *arg){
    std::unique_ptr<ModelJob> job(static_cast<ModelJob*>(arg));
    std::array<std::string,6> downloaded;
    bool ok=true;
    for(int i=0;i<6 && ok;++i){
        if(!(job->mask & (i==5?2u:1u)))continue;
        {std::lock_guard<std::mutex> g(wardrobe.mutex);if(!wardrobe.current(job->epoch)){ok=false;break;}}
        const auto &spec=duelSpecs[i];
        auto &bytes=downloaded[i];
        Sj ignored;
        ok=http("/v5/duel-model",{{"index",i},{"generation",job->generation}},true,ignored,false,
                cloudHost,&job->access,false,nullptr,&bytes,spec.bytes);
        char hash[65]={};
        if(ok && bytes.size()==spec.bytes)UpdSha256_Hex(bytes.data(),bytes.size(),hash);
        ok=ok && !strcmp(hash,spec.sha);
    }
    std::lock_guard<std::mutex> g(wardrobe.mutex);
    if(wardrobe.epoch==job->epoch){
        wardrobe.ready=ok && wardrobe.current(job->epoch);
        if(wardrobe.ready)wardrobe.data.swap(downloaded);
        wardrobe.pending=false;
    }
    wardrobe.busy=false;
    return 0;
}
// Called only from the signaling thread. Copy its bearer, never share the identity object.
static void tickDuel(const std::string &access){
    std::lock_guard<std::mutex> g(wardrobe.mutex);
    if(wardrobe.busy || !wardrobe.current(wardrobe.epoch) || access.empty())return;
    if(wardrobe.thread)SDL_WaitThread(wardrobe.thread,nullptr);
    auto *job=new ModelJob{wardrobe.epoch,wardrobe.mask,wardrobe.generation,access};
    wardrobe.thread=SDL_CreateThread(loadDuel,"BT4 duel models",job);
    wardrobe.busy=wardrobe.thread!=nullptr;
    if(!wardrobe.busy){delete job;wardrobe.pending=false;}
}
extern "C" void Bt4DuelPlan(const char *generation,unsigned mask){
    std::lock_guard<std::mutex> g(wardrobe.mutex);
    if(!generation || !mask){wardrobe.reset();return;}
    if(wardrobe.generation==generation && wardrobe.mask==mask)return;
    wardrobe.reset();
    wardrobe.generation=generation;wardrobe.mask=mask;
    wardrobe.pending=true;wardrobe.deadline=SDL_GetTicks()+6500;
}
extern "C" int Bt4DuelPending(void){
    std::lock_guard<std::mutex> g(wardrobe.mutex);
    if(!wardrobe.current(wardrobe.epoch))wardrobe.pending=false;
    return wardrobe.pending;
}
extern "C" int Port_ExclusiveCostumeAssetsReady(void){
    std::lock_guard<std::mutex> g(wardrobe.mutex);
    return wardrobe.ready;
}
extern "C" long Bt4DuelRead(const char *path,long offset,void *dst,size_t count){
    std::lock_guard<std::mutex> g(wardrobe.mutex);
    if(!wardrobe.ready || offset<0)return -1;
    for(unsigned i=0;i<6;++i){
        char key[64];snprintf(key,sizeof key,"tbo/exclusive-costumes/%02u.bin",i*2);
        if(strcmp(path,key))continue;
        const auto &s=wardrobe.data[i];
        if(s.empty())return -1;
        if(!dst)return (long)s.size();
        if((size_t)offset>=s.size())return 0;
        const auto n=std::min(count,s.size()-(size_t)offset);
        memcpy(dst,s.data()+offset,n);return (long)n;
    }
    return -1;
}
