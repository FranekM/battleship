#pragma once

#include <string>
#include <vector>

#include "game/Types.h"

struct Ship {
    std::string name;
    Cell origin;                // first (top-left) cell
    int size = 1;               // length in cells
    Direction direction = Direction::Horizontal;

    Cell lastCell() const;
    std::vector<Cell> cells() const;    // origin first
    bool occupies(Cell cell) const;
    bool overlaps(const Ship &other) const;
};
