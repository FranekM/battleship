#pragma once

#include <atomic>
#include <chrono>
#include <deque>
#include <memory>
#include <optional>
#include <string>

#include "app/Session.h"
#include "game/Board.h"
#include "game/TrackingGrid.h"
#include "net/EventQueue.h"
#include "net/Protocol.h"

namespace ix {
class WebSocket;
}

// Joins a friend's game hosted by a HostSession. The host runs the match; this side
// only sends shots and mirrors the results: your own board (sent by the host in the
// welcome) and your knowledge of the host's board.
//
// Nothing from the host is trusted blindly. The welcome must describe a valid game,
// and every shot must fit the rules; shots at your own board are checked against it,
// so the host can't lie about them. A host that breaks the rules ends the game.
//
// Threads: the WebSocket callback only queues what arrives (inbound_); everything
// else runs on the game thread.
class RemoteSession : public Session {
public:
    RemoteSession(std::string url, std::string myName);
    ~RemoteSession() override;

    // Connects and waits for the host's welcome. Throws std::runtime_error if the
    // connection fails, the host refuses, or nothing arrives within `timeout`.
    // Call it once, before anything else.
    void connect(std::chrono::milliseconds timeout);

    std::string opponentName() const override { return opponentName_; }
    const Board &myBoard() const override { return *myBoard_; }
    const TrackingGrid &opponentGrid() const override { return *opponentGrid_; }

    bool myTurn() const override { return !over() && myTurn_ && !awaitingResult_; }
    bool over() const override { return won_.has_value() || opponentLeft_ || aborted_; }
    std::optional<bool> iWon() const override { return won_; }
    const Board *revealedOpponentBoard() const override { return nullptr; }   // never sent

    void fire(Cell cell) override;
    std::optional<SessionEvent> pollEvent() override;
    SessionEvent waitForEvent() override;
    std::optional<SessionEvent> waitForEventFor(std::chrono::milliseconds timeout) override;

private:
    // What the network thread hands to the game thread.
    struct Inbound {
        enum class Kind { Opened, Message, Closed };
        Kind kind;
        std::string text;   // Message: the raw JSON; Closed: the reason
    };

    void handle(const Inbound &inbound);
    void handleShot(const protocol::Shot &shot);
    void handleMyShot(const ShotOutcome &outcome);
    void handleHostShot(const ShotOutcome &outcome);
    void hostBrokeRules(const std::string &reason);    // ends the game
    void checkOverflow();
    void send(const protocol::Message &message);

    std::string url_;
    std::string myName_;
    std::string opponentName_;
    std::optional<Board> myBoard_;               // set by connect()
    std::optional<TrackingGrid> opponentGrid_;   // set by connect()
    bool myTurn_ = false;
    bool awaitingResult_ = false;   // a shot of ours is on its way to the host
    Cell lastShot_;                 // the cell of that shot
    bool opponentLeft_ = false;
    bool aborted_ = false;          // the host broke the rules
    std::optional<bool> won_;

    std::unique_ptr<ix::WebSocket> socket_;
    std::atomic<bool> overflowed_{false};   // the host sent more than the queue holds
    EventQueue<Inbound> inbound_;
    std::deque<SessionEvent> events_;
};
