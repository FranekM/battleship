#pragma once

#include <string>
#include <variant>
#include <vector>

#include "game/Match.h"
#include "game/Ship.h"
#include "game/Types.h"

// The messages host and guest exchange, one JSON object per WebSocket text frame,
// e.g. {"type":"fire","cell":{"x":3,"y":4}}.
//
//   guest -> host:  hello, fire, bye
//   host -> guest:  welcome, shot, error, bye
//
// The host runs the match: it places both fleets, checks every shot and sends back
// only results. A guest never learns where the host's ships are until they sink.
// Whose turn it is and who won follow from the shot messages: the turn passes after
// every shot, and a shot with gameOver set ends the game in the shooter's favour.
namespace protocol {

inline constexpr int kVersion = 1;

struct Hello {              // first message from the guest
    int version = kVersion;
    std::string name;
};

struct Welcome {            // the host's reply: everything the guest needs to start
    int version = kVersion;
    std::string opponentName;
    int rows = 0;
    int cols = 0;
    std::vector<int> fleet;         // ship lengths, for the guest's tracking grid
    std::vector<Ship> yourShips;    // the guest's own fleet, placed by the host
    bool yourTurn = false;
};

struct Fire {               // the guest fires at the host's board
    Cell cell;
};

struct Shot {               // a shot was resolved, by either player
    bool byYou = false;     // true: the guest's shot at the host; false: the host's at the guest
    ShotOutcome outcome;
};

struct Error {              // the host refused something (e.g. a shot out of turn)
    std::string message;
};

struct Bye {                // a player is leaving
    std::string reason;
};

using Message = std::variant<Hello, Welcome, Fire, Shot, Error, Bye>;

std::string encode(const Message &message);

// Throws std::invalid_argument for anything that isn't a well-formed message.
Message decode(const std::string &text);

}  // namespace protocol
