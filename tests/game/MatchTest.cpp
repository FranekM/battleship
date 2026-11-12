#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "game/Match.h"

namespace {

// Seat 0 has a boat at A1-A2; seat 1 has a boat at C3-D3 and a sub at E1-E3.
Match smallMatch() {
    Player seat0("ZERO", Board(5, 5, {{"boat1", {1, 1}, 2, Direction::Horizontal}}));
    Player seat1("ONE", Board(5, 5, {
        {"boat1", {3, 3}, 2, Direction::Horizontal},
        {"sub1", {5, 1}, 3, Direction::Vertical},
    }));
    return Match(seat0, seat1);
}

}  // namespace

TEST_CASE("seats take turns, starting with the first seat") {
    Match match = smallMatch();
    CHECK(match.turn() == 0);

    match.fire(0, {1, 5});
    CHECK(match.turn() == 1);
    match.fire(1, {5, 5});
    CHECK(match.turn() == 0);

    Match otherFirst(match.player(0), match.player(1), 1);
    CHECK(otherFirst.turn() == 1);
}

TEST_CASE("each seat fires at the other seat's board") {
    Match match = smallMatch();

    ShotOutcome hit = match.fire(0, {3, 3});        // seat 1's boat
    CHECK(hit.result == ShotResult::Hit);
    CHECK(match.player(1).board().alreadyShot({3, 3}));
    CHECK_FALSE(match.player(0).board().alreadyShot({3, 3}));

    ShotOutcome miss = match.fire(1, {3, 3});       // open water on seat 0's board
    CHECK(miss.result == ShotResult::Miss);
}

TEST_CASE("bad shots are rejected and don't use up the turn") {
    Match match = smallMatch();

    CHECK_THROWS_AS(match.fire(1, {1, 1}), std::invalid_argument);   // not seat 1's turn
    CHECK_THROWS_AS(match.fire(0, {6, 1}), std::invalid_argument);   // off the board
    CHECK_THROWS_AS(match.fire(0, {0, 1}), std::invalid_argument);
    CHECK(match.turn() == 0);

    match.fire(0, {2, 2});
    match.fire(1, {2, 2});
    CHECK_THROWS_AS(match.fire(0, {2, 2}), std::invalid_argument);   // already fired at
    CHECK(match.turn() == 0);
}

TEST_CASE("the last hit on a ship reports it sunk, with its position") {
    Match match = smallMatch();

    ShotOutcome first = match.fire(0, {3, 3});
    CHECK_FALSE(first.sunk.has_value());
    match.fire(1, {5, 5});

    ShotOutcome second = match.fire(0, {4, 3});
    REQUIRE(second.sunk.has_value());
    CHECK(second.sunk->name == "boat1");
    CHECK(second.sunk->origin == Cell{3, 3});
    CHECK_FALSE(second.gameOver);
}

TEST_CASE("sinking the last ship ends the game and names the winner") {
    Match match = smallMatch();

    match.fire(0, {5, 5});
    match.fire(1, {1, 1});
    match.fire(0, {5, 4});
    ShotOutcome last = match.fire(1, {2, 1});    // seat 0's only boat

    CHECK(last.gameOver);
    CHECK(match.over());
    CHECK(match.winner() == 1);
    CHECK_THROWS_AS(match.fire(0, {1, 2}), std::invalid_argument);   // no more shots
}
