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
