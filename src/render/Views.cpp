#include "render/Views.h"

namespace {

// Screen position of the left character of a board cell.
ScreenPos cellToScreen(ScreenPos boardOrigin, Cell cell) {
    return {boardOrigin.x + cell.x * kCellWidth + 1, boardOrigin.y + cell.y};
}

// Fills one board cell (both characters) with a glyph in a colour.
void drawCell(Screen &screen, ScreenPos origin, Cell cell, Color color, const char *glyph) {
    ScreenPos pos = cellToScreen(origin, cell);
    screen.setColor(color);
    screen.fillRect(pos.x, pos.y, kCellWidth, 1, glyph);
    screen.setColor(Color::White);
}

// Row letters, column numbers and the titled frame.
void drawFrame(Screen &screen, int rows, int cols, const std::string &title, ScreenPos origin) {
    for (int row = 1; row <= rows; ++row)
        screen.drawText(origin.x, origin.y + row, std::string(1, static_cast<char>('A' + row - 1)));

    int numbersRow = origin.y + rows + 2;
    bool vertical = columnNumberLines(cols) == 2;
    for (int col = 1; col <= cols; ++col) {
        int x = cellToScreen(origin, {col, 0}).x;
        if (!vertical) {
            screen.drawText(x, numbersRow, std::to_string(col));
        } else {
            if (col >= 10)
                screen.drawText(x, numbersRow, std::to_string(col / 10));
            screen.drawText(x, numbersRow + 1, std::to_string(col % 10));
        }
    }

    screen.drawTitledBox(origin.x + 2, origin.y, cols * kCellWidth, rows, title);
}

}  // namespace

void drawBoard(Screen &screen, const Board &board, const std::string &title, ScreenPos origin) {
    drawFrame(screen, board.rows(), board.cols(), title, origin);

    for (const Ship &ship : board.ships()) {
        Color color = board.isSunk(ship) ? Color::Magenta : Color::Green;
        for (Cell cell : ship.cells())
            drawCell(screen, origin, cell, color, glyph::Block);
    }

    for (const Board::Shot &shot : board.shots()) {
        if (shot.result == ShotResult::Miss) {
            drawCell(screen, origin, shot.cell, Color::Cyan, glyph::LightShade);
        } else {
            const Ship *ship = board.shipAt(shot.cell);
            if (!ship || !board.isSunk(*ship))      // sunk ships are already magenta
                drawCell(screen, origin, shot.cell, Color::Red, glyph::Block);
        }
    }
}

void drawTrackingGrid(Screen &screen, const TrackingGrid &grid, const std::string &title,
                      ScreenPos origin) {
    drawFrame(screen, grid.rows(), grid.cols(), title, origin);

    for (int y = 1; y <= grid.rows(); ++y) {
        for (int x = 1; x <= grid.cols(); ++x) {
            switch (grid.at({x, y})) {
                case TrackingGrid::Mark::Unknown:
                    break;
                case TrackingGrid::Mark::Miss:
                    drawCell(screen, origin, {x, y}, Color::Cyan, glyph::LightShade);
                    break;
                case TrackingGrid::Mark::Hit:
                    drawCell(screen, origin, {x, y}, Color::Red, glyph::Block);
                    break;
                case TrackingGrid::Mark::Sunk:
                    drawCell(screen, origin, {x, y}, Color::Magenta, glyph::Block);
                    break;
            }
        }
    }
}
