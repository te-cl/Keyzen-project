/* Keyzen 打字课 — 局域网联机比赛实现
   协议走 TCP，每行一条消息，字段用竖线分隔。
   房主只转发进度，不保存比赛结果。 */
#include <winsock2.h>
#include "race.h"

#include <cstdio>

namespace {

const unsigned int kInvalidSocket = (unsigned int)~0;

std::string IntToAscii(int value) {
    char buf[32];
    sprintf(buf, "%d", value);
    return std::string(buf);
}

int AsciiToInt(const std::string& text) {
    return atoi(text.c_str());
}

std::string OneLine(const WString& text) {
    return WideToUtf8(text);
}

std::vector<std::string> SplitFields(const std::string& line) {
    std::vector<std::string> out;
    std::string current;
    for (size_t i = 0; i < line.size(); ++i) {
        char ch = line[i];
        if (ch == '|') {
            out.push_back(current);
            current.clear();
        } else if (ch != '\r' && ch != '\n') {
            current.push_back(ch);
        }
    }
    out.push_back(current);
    return out;
}

WString CleanName(const WString& name) {
    WString out;
    for (size_t i = 0; i < name.size() && out.size() < 20; ++i) {
        wchar_t ch = name[i];
        if (ch == L'|' || ch == L'\r' || ch == L'\n') continue;
        out.push_back(ch);
    }
    return Trim(out);
}

WString CleanRaceText(const WString& text) {
    WString out;
    for (size_t i = 0; i < text.size() && out.size() < 320; ++i) {
        wchar_t ch = text[i];
        if (ch == L'|' || ch == L'\r' || ch == L'\n') {
            out.push_back(L' ');
        } else {
            out.push_back(ch);
        }
    }
    return Trim(out);
}

} // namespace

RaceNet::RaceNet()
    : thread_(NULL), listenSock_(kInvalidSocket), serverSock_(kInvalidSocket),
      running_(false), host_(false), connected_(false), started_(false),
      hasWinner_(false), wsaReady_(false), port_(47821), localId_(-1),
      nextId_(1), winnerId_(-1) {
    InitializeCriticalSection(&cs_);
}

RaceNet::~RaceNet() {
    Stop();
    DeleteCriticalSection(&cs_);
}

bool RaceNet::OpenWinsock(WString& error) {
    if (wsaReady_) return true;
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        error = L"winsock";
        return false;
    }
    wsaReady_ = true;
    return true;
}

void RaceNet::CloseAll() {
    if (listenSock_ != kInvalidSocket) {
        closesocket((SOCKET)listenSock_);
        listenSock_ = kInvalidSocket;
    }
    if (serverSock_ != kInvalidSocket) {
        closesocket((SOCKET)serverSock_);
        serverSock_ = kInvalidSocket;
    }
    for (std::map<int, Peer>::iterator it = peers_.begin(); it != peers_.end(); ++it) {
        if (it->second.sock != kInvalidSocket) closesocket((SOCKET)it->second.sock);
    }
    peers_.clear();
}

void RaceNet::SendTo(unsigned int sock, const std::string& line) {
    if (sock == kInvalidSocket) return;
    std::string data = line;
    data += "\n";
    int sent = 0;
    int total = (int)data.size();
    while (sent < total) {
        int n = send((SOCKET)sock, data.c_str() + sent, total - sent, 0);
        if (n <= 0) return;
        sent += n;
    }
}

void RaceNet::Broadcast(const std::string& line) {
    for (std::map<int, Peer>::iterator it = peers_.begin(); it != peers_.end(); ++it) {
        SendTo(it->second.sock, line);
    }
}

std::string RaceNet::PlayerLine(const RacePlayer& p) const {
    return "J|" + IntToAscii(p.id) + "|" + OneLine(p.name);
}

std::string RaceNet::ProgressLine(int id, const RacePlayer& p) const {
    return "P|" + IntToAscii(id) + "|" + IntToAscii(p.progress) + "|" +
           IntToAscii(p.errors) + "|" + IntToAscii(p.wpm) + "|" +
           (p.finished ? "1" : "0") + "|" + IntToAscii((int)p.finishMs);
}

