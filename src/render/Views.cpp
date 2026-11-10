#include "render/Views.h"

namespace {

// Screen position of the left character of a board cell.
ScreenPos cellToScreen(ScreenPos boardOrigin, Cell cell) {
    return {boardOrigin.x + cell.x * kCellWidth + 1, boardOrigin.y + cell.y};
}

}  // namespace

void drawShip(Screen &screen, const Ship &ship, ScreenPos boardOrigin) {
    ScreenPos pos = cellToScreen(boardOrigin, ship.origin);
    bool horizontal = ship.direction == Direction::Horizontal;
    int width = horizontal ? ship.size * kCellWidth : kCellWidth;
    int height = horizontal ? 1 : ship.size;

    screen.setColor(Color::Green);
    screen.fillRect(pos.x, pos.y, width, height, glyph::Block);
    screen.setColor(Color::White);
}

void drawBoard(Screen &screen, const Board &board, const std::string &title,
               ScreenPos origin, bool showShips) {
    for (int row = 1; row <= board.rows(); ++row)
        screen.drawText(origin.x, origin.y + row, std::string(1, static_cast<char>('A' + row - 1)));

    int numbersRow = origin.y + board.rows() + 2;
    bool vertical = columnNumberLines(board.cols()) == 2;
    for (int col = 1; col <= board.cols(); ++col) {
        int x = cellToScreen(origin, {col, 0}).x;
        if (!vertical) {
            screen.drawText(x, numbersRow, std::to_string(col));
        } else {
            if (col >= 10)
                screen.drawText(x, numbersRow, std::to_string(col / 10));
            screen.drawText(x, numbersRow + 1, std::to_string(col % 10));
        }
    }

    screen.drawTitledBox(origin.x + 2, origin.y, board.cols() * kCellWidth, board.rows(), title);

    // Red block for a hit, light shade for a miss.
    for (const Board::Shot &shot : board.shots()) {
        bool hit = shot.result == ShotResult::Hit;
        std::string mark = hit ? glyph::Block : glyph::LightShade;
        ScreenPos pos = cellToScreen(origin, shot.cell);
        screen.setColor(hit ? Color::Red : Color::Cyan);
        screen.drawText(pos.x, pos.y, mark + mark);
    }
    screen.setColor(Color::White);

    if (showShips) {
        for (const Ship &ship : board.ships())
            drawShip(screen, ship, origin);
    }
}
