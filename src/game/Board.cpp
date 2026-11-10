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
    ShotResult result = shipAt(cell) ? ShotResult::Hit : ShotResult::Miss;
    shots_.push_back({cell, result});
    return result;
}

bool Board::alreadyShot(Cell cell) const {
    return std::any_of(shots_.begin(), shots_.end(),
                       [cell](const Shot &shot) { return shot.cell == cell; });
}

const Ship *Board::shipAt(Cell cell) const {
    auto it = std::find_if(ships_.begin(), ships_.end(),
                           [cell](const Ship &ship) { return ship.occupies(cell); });
    return it == ships_.end() ? nullptr : &*it;
}

bool Board::isSunk(const Ship &ship) const {
    std::vector<Cell> cells = ship.cells();
    return std::all_of(cells.begin(), cells.end(),
                       [this](Cell cell) { return alreadyShot(cell); });
}

bool Board::allSunk() const {
    return std::all_of(ships_.begin(), ships_.end(),
                       [this](const Ship &ship) { return isSunk(ship); });
}