void RaceNet::HandleJoins(int id, const WString& rawName) {
    WString name = CleanName(rawName);
    if (name.empty()) name = L"玩家";

    std::map<int, Peer>::iterator pit = peers_.find(id);
    if (pit == peers_.end()) return;

    bool isNew = players_.find(id) == players_.end();
    RacePlayer& p = players_[id];
    p.id = id;
    p.name = name;
    p.local = false;

    SendTo(pit->second.sock, "W|" + IntToAscii(id) + "|" + OneLine(name));
    for (std::map<int, RacePlayer>::const_iterator it = players_.begin();
         it != players_.end(); ++it) {
        SendTo(pit->second.sock, PlayerLine(it->second));
    }
    if (isNew) {
        for (std::map<int, Peer>::iterator it = peers_.begin(); it != peers_.end(); ++it) {
            if (it->first != id) SendTo(it->second.sock, PlayerLine(p));
        }
    }
    connected_ = true;
    status_ = L"connected";
}

void RaceNet::UpdatePlayer(int id, int progress, int errors, int wpm,
                           bool finished, DWORD elapsed) {
    std::map<int, RacePlayer>::iterator it = players_.find(id);
    if (it == players_.end()) return;
    RacePlayer& p = it->second;
    if (progress < 0) progress = 0;
    if (errors < 0) errors = 0;
    if (wpm < 0) wpm = 0;
    p.progress = progress;
    p.errors = errors;
    p.wpm = wpm;
    if (finished) {
        p.finished = true;
        p.finishMs = elapsed;
    }
}

void RaceNet::MaybeWin(int id) {
    if (!host_ || hasWinner_) return;
    std::map<int, RacePlayer>::iterator it = players_.find(id);
    if (it == players_.end() || !it->second.finished) return;
    hasWinner_ = true;
    winnerId_ = id;
    Broadcast("X|" + IntToAscii(id) + "|" + IntToAscii((int)it->second.finishMs));
}

void RaceNet::ProcessHostLine(int peerId, const std::string& line) {
    std::vector<std::string> f = SplitFields(line);
    if (f.empty() || f[0].empty()) return;
    std::map<int, Peer>::iterator pit = peers_.find(peerId);
    if (pit == peers_.end()) return;

    if (f[0] == "N" && f.size() >= 2) {
        if (started_) {
            SendTo(pit->second.sock, "Q|started");
            closesocket((SOCKET)pit->second.sock);
            peers_.erase(pit);
            return;
        }
        HandleJoins(peerId, Utf8ToWide(f[1]));
        return;
    }
    if (f[0] == "P" && f.size() >= 6) {
        int progress = AsciiToInt(f[1]);
        int errors = AsciiToInt(f[2]);
        int wpm = AsciiToInt(f[3]);
        bool finished = AsciiToInt(f[4]) != 0;
        DWORD elapsed = (DWORD)AsciiToInt(f[5]);
        UpdatePlayer(peerId, progress, errors, wpm, finished, elapsed);
        std::map<int, RacePlayer>::iterator pit2 = players_.find(peerId);
        if (pit2 != players_.end()) {
            Broadcast(ProgressLine(peerId, pit2->second));
            MaybeWin(peerId);
        }
        return;
    }
    if (f[0] == "Q") {
        closesocket((SOCKET)pit->second.sock);
        peers_.erase(pit);
        players_.erase(peerId);
        Broadcast("L|" + IntToAscii(peerId));
        if (peers_.empty()) status_ = L"listening";
        return;
    }
}

void RaceNet::ProcessClientLine(const std::string& line) {
    std::vector<std::string> f = SplitFields(line);
    if (f.empty() || f[0].empty()) return;

    if (f[0] == "W" && f.size() >= 2) {
        localId_ = AsciiToInt(f[1]);
        RacePlayer& p = players_[localId_];
        p.id = localId_;
        p.local = true;
        if (f.size() >= 3) p.name = Utf8ToWide(f[2]);
        connected_ = true;
        status_ = L"connected";
        return;
    }
    if (f[0] == "J" && f.size() >= 3) {
        int id = AsciiToInt(f[1]);
        RacePlayer& p = players_[id];
        p.id = id;
        p.name = Utf8ToWide(f[2]);
        p.local = (id == localId_);
        return;
    }
    if (f[0] == "L" && f.size() >= 2) {
        players_.erase(AsciiToInt(f[1]));
        return;
    }
    if (f[0] == "S" && f.size() >= 2) {
        started_ = true;
        hasWinner_ = false;
        winnerId_ = -1;
        text_ = Utf8ToWide(f[1]);
        for (std::map<int, RacePlayer>::iterator it = players_.begin();
             it != players_.end(); ++it) {
            it->second.progress = 0;
            it->second.errors = 0;
            it->second.wpm = 0;
            it->second.finished = false;
            it->second.finishMs = 0;
        }
        return;
    }
    if (f[0] == "P" && f.size() >= 7) {
        int id = AsciiToInt(f[1]);
        UpdatePlayer(id, AsciiToInt(f[2]), AsciiToInt(f[3]),
                     AsciiToInt(f[4]), AsciiToInt(f[5]) != 0,
                     (DWORD)AsciiToInt(f[6]));
        std::map<int, RacePlayer>::iterator it = players_.find(id);
        if (it != players_.end()) it->second.local = (id == localId_);
        return;
    }
    if (f[0] == "X" && f.size() >= 2) {
        hasWinner_ = true;
        winnerId_ = AsciiToInt(f[1]);
        return;
    }
    if (f[0] == "Q") {
        status_ = (f.size() >= 2) ? Utf8ToWide(f[1]) : L"closed";
        running_ = false;
        return;
    }
}

