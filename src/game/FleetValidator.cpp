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
    const auto &ships = board.ships();
    for (size_t i = 0; i < ships.size(); ++i) {
        validateShip(ships[i], board);
        for (size_t j = 0; j < i; ++j) {
            if (ships[i].overlaps(ships[j]))
                throw std::runtime_error("ship " + ships[i].name + " overlaps ship " + ships[j].name);
        }
    }
}
