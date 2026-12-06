/* Run only between classic-room peers who advertised the BT4 recipe protocol. */
static ZwSync *sZwLobby;
static int sZwRelease, sZwPrepared, sZwMembers, sZwMap[8];
static uint32_t sZwIds[8];
static int sZwSeats[2];
static uint32_t sZwOldEpoch;

static void zw_audit(const char *verb, uint32_t type, int peer) {
    if (getenv("BT4_RENDER_TEST") && getenv("BT4_ZW_WIRE_AUDIT") &&
        type >= ZWS_READY && type <= ZWS_ERROR) {
        fprintf(stderr, "BT4 Z Warriors: %s control %u peer %d\n", verb, type, peer);
    }
}

static void zw_send(void *unused, int peer, const uint8_t *bytes, int length) {
    (void)unused;
    if (sL.on == 1 && peer > 0 && peer < sZwMembers) {
        Member *member = &sL.m[sZwMap[peer]];
        if (member->on && member->id == sZwIds[peer]) {
            zw_audit("sent", get(bytes, 1), peer);
            send_to(bytes, length, &member->addr);
        }
    } else if (sL.on == 2 && peer == 0) {
        zw_audit("sent", get(bytes, 1), peer);
        send_to(bytes, length, &sL.owner);
    }
}

static void zw_sync_drop(int restore) {
    if (sZwLobby) {
        sZwOldEpoch = Zws_Epoch(sZwLobby);
        Zws_Free(sZwLobby);
        sZwLobby = NULL;
    }
    if (restore) {
        sZwPrepared = 0;
        PortZw_NetRestore();
    }
}

static int zw_begin(void) {
    extern int Port_WarriorCount(void);
    int players[2] = {-1,-1};
    int hasRoster = Port_WarriorCount() > 0;
    if (sZwRelease || sL.mode) return 1;
    if (sZwLobby) return 0;
    sZwMembers = 0;
    for (int k = 0; k < LOBBY_SLOTS; ++k) {
        if (!sL.m[k].on) continue;
        if ((k > 0 && !sL.m[k].supportsZw) || sZwMembers == SDL_arraysize(sZwMap)) return 1;
        if (k == sL.slot[0] || k == sL.slot[1]) hasRoster |= sL.m[k].zwHasRoster;
        if (k == sL.slot[0]) players[0] = sZwMembers;
        if (k == sL.slot[1]) players[1] = sZwMembers;
        sZwMap[sZwMembers] = k;
        sZwIds[sZwMembers++] = sL.m[k].id;
    }
    if (!hasRoster || players[0] < 0 || players[1] < 0) return 1;
    sZwSeats[0] = sL.slot[0];
    sZwSeats[1] = sL.slot[1];
    sZwLobby = Zws_Owner(sZwMembers, players[0], players[1], os_random32() | 1U, zw_send, NULL);
    if (sZwLobby == NULL) return 1;
    Zws_SetBalance(sZwLobby, !sL.zwBalanceOff);
    note_set("Sharing custom characters...");
    return 0;
}

static int zw_packet(const uint8_t *pkt, int length, const struct sockaddr_in *from, uint32_t type) {
    if (type < ZWT_FIRST || type > ZWS_LAST) return 0;
    if (sL.on == 1 && sZwLobby) {
        for (int k = 1; k < sZwMembers; ++k) {
            Member *member = &sL.m[sZwMap[k]];
            if (member->on && member->id == sZwIds[k] && same(from,&member->addr)) {
                member->heardNs = now_ns();
                zw_audit("received", type, k);
                Zws_Receive(sZwLobby,k,pkt,length,member->heardNs);
                break;
            }
        }
    } else if (sL.on == 2 && sL.state == 2 && same(from,&sL.owner)) {
        if (!sZwLobby && sL.phase == 0 && type == ZWS_BEGIN && length >= 24 && get(pkt,2) != sZwOldEpoch)
            sZwLobby = Zws_Member(zw_send,NULL);
        if (sZwLobby) {
            sL.heardNs = now_ns();
            zw_audit("received", type, 0);
            Zws_Receive(sZwLobby,0,pkt,length,sL.heardNs);
        }
    }
    return 1;
}

static void zw_tick(void) {
    if (!sZwLobby) return;
    if (sL.on == 1) {
        int stale = sL.slot[0] != sZwSeats[0] || sL.slot[1] != sZwSeats[1];
        for (int k = 0; k < sZwMembers; ++k)
            stale |= !sL.m[sZwMap[k]].on || sL.m[sZwMap[k]].id != sZwIds[k];
        if (stale) { zw_sync_drop(1); note_set("The lobby changed. Start the match again."); return; }
    }
    Zws_Tick(sZwLobby,now_ns());
    int state = Zws_State(sZwLobby);
    if (state < 0) {
        note_set(Zws_Error(sZwLobby));
        zw_sync_drop(1);
        if (sL.on == 1) {
            sL.matchStockFallback = 1;
            sZwRelease = 1;
            if (match_begin()) note_set("Starting with the original roster.");
            sZwRelease = 0;
        }
    } else if (state == 1) {
        if (!sZwPrepared && getenv("BT4_RENDER_TEST")) fprintf(stderr,"BT4 Z Warriors: shared roster ready\n");
        sZwPrepared = 1;
        if (sL.on == 1) {
            sZwRelease = 1;
            match_begin();
            sZwRelease = 0;
            zw_sync_drop(0);
        }
    }
}

int Lobby_ZwPrepared(void) { return sZwPrepared && PortZw_NetActive(); }