void RaceNet::RunHost() {
    while (running_) {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET((SOCKET)listenSock_, &readSet);
        SOCKET maxSock = (SOCKET)listenSock_;
        std::vector<unsigned int> socks;
        for (std::map<int, Peer>::iterator it = peers_.begin(); it != peers_.end(); ++it) {
            socks.push_back(it->second.sock);
            FD_SET((SOCKET)it->second.sock, &readSet);
            if ((SOCKET)it->second.sock > maxSock) maxSock = (SOCKET)it->second.sock;
        }
        timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 100000;
        int ready = select((int)maxSock + 1, &readSet, NULL, NULL, &tv);
        if (!running_) break;
        if (ready <= 0) continue;

        if (FD_ISSET((SOCKET)listenSock_, &readSet)) {
            SOCKET client = accept((SOCKET)listenSock_, NULL, NULL);
            if (client != INVALID_SOCKET) {
                if (peers_.size() >= 8) {
                    SendTo((unsigned int)client, "Q|full");
                    closesocket(client);
                } else {
                    Peer peer;
                    peer.sock = (unsigned int)client;
                    peer.id = nextId_++;
                    peers_[peer.id] = peer;
                }
            }
        }

        for (size_t i = 0; i < socks.size(); ++i) {
            unsigned int sock = socks[i];
            if (!FD_ISSET((SOCKET)sock, &readSet)) continue;
            int peerId = -1;
            for (std::map<int, Peer>::iterator it = peers_.begin(); it != peers_.end(); ++it) {
                if (it->second.sock == sock) { peerId = it->first; break; }
            }
            if (peerId < 0) continue;
            char buf[1024];
            int n = recv((SOCKET)sock, buf, sizeof(buf), 0);
            if (n <= 0) {
                EnterCriticalSection(&cs_);
                std::map<int, Peer>::iterator pit = peers_.find(peerId);
                if (pit != peers_.end()) {
                    closesocket((SOCKET)pit->second.sock);
                    peers_.erase(pit);
                }
                if (players_.find(peerId) != players_.end()) {
                    players_.erase(peerId);
                    Broadcast("L|" + IntToAscii(peerId));
                }
                if (peers_.empty()) status_ = L"listening";
                LeaveCriticalSection(&cs_);
                continue;
            }
            EnterCriticalSection(&cs_);
            std::map<int, Peer>::iterator pit = peers_.find(peerId);
            if (pit == peers_.end()) {
                LeaveCriticalSection(&cs_);
                continue;
            }
            pit->second.inbox.append(buf, n);
            size_t pos;
            while ((pos = pit->second.inbox.find('\n')) != std::string::npos) {
                std::string line = pit->second.inbox.substr(0, pos);
                pit->second.inbox.erase(0, pos + 1);
                if (!line.empty() && line[line.size() - 1] == '\r') {
                    line.erase(line.size() - 1);
                }
                ProcessHostLine(peerId, line);
                if (peers_.find(peerId) == peers_.end()) break;
            }
            LeaveCriticalSection(&cs_);
        }
    }
}

