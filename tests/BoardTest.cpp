#include <catch2/catch_test_macros.hpp>

#include "game/Board.h"

namespace {

Board seaBoard() {
    return Board(10, 10, {
        {"boat", {1, 1}, 2, Direction::Vertical},
        {"cruiser", {2, 9}, 3, Direction::Horizontal},
    });
}

}  // namespace

TEST_CASE("contains accepts exactly the cells from 1 to rows/cols") {
    Board board = seaBoard();

    CHECK(board.contains({1, 1}));
    CHECK(board.contains({10, 10}));

    CHECK_FALSE(board.contains({0, 5}));
    CHECK_FALSE(board.contains({5, 0}));
    CHECK_FALSE(board.contains({11, 5}));
    CHECK_FALSE(board.contains({5, 11}));
}

TEST_CASE("fire hits every cell of a ship and nothing else") {
    Board board = seaBoard();

    CHECK(board.fire({1, 1}) == ShotResult::Hit);
    CHECK(board.fire({1, 2}) == ShotResult::Hit);
    CHECK(board.fire({4, 9}) == ShotResult::Hit);

    // The old bug: empty water below a ship's start counted as a hit.
    CHECK(board.fire({1, 10}) == ShotResult::Miss);
    CHECK(board.fire({5, 9}) == ShotResult::Miss);
}

TEST_CASE("fire records every shot in order") {
    Board board = seaBoard();
    board.fire({1, 1});
    board.fire({7, 7});

    REQUIRE(board.shots().size() == 2);
    CHECK(board.shots()[0].cell.x == 1);
    CHECK(board.shots()[0].result == ShotResult::Hit);
    CHECK(board.shots()[1].cell.x == 7);
    CHECK(board.shots()[1].result == ShotResult::Miss);
}
