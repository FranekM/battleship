#pragma once

// Where everything goes on the terminal (1-based column, row), worked out from the board size.

inline constexpr int kCellWidth = 2;    // each board cell is two characters wide

// Column numbers fit on one line up to 10 columns. Past that, two-digit numbers
// would run together, so each is written vertically: tens digit above ones digit.
inline int columnNumberLines(int cols) {
    return cols > 10 ? 2 : 1;
}

struct ScreenPos {
    int x = 0;
    int y = 0;
};

struct Layout {
    // Top-left corner of each board: its row-letter column and its frame's top row.
    ScreenPos opponent;
    ScreenPos player;

    int statusRow;      // HIT / MISSED / input errors
    int promptRow;      // "cmd: " and the other prompts
    int helpRow;        // first line of the command list

    // Opponent on the left, player on the right, text rows below.
    static Layout forBoard(int rows, int cols) {
        // Row letter, a space, then the frame around cols cells.
        int boardWidth = 2 + cols * kCellWidth + 2;
        // Frame top, rows, frame bottom, column numbers.
        int boardHeight = rows + 2 + columnNumberLines(cols);
        constexpr int kGap = 4;

        Layout layout{};
        layout.opponent = {2, 2};
        layout.player = {layout.opponent.x + boardWidth + kGap, layout.opponent.y};
        layout.statusRow = layout.opponent.y + boardHeight + 1;
        layout.promptRow = layout.statusRow + 1;
        layout.helpRow = layout.promptRow + 2;
        return layout;
    }
};