void RaceNet::RunClient() {
    unsigned int sock = (unsigned int)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == kInvalidSocket) {
        status_ = L"error";
        running_ = false;
        return;
    }
    serverSock_ = sock;
    u_long nonBlock = 1;
    ioctlsocket((SOCKET)sock, FIONBIO, &nonBlock);

    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)port_);
    addr.sin_addr.s_addr = inet_addr(WideToAnsi(clientIp_).c_str());
    connect((SOCKET)sock, (sockaddr*)&addr, sizeof(addr));

    fd_set writeSet;
    FD_ZERO(&writeSet);
    FD_SET((SOCKET)sock, &writeSet);
    timeval tv;
    tv.tv_sec = 2;
    tv.tv_usec = 0;
    int ready = select((int)sock + 1, NULL, &writeSet, NULL, &tv);
    if (!running_) {
        closesocket((SOCKET)sock);
        serverSock_ = kInvalidSocket;
        return;
    }
    if (ready <= 0) {
        closesocket((SOCKET)sock);
        serverSock_ = kInvalidSocket;
        status_ = L"error";
        running_ = false;
        return;
    }
    int soError = 0;
    int optLen = sizeof(soError);
    getsockopt((SOCKET)sock, SOL_SOCKET, SO_ERROR, (char*)&soError, &optLen);
    if (soError != 0) {
        closesocket((SOCKET)sock);
        serverSock_ = kInvalidSocket;
        status_ = L"error";
        running_ = false;
        return;
    }
    u_long blocking = 0;
    ioctlsocket((SOCKET)sock, FIONBIO, &blocking);

    EnterCriticalSection(&cs_);
    SendTo(sock, "N|" + OneLine(name_));
    connected_ = true;
    status_ = L"connected";
    LeaveCriticalSection(&cs_);

    std::string inbox;
    while (running_) {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET((SOCKET)sock, &readSet);
        timeval t;
        t.tv_sec = 0;
        t.tv_usec = 100000;
        int n = select((int)sock + 1, &readSet, NULL, NULL, &t);
        if (!running_) break;
        if (n <= 0) continue;
        if (!FD_ISSET((SOCKET)sock, &readSet)) continue;
        char buf[1024];
        int got = recv((SOCKET)sock, buf, sizeof(buf), 0);
        if (got <= 0) {
            EnterCriticalSection(&cs_);
            status_ = L"closed";
            running_ = false;
            connected_ = false;
            LeaveCriticalSection(&cs_);
            break;
        }
        EnterCriticalSection(&cs_);
        inbox.append(buf, got);
        size_t pos;
        while ((pos = inbox.find('\n')) != std::string::npos) {
            std::string line = inbox.substr(0, pos);
            inbox.erase(0, pos + 1);
            if (!line.empty() && line[line.size() - 1] == '\r') {
                line.erase(line.size() - 1);
            }
            ProcessClientLine(line);
        }
        LeaveCriticalSection(&cs_);
    }
}

void RaceNet::Run() {
    if (host_) RunHost();
    else RunClient();
}

DWORD WINAPI RaceNet::ThreadProc(LPVOID param) {
    RaceNet* self = (RaceNet*)param;
    self->Run();
    return 0;
}

bool RaceNet::StartHost(int port, const WString& name, WString& error) {
    Stop();
    if (!OpenWinsock(error)) return false;
    host_ = true;
    port_ = port;
    name_ = CleanName(name);
    if (name_.empty()) name_ = L"房主";
    localId_ = 0;
    nextId_ = 1;
    winnerId_ = -1;
    hasWinner_ = false;
    started_ = false;
    text_.clear();
    connected_ = false;
    players_.clear();
    RacePlayer local;
    local.id = 0;
    local.name = name_;
    local.local = true;
    players_[0] = local;

    unsigned int sock = (unsigned int)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == kInvalidSocket) {
        error = L"socket";
        return false;
    }
    listenSock_ = sock;
    int reuse = 1;
    setsockopt((SOCKET)sock, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse));

    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)port_);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (bind((SOCKET)sock, (sockaddr*)&addr, sizeof(addr)) != 0) {
        closesocket((SOCKET)sock);
        listenSock_ = kInvalidSocket;
        error = L"bind";
        return false;
    }
    if (listen((SOCKET)sock, 8) != 0) {
        closesocket((SOCKET)sock);
        listenSock_ = kInvalidSocket;
        error = L"listen";
        return false;
    }

    localIp_ = LocalIPv4();
    status_ = L"listening";
    running_ = true;
    thread_ = CreateThread(NULL, 0, &RaceNet::ThreadProc, this, 0, NULL);
    if (!thread_) {
        running_ = false;
        CloseAll();
        error = L"thread";
        return false;
    }
    return true;
}

