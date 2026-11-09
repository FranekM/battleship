#include "game/Board.h"

#include <algorithm>
#include <utility>

Board::Board(int rows, int cols, std::vector<Ship> ships)
    : rows_(rows), cols_(cols), ships_(std::move(ships)) {}

bool Board::contains(Cell cell) const {
    return cell.x >= 1 && cell.x <= cols_
        && cell.y >= 1 && cell.y <= rows_;
}

ShotResult Board::fire(Cell cell) {
    bool hit = std::any_of(ships_.begin(), ships_.end(),
                           [cell](const Ship &ship) { return ship.occupies(cell); });
    ShotResult result = hit ? ShotResult::Hit : ShotResult::Miss;
    shots_.push_back({cell, result});
    return result;
}
