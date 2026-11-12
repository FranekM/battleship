#pragma once

#include <string>

#include "game/Board.h"
#include "game/TrackingGrid.h"

// Plain-text views of the boards, for a language model to read (no colours, no
// escape codes). Rows are labelled A, B, ...; columns 1, 2, ...; each cell is one
// character so the grid stays readable at any width.
namespace text_view {

// What you know of the opponent's board:  . unknown  o miss  X hit  # sunk
std::string trackingGrid(const TrackingGrid &grid);

// Your own board:  S ship  X hit ship  # sunk ship  o opponent's miss  . water
std::string ownBoard(const Board &board);

// "C4"
std::string cellName(Cell cell);

}  // namespace text_view
