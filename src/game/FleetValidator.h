#pragma once

#include "game/Board.h"
#include "game/Player.h"

// Each throws std::runtime_error naming the first ship that doesn't fit its board,
// e.g. "ship carrier ends beyond board".
void validateBoard(const Board &board);
void validatePlayer(const Player &player);
