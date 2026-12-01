/* Runs on the existing signaling thread, with a loopback listener only
 * while the player is authorizing in their browser. */
#ifdef _WIN32
using OAuthSocket = SOCKET;
static constexpr OAuthSocket oauthInvalid = INVALID_SOCKET;
static void oauthClose(OAuthSocket fd) { if (fd != oauthInvalid) closesocket(fd); }
#else
using OAuthSocket = int;
static constexpr OAuthSocket oauthInvalid = -1;
static void oauthClose(OAuthSocket fd) { if (fd != oauthInvalid) close(fd); }
#endif

static bool oauthReadable(OAuthSocket fd) {
    fd_set readers;
    FD_ZERO(&readers);
    FD_SET(fd, &readers);
    timeval instant{};
#ifdef _WIN32
    return select(0, &readers, nullptr, nullptr, &instant) > 0;
#else
    return select(fd + 1, &readers, nullptr, nullptr, &instant) > 0;
#endif
}

struct OnlineBrowserLogin {
    OAuthSocket listener = oauthInvalid, peer = oauthInvalid;
    Uint64 expires = 0, peerExpires = 0;
    bool recovery = false;
    std::string proof, request;

    void closePeer() {
        oauthClose(peer);
        peer = oauthInvalid;
        request.clear();
    }

    void reset() {
        oauthClose(listener);
        listener = oauthInvalid;
        closePeer();
        expires = 0;
        proof.clear();
    }

    ~OnlineBrowserLogin() { reset(); }

    bool open() {
#ifdef _WIN32
        static const bool socketsReady = [] {
            WSADATA data{};
            return WSAStartup(MAKEWORD(2, 2), &data) == 0;
        }();
        if (!socketsReady) return 0;
#endif
        listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (listener == oauthInvalid) return 0;
#ifndef _WIN32
        if (listener >= FD_SETSIZE) return 0;
#endif
#ifdef _WIN32
        BOOL exclusive = TRUE;
        setsockopt(listener, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *)&exclusive, sizeof(exclusive));
#else
        int reuse = 1;
        setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = htons(43820);
        return bind(listener, (sockaddr *)&address, sizeof(address)) == 0 && listen(listener, 3) == 0;
    }

    void answer(bool ok) {
        if (peer == oauthInvalid) return;
        const char *header = ok ? "HTTP/1.1 200 OK" : "HTTP/1.1 400 Bad Request";
        const char *message = ok ? "BT4 Online. Return to the game." : "BT4 Online. The code was not accepted.";
        std::string response = std::string(header) + "\r\nContent-Type: text/plain; charset=utf-8\r\n" +
            "Cache-Control: no-store\r\nConnection: close\r\nContent-Length: " + std::to_string(strlen(message)) +
            "\r\n\r\n" + message;
#ifdef SO_NOSIGPIPE
        int suppress = 1;
        setsockopt(peer, SOL_SOCKET, SO_NOSIGPIPE, &suppress, sizeof(suppress));
#endif
#ifdef MSG_NOSIGNAL
        send(peer, response.c_str(), (int)response.size(), MSG_NOSIGNAL);
#else
        send(peer, response.c_str(), (int)response.size(), 0);
#endif
        closePeer();
    }

    std::string poll(Uint64 now) {
        if (peer != oauthInvalid && now >= peerExpires) closePeer();
        if (peer == oauthInvalid && oauthReadable(listener)) {
            peer = accept(listener, nullptr, nullptr);
            peerExpires = now + 1000;
#ifndef _WIN32
            if (peer >= FD_SETSIZE) closePeer();
#endif
        }
        if (peer == oauthInvalid || !oauthReadable(peer)) return {};
        char buffer[1024];
        const int count = recv(peer, buffer, sizeof(buffer), 0);
        if (count <= 0 || request.size() + (size_t)count > 4096) { closePeer(); return {}; }
        request.append(buffer, count);
        if (request.find("\r\n\r\n") == std::string::npos) return {};
        static const std::string prefix = "GET /online-auth/return?ticket=";
        if (request.compare(0, prefix.size(), prefix) ||
            request.size() <= prefix.size() + 64 || request[prefix.size() + 64] != ' ') {
            answer(false);
            return {};
        }
        auto ticket = request.substr(prefix.size(), 64);
        if (ticket.find_first_not_of("0123456789abcdef") != std::string::npos) {
            answer(false);
            return {};
        }
        return ticket;
    }
};

/* Status values are shared with the menu, and contain no account credentials. */
static int oauthStatus(const Sj &result) {
    const auto error = str(result, "error");
    if (error == "OAUTH_NOT_CONFIGURED") return BT4_ONLINE_LOGIN_UNAVAILABLE;
    if (error == "OAUTH_ALREADY_LINKED") return BT4_ONLINE_LOGIN_ALREADY_LINKED;
    if (error == "OAUTH_ACCOUNT_NOT_FOUND") return BT4_ONLINE_LOGIN_NOT_FOUND;
    return BT4_ONLINE_LOGIN_FAILED;
}

static int cloudOAuthTick(OnlineBrowserLogin &login, Uint64 now) {
    const int command = state.oauthCommand.exchange(0);
    if (command == -1) {
        login.reset();
        state.oauthStatus = BT4_ONLINE_LOGIN_IDLE;
        return 0;
    }
    if (command > 0) {
        login.reset();
        login.recovery = command >= 3;
        const bool google = command % 2 == 0;
        Sj answer;
        if (!identitySlotFor(identities[2], cloudPreview() ? "cloudflare-v5-diostube-preview" : "cloudflare-v5") ||
            (!login.recovery && !cloudAuthenticate()) ||
            !http("/v5/auth/oauth/start", {{"provider", google ? "google" : "discord"},
                  {"action", login.recovery ? "recover" : "link"}}, !login.recovery, answer, false,
                  cloudHost, &identities[2].access)) {
            state.oauthStatus = oauthStatus(answer);
            return 0;
        }
        if (state.oauthCommand.load()) return 0;
        auto url = str(answer, "authorization_url");
        login.proof = str(answer, "proof");
        const char *expected = google ? "https://accounts.google.com/o/oauth2/v2/auth?" :
                                        "https://discord.com/oauth2/authorize?";
        if (login.proof.size() != 64 || url.compare(0, strlen(expected), expected) ||
            !login.open() || !SDL_OpenURL(url.c_str())) {
            login.reset();
            state.oauthStatus = BT4_ONLINE_LOGIN_FAILED;
            return 0;
        }
        login.expires = SDL_GetTicks() + 300000;
        state.oauthStatus = BT4_ONLINE_LOGIN_BROWSER;
    }
    if (login.listener == oauthInvalid) return 0;
    if (now >= login.expires) {
        login.reset();
        state.oauthStatus = BT4_ONLINE_LOGIN_FAILED;
        return 0;
    }
    auto ticket = login.poll(now);
    if (ticket.empty()) return 0;

    Sj answer;
    const auto prior = identities[2].user;
    const bool ok = http("/v5/auth/oauth/redeem", {{"proof", login.proof}, {"ticket", ticket}},
                         !login.recovery, answer, false, cloudHost, &identities[2].access) &&
                    cloudStoreSession(answer);
    login.answer(ok);
    login.reset();
    if (!ok) {
        state.oauthStatus = oauthStatus(answer);
        return 0;
    }
    return identities[2].user == prior ? 1 : 2;
}
