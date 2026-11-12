#include "mcp/TextView.h"

#include <functional>
#include <sstream>

namespace text_view {
namespace {

// Column numbers right-aligned in three characters, so 1..26 line up.
std::string header(int cols) {
    std::ostringstream out;
    out << "   ";
    for (int col = 1; col <= cols; ++col)
        out << (col < 10 ? "  " : " ") << col;
    out << '\n';
    return out.str();
}

std::string grid(int rows, int cols, const std::function<char(Cell)> &mark) {
    std::ostringstream out;
    out << header(cols);
    for (int row = 1; row <= rows; ++row) {
        out << ' ' << static_cast<char>('A' + row - 1) << ' ';
        for (int col = 1; col <= cols; ++col)
            out << "  " << mark({col, row});
        out << '\n';
    }
    return out.str();
}

}  // namespace

std::string cellName(Cell cell) {
    return std::string(1, static_cast<char>('A' + cell.y - 1)) + std::to_string(cell.x);
}

std::string trackingGrid(const TrackingGrid &tracking) {
    return grid(tracking.rows(), tracking.cols(), [&](Cell cell) {
        switch (tracking.at(cell)) {
            case TrackingGrid::Mark::Miss: return 'o';
            case TrackingGrid::Mark::Hit:  return 'X';
            case TrackingGrid::Mark::Sunk: return '#';
            case TrackingGrid::Mark::Unknown: break;
        }
        return '.';
    });
}

std::string ownBoard(const Board &board) {
    return grid(board.rows(), board.cols(), [&](Cell cell) {
        const Ship *ship = board.shipAt(cell);
        bool shot = board.alreadyShot(cell);
        if (!ship)
            return shot ? 'o' : '.';
        if (board.isSunk(*ship))
            return '#';
        return shot ? 'X' : 'S';
    });
}

}  // namespace text_view
