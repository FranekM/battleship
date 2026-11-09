#pragma once

#include "game/Types.h"

// Where everything goes on the terminal (1-based column, row).
namespace layout {

inline constexpr int kBoardRows = 10;
inline constexpr int kBoardCols = 10;
inline constexpr int kCellWidth = 2;    // each board cell is two characters wide

// Left edge (row-letter column) of each board, indexed by Layer.
inline constexpr int kBoardX[] = {5, 32, 59};

// Top edge of each player's row of boards.
inline constexpr int kOpponentBoardsY = 5;
inline constexpr int kPlayerBoardsY = 25;

inline constexpr int kStatusRow = 44;   // HIT / MISSED / input errors
inline constexpr int kPromptRow = 45;   // "cmd: " and the other prompts
inline constexpr int kHelpRow = 47;     // first line of the command list

inline int boardX(Layer layer) {
    return kBoardX[static_cast<int>(layer)];
}

}  // namespace layout
