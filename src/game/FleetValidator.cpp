#include "game/FleetValidator.h"

#include <stdexcept>
#include <string>

namespace {

void validateShip(const Ship &ship, const Board &board) {
    auto fail = [&ship](const std::string &problem) {
        throw std::runtime_error("ship " + ship.name + " " + problem);
    };

    if (ship.size < 1)
        fail("has invalid size");
    if (ship.size > board.cols() || ship.size > board.rows())
        fail("too large");
    if (!board.contains(ship.origin))
        fail("starts beyond board");
    if (!board.contains(ship.lastCell()))
        fail("ends beyond board");
}

}  // namespace

void validateBoard(const Board &board) {
    for (const Ship &ship : board.ships())
        validateShip(ship, board);
}

void validatePlayer(const Player &player) {
    for (const auto &[layer, board] : player.boards())
        validateBoard(board);
}
