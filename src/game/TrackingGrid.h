#pragma once

#include <vector>

#include "game/Match.h"
#include "game/Types.h"

// What one player knows about the opponent's board: only the results of their own
// shots, never the hidden ships. The UI draws the opponent's board from this, and
// AI strategies decide from it, so neither can see more than a human player could.
class TrackingGrid {
public:
    enum class Mark { Unknown, Miss, Hit, Sunk };

    // shipLengths: the opponent's fleet, e.g. {5, 4, 3, 2, 2}.
    TrackingGrid(int rows, int cols, std::vector<int> shipLengths);

    int rows() const { return rows_; }
    int cols() const { return cols_; }
    bool contains(Cell cell) const;

    Mark at(Cell cell) const;
    bool tried(Cell cell) const { return at(cell) != Mark::Unknown; }

    // Lengths of the opponent's ships not sunk yet.
    const std::vector<int> &remainingShips() const { return remaining_; }

    void record(const ShotOutcome &outcome);

private:
    Mark &markAt(Cell cell);

    int rows_;
    int cols_;
    std::vector<Mark> marks_;   // row-major, rows_ * cols_
    std::vector<int> remaining_;
};
