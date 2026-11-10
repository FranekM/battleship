#pragma once

#include "game/Board.h"

// Throws std::runtime_error naming the first ship that doesn't fit the board or
// overlaps another, e.g. "ship carrier1 ends beyond board".
// Not used by the game yet: ships are placed at random by placeFleet (game/Fleet.h),
// which only produces valid boards. Kept for manual placement.
void validateBoard(const Board &board);