bool RaceNet::StartClient(const WString& ip, int port, const WString& name,
                          WString& error) {
    Stop();
    if (!OpenWinsock(error)) return false;
    host_ = false;
    port_ = port;
    name_ = CleanName(name);
    if (name_.empty()) name_ = L"玩家";
    clientIp_ = ip;
    localId_ = -1;
    winnerId_ = -1;
    hasWinner_ = false;
    started_ = false;
    text_.clear();
    players_.clear();
    status_ = L"connecting";
    running_ = true;
    thread_ = CreateThread(NULL, 0, &RaceNet::ThreadProc, this, 0, NULL);
    if (!thread_) {
        running_ = false;
        error = L"thread";
        return false;
    }
    return true;
}

void RaceNet::Stop() {
    if (thread_) {
        running_ = false;
        WaitForSingleObject(thread_, 3000);
        CloseHandle(thread_);
        thread_ = NULL;
    }
    EnterCriticalSection(&cs_);
    CloseAll();
    connected_ = false;
    started_ = false;
    hasWinner_ = false;
    localId_ = -1;
    status_ = L"closed";
    LeaveCriticalSection(&cs_);
    if (wsaReady_) {
        WSACleanup();
        wsaReady_ = false;
    }
}

bool RaceNet::Active() {
    EnterCriticalSection(&cs_);
    bool active = running_ && (host_ ? (listenSock_ != kInvalidSocket) : connected_);
    LeaveCriticalSection(&cs_);
    return active;
}

void RaceNet::Snapshot(RaceSnapshot& out) {
    EnterCriticalSection(&cs_);
    out.active = running_ && (host_ ? (listenSock_ != kInvalidSocket) : connected_);
    out.host = host_;
    out.connected = connected_;
    out.started = started_;
    out.hasWinner = hasWinner_;
    out.winnerId = winnerId_;
    out.status = status_;
    out.text = text_;
    out.localIp = localIp_;
    out.players.clear();
    for (std::map<int, RacePlayer>::const_iterator it = players_.begin();
         it != players_.end(); ++it) {
        RacePlayer p = it->second;
        p.local = (it->first == localId_);
        out.players.push_back(p);
    }
    LeaveCriticalSection(&cs_);
}

bool RaceNet::StartRace(const WString& text) {
    if (!host_) return false;
    WString clean = CleanRaceText(text);
    if (clean.empty() || clean.size() < 8) return false;
    EnterCriticalSection(&cs_);
    if (!running_) {
        LeaveCriticalSection(&cs_);
        return false;
    }
    started_ = true;
    hasWinner_ = false;
    winnerId_ = -1;
    text_ = clean;
    for (std::map<int, RacePlayer>::iterator it = players_.begin();
         it != players_.end(); ++it) {
        it->second.progress = 0;
        it->second.errors = 0;
        it->second.wpm = 0;
        it->second.finished = false;
        it->second.finishMs = 0;
    }
    Broadcast("S|" + OneLine(clean));
    LeaveCriticalSection(&cs_);
    return true;
}

void RaceNet::SendProgress(int index, int errors, int wpm, bool finished,
                           DWORD elapsed) {
    EnterCriticalSection(&cs_);
    if (!running_ || !started_ || localId_ < 0) {
        LeaveCriticalSection(&cs_);
        return;
    }
    std::map<int, RacePlayer>::iterator it = players_.find(localId_);
    if (it == players_.end()) {
        LeaveCriticalSection(&cs_);
        return;
    }
    RacePlayer& p = it->second;
    p.progress = index;
    p.errors = errors;
    p.wpm = wpm;
    if (finished) {
        p.finished = true;
        p.finishMs = elapsed;
    }
    if (host_) {
        Broadcast(ProgressLine(localId_, p));
        MaybeWin(localId_);
    } else if (serverSock_ != kInvalidSocket) {
        SendTo(serverSock_, "P|" + IntToAscii(index) + "|" +
               IntToAscii(errors) + "|" + IntToAscii(wpm) + "|" +
               (finished ? "1" : "0") + "|" + IntToAscii((int)elapsed));
    }
    LeaveCriticalSection(&cs_);
}

WString RaceNet::LocalIPv4() {
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return L"127.0.0.1";
    char host[256];
    memset(host, 0, sizeof(host));
    WString result = L"127.0.0.1";
    if (gethostname(host, sizeof(host) - 1) == 0) {
        struct hostent* he = gethostbyname(host);
        if (he && he->h_addr_list && he->h_addr_list[0]) {
            struct in_addr addr;
            memcpy(&addr, he->h_addr_list[0], sizeof(addr));
            char* ip = inet_ntoa(addr);
            if (ip) result = AnsiToWide(std::string(ip));
        }
    }
    WSACleanup();
    return result;
}
