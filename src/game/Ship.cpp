#include "game/Ship.h"

Cell Ship::lastCell() const {
    if (direction == Direction::Horizontal)
        return {origin.x + size - 1, origin.y};
    return {origin.x, origin.y + size - 1};
}

bool Ship::occupies(Cell cell) const {
    Cell last = lastCell();
    return cell.x >= origin.x && cell.x <= last.x
        && cell.y >= origin.y && cell.y <= last.y;
}

// Ships are one-cell-wide rectangles, so they overlap when the rectangles intersect.
bool Ship::overlaps(const Ship &other) const {
    Cell last = lastCell();
    Cell otherLast = other.lastCell();
    return origin.x <= otherLast.x && other.origin.x <= last.x
        && origin.y <= otherLast.y && other.origin.y <= last.y;
}
