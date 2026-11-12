#pragma once

#include <stdexcept>

#include "game/Board.h"
#include "game/Match.h"
#include "game/TrackingGrid.h"

// Helpers shared by tests of several modules. Header-only: every test executable
// can use them without linking anything extra.
namespace test {

// The first cell of the grid not fired at yet, row by row.
inline Cell firstUntried(const TrackingGrid &grid) {
    for (int y = 1; y <= grid.rows(); ++y)
        for (int x = 1; x <= grid.cols(); ++x)
            if (!grid.tried({x, y}))
                return {x, y};
    throw std::logic_error("grid is full");
}

// Fires at the board and returns the outcome a Match would report for that shot,
// for tests that need outcomes without setting up a whole Match.
inline ShotOutcome outcomeOfShot(Board &target, Cell cell) {
    ShotOutcome outcome;
    outcome.cell = cell;
    outcome.result = target.fire(cell);
    if (const Ship *ship = target.shipAt(cell); ship && target.isSunk(*ship))
        outcome.sunk = *ship;
    outcome.gameOver = target.allSunk();
    return outcome;
}

}  // namespace test
