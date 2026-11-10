#pragma once

// A board cell. x is the column and y is the row, both 1-based.
struct Cell {
    int x = 0;
    int y = 0;

    bool operator==(const Cell &other) const { return x == other.x && y == other.y; }
    bool operator!=(const Cell &other) const { return !(*this == other); }
};

// Horizontal ships extend right along x, vertical ships extend down along y.
enum class Direction { Horizontal, Vertical };

enum class ShotResult { Miss, Hit };
