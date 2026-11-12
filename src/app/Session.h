#pragma once

#include <chrono>
#include <optional>
#include <string>

#include "game/Board.h"
#include "game/Match.h"
#include "game/TrackingGrid.h"

// Something that happened in the match, reported to the UI.
struct SessionEvent {
    enum class Kind {
        ShotResolved,   // a shot landed: yours (byMe) or the opponent's
        GameOver,       // the match ended; see Session::iWon()
        OpponentLeft,   // the opponent quit or the connection dropped; the match is over
        Error,          // something went wrong; message says what
    };

    Kind kind = Kind::Error;
    bool byMe = false;          // ShotResolved
    ShotOutcome outcome;        // ShotResolved
    std::string message;        // Error
};

// A match as seen from your seat. The UI talks only to this, so it doesn't know
// whether the opponent is an AI in this process or (later) a friend over the network.
//
// Flow: on your turn, call fire(). Results arrive as events: drain them with
// pollEvent(), and while it's the opponent's turn, block on waitForEvent().
class Session {
public:
    virtual ~Session() = default;

    virtual std::string opponentName() const = 0;
    virtual const Board &myBoard() const = 0;               // your ships and the opponent's shots
    virtual const TrackingGrid &opponentGrid() const = 0;   // what you know of the opponent's board

    virtual bool myTurn() const = 0;    // false while a shot of yours is still being resolved
    virtual bool over() const = 0;
    virtual std::optional<bool> iWon() const = 0;   // set when the match ended with a winner

    // The opponent's real board, if this session can show it after the game ends; else nullptr.
    virtual const Board *revealedOpponentBoard() const = 0;

    // Fires at the opponent's board. Only valid on your turn, at an untried cell
    // inside the grid; otherwise throws std::invalid_argument.
    virtual void fire(Cell cell) = 0;

    // The next event if one is ready, without waiting.
    virtual std::optional<SessionEvent> pollEvent() = 0;

    // Waits for the next event. Call it only while it isn't your turn and the
    // match isn't over, or when pollEvent() has something.
    virtual SessionEvent waitForEvent() = 0;

    // Like waitForEvent, but gives up after `timeout`. Returns nullopt on timeout,
    // or straight away when nothing can arrive (the match is over and no events
    // are queued). Safe to call at any time.
    virtual std::optional<SessionEvent> waitForEventFor(std::chrono::milliseconds timeout) = 0;
};
