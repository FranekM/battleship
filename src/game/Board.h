#pragma once

#include <vector>

#include "game/Ship.h"
#include "game/Types.h"

// A rows x cols grid with its ships and the shots fired at it.
class Board {
public:
    struct Shot {
        Cell cell;
        ShotResult result;
    };

    Board(int rows, int cols);
    Board(int rows, int cols, std::vector<Ship> ships);

    int rows() const { return rows_; }
    int cols() const { return cols_; }
    const std::vector<Ship> &ships() const { return ships_; }
    const std::vector<Shot> &shots() const { return shots_; }

    bool contains(Cell cell) const;

    // True if the ship lies entirely on the board and overlaps no ship already on it.
    bool canPlace(const Ship &ship) const;

    // Adds the ship without checking; use canPlace first.
    void addShip(Ship ship);

    // Records the shot and reports whether it hit a ship. Doesn't reject repeats;
    // Match does that.
    ShotResult fire(Cell cell);

    bool alreadyShot(Cell cell) const;
    const Ship *shipAt(Cell cell) const;        // nullptr for open water
    bool isSunk(const Ship &ship) const;        // every cell of the ship has been hit
    bool allSunk() const;                       // true for a board with no ships

private:
    int rows_;
    int cols_;
    std::vector<Ship> ships_;
    std::vector<Shot> shots_;
};
