#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>

#include <stdexcept>

#include "game/FleetValidator.h"

using Catch::Matchers::Message;

namespace {

Board boardWith(Ship ship) {
    return Board(10, 10, {ship});
}

}  // namespace

TEST_CASE("ships that exactly reach the edge are accepted") {
    CHECK_NOTHROW(validateBoard(boardWith({"fits", {7, 1}, 4, Direction::Horizontal})));
    CHECK_NOTHROW(validateBoard(boardWith({"tall", {1, 7}, 4, Direction::Vertical})));
    CHECK_NOTHROW(validateBoard(boardWith({"corner", {10, 10}, 1, Direction::Horizontal})));
}

TEST_CASE("ships one cell past the edge are rejected") {
    CHECK_THROWS_MATCHES(validateBoard(boardWith({"edge", {8, 1}, 4, Direction::Horizontal})),
                         std::runtime_error, Message("ship edge ends beyond board"));
    CHECK_THROWS_MATCHES(validateBoard(boardWith({"low", {1, 8}, 4, Direction::Vertical})),
                         std::runtime_error, Message("ship low ends beyond board"));
}

TEST_CASE("ships starting off the board are rejected") {
    CHECK_THROWS_MATCHES(validateBoard(boardWith({"far", {15, 2}, 2, Direction::Horizontal})),
                         std::runtime_error, Message("ship far starts beyond board"));
    CHECK_THROWS_MATCHES(validateBoard(boardWith({"zero", {0, 1}, 2, Direction::Horizontal})),
                         std::runtime_error, Message("ship zero starts beyond board"));
}

TEST_CASE("overlapping ships are rejected") {
    Board board(10, 10, {
        {"carrier1", {1, 1}, 5, Direction::Horizontal},
        {"sub1", {3, 1}, 3, Direction::Vertical},
    });
    CHECK_THROWS_MATCHES(validateBoard(board), std::runtime_error,
                         Message("ship sub1 overlaps ship carrier1"));

    Board apart(10, 10, {
        {"carrier1", {1, 1}, 5, Direction::Horizontal},
        {"sub1", {3, 2}, 3, Direction::Vertical},
    });
    CHECK_NOTHROW(validateBoard(apart));
}

TEST_CASE("ships longer than the board or with no length are rejected") {
    CHECK_THROWS_MATCHES(validateBoard(boardWith({"huge", {1, 1}, 11, Direction::Horizontal})),
                         std::runtime_error, Message("ship huge too large"));
    CHECK_THROWS_MATCHES(validateBoard(boardWith({"empty", {1, 1}, 0, Direction::Horizontal})),
                         std::runtime_error, Message("ship empty has invalid size"));
}
