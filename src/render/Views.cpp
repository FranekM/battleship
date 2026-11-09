#include "render/Views.h"

#include "render/Layout.h"

using layout::kCellWidth;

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
    for (int col = 1; col <= board.cols(); ++col)
        screen.drawText(cellToScreen(origin, {col, 0}).x, numbersRow, std::to_string(col));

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

void drawPlayer(Screen &screen, const Player &player, int boardsY, bool showShips) {
    // The player's frame leaves a 3-column margin left of the first board's row
    // letters and right of the last board's frame, and spans from 2 rows above
    // the boards to 2 rows below their column numbers.
    int lastBoardRight = layout::boardX(Layer::Under) + 2 + layout::kBoardCols * kCellWidth + 1;
    int left = layout::boardX(Layer::Air) - 3;
    int right = lastBoardRight + 3;
    int top = boardsY - 2;
    int bottom = boardsY + layout::kBoardRows + 4;
    screen.drawTitledBox(left, top, right - left - 1, bottom - top - 1, player.name());

    for (const auto &[layer, board] : player.boards())
        drawBoard(screen, board, toString(layer), {layout::boardX(layer), boardsY}, showShips);
}
