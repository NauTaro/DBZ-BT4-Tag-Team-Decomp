/* Passwords are submitted over the existing HTTPS transport, outside the game thread. */
static int cloudAccountTick(){
    int action;
    unsigned revision;
    std::string name, password;
    {
        std::lock_guard<std::mutex> guard(state.lock);
        action=state.accountCommand;
        if(!action)return 0;
        state.accountCommand=0;
        revision=state.accountRevision;
        name.swap(state.accountName);
        password.swap(state.accountPassword);
    }
    auto &identity=identities[2];
    const bool signIn=action==BT4_ACCOUNT_SIGN_IN;
    const bool resume=action==BT4_ACCOUNT_RESUME;
    const bool guest=action==BT4_ACCOUNT_GUEST;
    const bool local=identitySlotFor(identity,cloudPreview()?"cloudflare-v5-diostube-preview":"cloudflare-v5");
    const auto prior=identity.user;
    Sj answer;
    bool ok=false;
    if(local&&(signIn||cloudAuthenticate(nullptr,!resume))){
        if(guest)ok=true;
        else if(resume)ok=http("/v5/auth/password",{{"action","resume"}},true,answer,false,cloudHost,&identity.access);
        else ok=http("/v5/auth/password",{{"action",signIn?"login":"register"},{"name",name},{"password",password}},
                     !signIn,answer,false,cloudHost,&identity.access);
    }
    std::fill(password.begin(),password.end(),0);
    cloudRecordBan(answer);
    std::lock_guard<std::mutex> guard(state.lock);
    if(revision!=state.accountRevision)return 0;
    if(ok&&(guest||resume||cloudStoreSession(answer))){
        return !resume&&identity.user!=prior?2:1;
    }
    const auto error=str(answer,"error");
    state.accountStatus=resume?BT4_ONLINE_LOGIN_IDLE:
        error=="NICKNAME_TAKEN"?BT4_ONLINE_LOGIN_NAME_TAKEN:
        error=="ACCOUNT_NAME_MISMATCH"?BT4_ONLINE_LOGIN_NAME_MISMATCH:
        error=="ACCOUNT_ALREADY_REGISTERED"?BT4_ONLINE_LOGIN_REGISTERED:
        error.empty()||error=="BAD_REQUEST"?BT4_ONLINE_LOGIN_UNAVAILABLE:BT4_ONLINE_LOGIN_FAILED;
    return 0;
}
