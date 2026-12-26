/* Keyzen 打字课 — 局域网联机比赛 */
#ifndef KEYZEN_RACE_H
#define KEYZEN_RACE_H

#include "core.h"

struct RacePlayer {
    int id;
    WString name;
    int progress;
    int errors;
    int wpm;
    bool finished;
    DWORD finishMs;
    bool local;
    RacePlayer() : id(-1), progress(0), errors(0), wpm(0),
                   finished(false), finishMs(0), local(false) {}
};

struct RaceSnapshot {
    bool active;
    bool host;
    bool connected;
    bool started;
    bool hasWinner;
    int winnerId;
    WString status;
    WString text;
    WString localIp;
    std::vector<RacePlayer> players;
    RaceSnapshot() : active(false), host(false), connected(false),
                     started(false), hasWinner(false), winnerId(-1) {}
};

class RaceNet {
public:
    RaceNet();
    ~RaceNet();

    bool StartHost(int port, const WString& name, WString& error);
    bool StartClient(const WString& ip, int port, const WString& name,
                     WString& error);
    void Stop();
    bool Active();

    void Snapshot(RaceSnapshot& out);
    bool StartRace(const WString& text);
    void SendProgress(int index, int errors, int wpm, bool finished,
                      DWORD elapsed);

    static WString LocalIPv4();

private:
    struct Peer {
        unsigned int sock;
        int id;
        std::string inbox;
        Peer() : sock(0), id(-1) {}
    };

    bool OpenWinsock(WString& error);
    void CloseAll();
    void Broadcast(const std::string& line);
    void SendTo(unsigned int sock, const std::string& line);
    void ProcessHostLine(int peerId, const std::string& line);
    void ProcessClientLine(const std::string& line);
    void RunHost();
    void RunClient();
    void Run();
    static DWORD WINAPI ThreadProc(LPVOID param);

    void HandleJoins(int id, const WString& name);
    void UpdatePlayer(int id, int progress, int errors, int wpm,
                      bool finished, DWORD elapsed);
    void MaybeWin(int id);
    std::string PlayerLine(const RacePlayer& p) const;
    std::string ProgressLine(int id, const RacePlayer& p) const;

    CRITICAL_SECTION cs_;
    HANDLE thread_;
    unsigned int listenSock_;
    unsigned int serverSock_;
    volatile bool running_;
    bool host_;
    bool connected_;
    bool started_;
    bool hasWinner_;
    bool wsaReady_;
    int port_;
    int localId_;
    int nextId_;
    int winnerId_;
    WString name_;
    WString status_;
    WString text_;
    WString localIp_;
    WString clientIp_;
    std::map<int, Peer> peers_;
    std::map<int, RacePlayer> players_;
};

#endif
