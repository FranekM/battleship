#pragma once

#include <vector>

#include "game/Ship.h"
#include "game/Types.h"

// One rows x cols grid (AIR, SEA or UNDER) with its ships and the shots fired at it.
class Board {
public:
    struct Shot {
        Cell cell;
        ShotResult result;
    };

    Board(int rows, int cols, std::vector<Ship> ships);

    int rows() const { return rows_; }
    int cols() const { return cols_; }
    const std::vector<Ship> &ships() const { return ships_; }
    const std::vector<Shot> &shots() const { return shots_; }

    bool contains(Cell cell) const;

    // Records the shot and reports whether it hit a ship.
    ShotResult fire(Cell cell);

private:
    int rows_;
    int cols_;
    std::vector<Ship> ships_;
    std::vector<Shot> shots_;
};
