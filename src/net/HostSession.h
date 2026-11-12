#pragma once

#include <atomic>
#include <chrono>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <string>

#include "app/Options.h"
#include "app/Session.h"
#include "game/Match.h"
#include "game/TrackingGrid.h"
#include "net/EventQueue.h"
#include "net/Protocol.h"

namespace ix {
class WebSocket;
class WebSocketServer;
}

// Hosts a match for a friend who joins over WebSocket (see RemoteSession).
// This side runs the Match: it places both fleets, decides who goes first, checks
// every shot, and sends the guest only shot results and the guest's own fleet.
//
// Who may join: only connections to /<join code> (printed for the host to share)
// that don't come from a web page. They are candidates until one sends a valid
// hello, which takes the seat; the others, and candidates silent for longer than
// the hello timeout, are refused and closed.
//
// Threads: WebSocket callbacks only keep the connection list and queue what arrives
// (inbound_); the Match and the rest of the state are used on the game thread only.
// The game thread holds connectionsMutex_ while calling a socket, which keeps the
// socket alive: its Close callback must take the same lock before IXWebSocket
// destroys it. Callbacks never call sockets while holding the lock.
class HostSession : public Session {
public:
    // Places both fleets, picks a join code and starts listening on
    // options.bindAddress:options.port. Throws std::runtime_error if the fleet doesn't
    // fit or the port can't be opened.
    HostSession(const GameOptions &options, std::string myName,
                std::chrono::milliseconds helloTimeout = std::chrono::seconds(10));
    ~HostSession() override;

    // The secret part of the join address: ws://<host>:<port>/<joinCode>.
    const std::string &joinCode() const { return joinCode_; }

    // Waits until a guest has said hello, then sends them the welcome.
    // Returns false if `timeout` passes first (no timeout: wait for ever).
    bool waitForOpponent(std::optional<std::chrono::milliseconds> timeout = std::nullopt);

    std::string opponentName() const override { return guestName_; }
    const Board &myBoard() const override { return match_.player(kHost).board(); }
    const TrackingGrid &opponentGrid() const override { return hostView_; }

    bool myTurn() const override { return !over() && match_.turn() == kHost; }
    bool over() const override { return match_.over() || opponentLeft_; }
    std::optional<bool> iWon() const override;
    const Board *revealedOpponentBoard() const override;

    void fire(Cell cell) override;
    std::optional<SessionEvent> pollEvent() override;
    SessionEvent waitForEvent() override;
    std::optional<SessionEvent> waitForEventFor(std::chrono::milliseconds timeout) override;

private:
    static constexpr int kHost = 0;
    static constexpr int kGuest = 1;
    static constexpr std::size_t kMaxCandidates = 4;
    static constexpr int kMaxInvalidMessages = 5;

    // What the network threads hand to the game thread.
    struct Inbound {
        enum class Kind { Message, Left };
        Kind kind;
        std::string connectionId;
        std::string text;   // Message: the raw JSON
    };

    // An accepted connection (right join code, not from a web page).
    struct Connection {
        ix::WebSocket *socket;
        std::chrono::steady_clock::time_point openedAt;
        bool closing = false;
    };

    void onOpen(const std::string &id, ix::WebSocket &socket, const std::string &uri,
                const std::string &origin);
    void handle(const Inbound &inbound);
    void guestFired(Cell cell);
    void invalidFromGuest(const std::string &reason);
    void pushShot(bool byMe, const ShotOutcome &outcome);

    // Socket calls from the game thread.
    void send(const protocol::Message &message);                    // to the guest
    void sendTo(const std::string &id, const protocol::Message &message);
    void refuse(const std::string &id, const std::string &reason);  // error, then close
    void refuseSilentCandidates();
    void refuseOtherCandidates();

    std::mt19937 rng_;          // declared before match_: it is used to place the fleets
    Match match_;
    TrackingGrid hostView_;     // what the host knows about the guest's board
    std::string myName_;
    std::string guestName_;
    FleetSpec fleet_;
    std::string joinCode_;
    std::chrono::milliseconds helloTimeout_;
    std::atomic<bool> started_{false};  // the guest has been welcomed (read by network threads)
    bool opponentLeft_ = false;
    int invalidMessages_ = 0;

    std::unique_ptr<ix::WebSocketServer> server_;
    std::mutex connectionsMutex_;   // guards connections_ and guestId_
    std::map<std::string, Connection> connections_;
    std::string guestId_;           // the connection holding the seat; empty until hello

    EventQueue<Inbound> inbound_;
    std::deque<SessionEvent> events_;
};
