#include "game/Match.h"

#include <stdexcept>
#include <utility>

Match::Match(Player seat0, Player seat1, int firstSeat)
    : seat0_(std::move(seat0)), seat1_(std::move(seat1)), turn_(firstSeat) {
    if (firstSeat != 0 && firstSeat != 1)
        throw std::invalid_argument("first seat must be 0 or 1");
}

ShotOutcome Match::fire(int shooter, Cell cell) {
    if (over())
        throw std::invalid_argument("the game is over");
    if (shooter != turn_)
        throw std::invalid_argument("not your turn");

    Board &target = mutablePlayer(other(shooter)).board();
    if (!target.contains(cell))
        throw std::invalid_argument("cell is off the board");
    if (target.alreadyShot(cell))
        throw std::invalid_argument("cell already fired at");

    ShotOutcome outcome;
    outcome.cell = cell;
    outcome.result = target.fire(cell);

    if (const Ship *ship = target.shipAt(cell); ship && target.isSunk(*ship))
        outcome.sunk = *ship;

    if (target.allSunk()) {
        outcome.gameOver = true;
        winner_ = shooter;
    } else {
        turn_ = other(shooter);
    }
    return outcome;
}
