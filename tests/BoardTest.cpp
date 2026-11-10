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

TEST_CASE("canPlace rejects ships off the board or on top of others") {
    Board board = seaBoard();   // boat at (1, 1..2), cruiser at (2..4, 9)

    CHECK(board.canPlace({"ok", {6, 1}, 5, Direction::Vertical}));
    CHECK(board.canPlace({"edge", {7, 10}, 4, Direction::Horizontal}));   // ends at column 10

    CHECK_FALSE(board.canPlace({"past", {8, 10}, 4, Direction::Horizontal}));
    CHECK_FALSE(board.canPlace({"below", {5, 8}, 4, Direction::Vertical}));
    CHECK_FALSE(board.canPlace({"zero", {0, 1}, 2, Direction::Horizontal}));
    CHECK_FALSE(board.canPlace({"onBoat", {1, 2}, 3, Direction::Horizontal}));
    CHECK_FALSE(board.canPlace({"onCruiser", {3, 7}, 3, Direction::Vertical}));
}

TEST_CASE("addShip makes the ship hittable") {
    Board board(6, 8);
    CHECK(board.fire({2, 2}) == ShotResult::Miss);

    board.addShip({"sub", {2, 2}, 3, Direction::Vertical});
    CHECK(board.ships().size() == 1);
    CHECK(board.fire({2, 4}) == ShotResult::Hit);
}

TEST_CASE("a ship is sunk once every one of its cells is hit") {
    Board board = seaBoard();   // boat at (1, 1..2), cruiser at (2..4, 9)
    const Ship &boat = board.ships()[0];

    CHECK(board.shipAt({1, 2}) == &boat);
    CHECK(board.shipAt({5, 5}) == nullptr);

    board.fire({1, 1});
    CHECK(board.alreadyShot({1, 1}));
    CHECK_FALSE(board.alreadyShot({1, 2}));
    CHECK_FALSE(board.isSunk(boat));

    board.fire({1, 2});
    CHECK(board.isSunk(boat));
    CHECK_FALSE(board.allSunk());

    board.fire({2, 9});
    board.fire({3, 9});
    board.fire({4, 9});
    CHECK(board.allSunk());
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
