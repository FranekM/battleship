#pragma once

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include <ixwebsocket/IXWebSocket.h>
#include <ixwebsocket/IXWebSocketServer.h>

#include "app/Session.h"
#include "net/EventQueue.h"
#include "net/HostSession.h"
#include "net/RemoteSession.h"

// Helpers for the network tests: real host and guest sessions on localhost, and raw
// IXWebSocket clients and servers that play hostile peers.
namespace test {

int randomPort();

// A HostSession on 127.0.0.1 and a free random port (returned in `port`).
std::unique_ptr<HostSession> startHost(unsigned seed, int &port,
                                       std::chrono::milliseconds helloTimeout = std::chrono::seconds(10));

// ws://127.0.0.1:<port>/<code>
std::string urlFor(int port, const std::string &code);

// Joins a waiting host with a RemoteSession; returns it once welcomed.
std::unique_ptr<RemoteSession> joinHost(HostSession &host, int port, const std::string &name = "GUEST");

struct Pair {
    int port = 0;
    std::unique_ptr<HostSession> host;
    std::unique_ptr<RemoteSession> guest;
};

// A host and a guest that has joined it.
Pair connectPair(unsigned seed);

// Drains ready events and returns how many were GameOver.
int drainGameOvers(Session &session);

// A bare WebSocket client: sends whatever it's told and records what comes back.
class RawClient {
public:
    explicit RawClient(const std::string &url, const ix::WebSocketHttpHeaders &headers = {});
    ~RawClient();

    bool waitOpen();
    bool waitClosed();
    void send(const std::string &text);

    // The next message from the host, or "" if none arrives in time.
    std::string next();

private:
    ix::WebSocket socket_;
    std::atomic<bool> opened_{false};
    std::atomic<bool> closed_{false};
    EventQueue<std::string> received_;
};

// A fake host: answers a guest's hello with scripted messages, then can send more.
class FakeHost {
public:
    explicit FakeHost(std::vector<std::string> replies);
    ~FakeHost();

    std::string url() const;
    void send(const std::string &text);

private:
    std::vector<std::string> replies_;
    int port_ = 0;
    std::unique_ptr<ix::WebSocketServer> server_;
    std::atomic<ix::WebSocket *> socket_{nullptr};
};

// A valid welcome for a 10x10 game: the guest has a boat at A1-A2 and a sub at C1-C3,
// and it's the host's turn.
extern const std::string kWelcome;

// A shot message from the host at the guest's board.
std::string hostShot(int x, int y, bool hit, bool gameOver = false);

}  // namespace test
