#include "game/Board.h"

#include <algorithm>
#include <utility>

Board::Board(int rows, int cols) : rows_(rows), cols_(cols) {}

Board::Board(int rows, int cols, std::vector<Ship> ships)
    : rows_(rows), cols_(cols), ships_(std::move(ships)) {}

bool Board::contains(Cell cell) const {
    return cell.x >= 1 && cell.x <= cols_
        && cell.y >= 1 && cell.y <= rows_;
}

bool Board::canPlace(const Ship &ship) const {
    if (!contains(ship.origin) || !contains(ship.lastCell()))
        return false;
    return std::none_of(ships_.begin(), ships_.end(),
                        [&ship](const Ship &other) { return ship.overlaps(other); });
}

void Board::addShip(Ship ship) {
    ships_.push_back(std::move(ship));
}

ShotResult Board::fire(Cell cell) {
    bool hit = std::any_of(ships_.begin(), ships_.end(),
                           [cell](const Ship &ship) { return ship.occupies(cell); });
    ShotResult result = hit ? ShotResult::Hit : ShotResult::Miss;
    shots_.push_back({cell, result});
    return result;
}
