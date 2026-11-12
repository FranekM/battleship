#include <catch2/catch_test_macros.hpp>

#include <sstream>
#include <string>
#include <vector>

#include "mcp/TextView.h"

namespace {

std::vector<std::string> lines(const std::string &text) {
    std::vector<std::string> result;
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);)
        result.push_back(line);
    return result;
}

// The character drawn for a cell: rows start after the header, each cell is "  X".
char markAt(const std::string &text, Cell cell) {
    std::string row = lines(text).at(static_cast<std::size_t>(cell.y));
    return row.at(3 + static_cast<std::size_t>(cell.x) * 3 - 1);
}

}  // namespace

TEST_CASE("cell names are a row letter and a column number") {
    CHECK(text_view::cellName({1, 1}) == "A1");
    CHECK(text_view::cellName({12, 26}) == "Z12");
}

TEST_CASE("the tracking grid shows misses, hits and sunk ships where they are") {
    TrackingGrid grid(6, 12, {2, 3});
    grid.record({{11, 2}, ShotResult::Miss, std::nullopt, false});
    grid.record({{3, 5}, ShotResult::Hit, std::nullopt, false});
    grid.record({{1, 1}, ShotResult::Hit, std::nullopt, false});
    grid.record({{2, 1}, ShotResult::Hit, Ship{"boat1", {1, 1}, 2, Direction::Horizontal}, false});

    std::string text = text_view::trackingGrid(grid);
    REQUIRE(lines(text).size() == 7);                       // header + 6 rows
    CHECK(lines(text)[0].find("12") != std::string::npos);  // two-digit columns in the header
    CHECK(lines(text)[3].rfind(" C ", 0) == 0);

    CHECK(markAt(text, {11, 2}) == 'o');
    CHECK(markAt(text, {3, 5}) == 'X');
    CHECK(markAt(text, {1, 1}) == '#');
    CHECK(markAt(text, {2, 1}) == '#');
    CHECK(markAt(text, {12, 6}) == '.');
}

TEST_CASE("your board shows ships, hits, sinkings and the opponent's misses") {
    Board board(5, 5, {{"sub1", {2, 2}, 3, Direction::Vertical}, {"boat1", {4, 5}, 2, Direction::Horizontal}});
    board.fire({2, 3});     // hit on the sub
    board.fire({1, 1});     // miss
    board.fire({4, 5});     // the boat...
    board.fire({5, 5});     // ...sunk

    std::string text = text_view::ownBoard(board);
    CHECK(markAt(text, {2, 2}) == 'S');
    CHECK(markAt(text, {2, 3}) == 'X');
    CHECK(markAt(text, {1, 1}) == 'o');
    CHECK(markAt(text, {4, 5}) == '#');
    CHECK(markAt(text, {3, 3}) == '.');
}

TEST_CASE("the text views contain no escape codes") {
    TrackingGrid grid(5, 5, {2});
    std::string text = text_view::trackingGrid(grid) + text_view::ownBoard(Board(5, 5));
    CHECK(text.find('\x1b') == std::string::npos);
}
