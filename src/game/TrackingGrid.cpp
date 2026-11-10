#include "game/TrackingGrid.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

TrackingGrid::TrackingGrid(int rows, int cols, std::vector<int> shipLengths)
    : rows_(rows), cols_(cols),
      marks_(static_cast<size_t>(rows * cols), Mark::Unknown),
      remaining_(std::move(shipLengths)) {}

bool TrackingGrid::contains(Cell cell) const {
    return cell.x >= 1 && cell.x <= cols_ && cell.y >= 1 && cell.y <= rows_;
}

TrackingGrid::Mark TrackingGrid::at(Cell cell) const {
    if (!contains(cell))
        throw std::out_of_range("cell is off the tracking grid");
    return marks_[static_cast<size_t>((cell.y - 1) * cols_ + (cell.x - 1))];
}

TrackingGrid::Mark &TrackingGrid::markAt(Cell cell) {
    if (!contains(cell))
        throw std::out_of_range("cell is off the tracking grid");
    return marks_[static_cast<size_t>((cell.y - 1) * cols_ + (cell.x - 1))];
}

void TrackingGrid::record(const ShotOutcome &outcome) {
    markAt(outcome.cell) = outcome.result == ShotResult::Hit ? Mark::Hit : Mark::Miss;

    if (outcome.sunk) {
        for (Cell cell : outcome.sunk->cells())
            markAt(cell) = Mark::Sunk;

        auto it = std::find(remaining_.begin(), remaining_.end(), outcome.sunk->size);
        if (it != remaining_.end())
            remaining_.erase(it);
    }
}
