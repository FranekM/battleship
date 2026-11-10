#pragma once

#include <optional>

#include "game/Player.h"
#include "game/Ship.h"
#include "game/Types.h"

// The result of one shot, as both players may learn it.
struct ShotOutcome {
    Cell cell;
    ShotResult result = ShotResult::Miss;
    std::optional<Ship> sunk;   // the ship this shot sank, if any (sunk ships are revealed)
    bool gameOver = false;      // this shot sank the last ship
};

// A game between two seats (0 and 1). Each seat fires at the other seat's board,
// and the turn passes after every shot.
class Match {
public:
    Match(Player seat0, Player seat1, int firstSeat = 0);

    static int other(int seat) { return 1 - seat; }

    const Player &player(int seat) const { return seat == 0 ? seat0_ : seat1_; }
    int turn() const { return turn_; }
    bool over() const { return winner_.has_value(); }
    std::optional<int> winner() const { return winner_; }

    // Fires at the other seat's board. Throws std::invalid_argument if the game is
    // over, it isn't the shooter's turn, the cell is off the board or already fired at.
    ShotOutcome fire(int shooter, Cell cell);

private:
    Player &mutablePlayer(int seat) { return seat == 0 ? seat0_ : seat1_; }

    Player seat0_;
    Player seat1_;
    int turn_;
    std::optional<int> winner_;
};
