#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <variant>

#include "net/Protocol.h"

using namespace protocol;

namespace {

// Encodes, decodes and returns the message as the given type.
template <typename T>
T roundTrip(const T &message) {
    Message decoded = decode(encode(message));
    REQUIRE(std::holds_alternative<T>(decoded));
    return std::get<T>(decoded);
}

}  // namespace

TEST_CASE("hello, fire, error and bye survive a round trip") {
    Hello hello = roundTrip(Hello{kVersion, "Ola"});
    CHECK(hello.version == kVersion);
    CHECK(hello.name == "Ola");

    Fire fire = roundTrip(Fire{{7, 3}});
    CHECK(fire.cell == Cell{7, 3});

    CHECK(roundTrip(Error{"not your turn"}).message == "not your turn");
    CHECK(roundTrip(Bye{"the host left"}).reason == "the host left");
}

TEST_CASE("welcome carries the board, fleet and the guest's ships") {
    Welcome welcome;
    welcome.opponentName = "Bartek";
    welcome.rows = 12;
    welcome.cols = 8;
    welcome.fleet = {5, 4, 3, 2, 2};
    welcome.yourShips = {{"carrier1", {1, 2}, 5, Direction::Vertical},
                         {"boat1", {4, 4}, 2, Direction::Horizontal}};
    welcome.yourTurn = true;

    Welcome got = roundTrip(welcome);
    CHECK(got.version == kVersion);
    CHECK(got.opponentName == "Bartek");
    CHECK(got.rows == 12);
    CHECK(got.cols == 8);
    CHECK(got.fleet == std::vector<int>{5, 4, 3, 2, 2});
    REQUIRE(got.yourShips.size() == 2);
    CHECK(got.yourShips[0].name == "carrier1");
    CHECK(got.yourShips[0].origin == Cell{1, 2});
    CHECK(got.yourShips[0].direction == Direction::Vertical);
    CHECK(got.yourShips[1].size == 2);
    CHECK(got.yourTurn);
}

TEST_CASE("shot carries the outcome, including a sunk ship") {
    Shot miss = roundTrip(Shot{true, {{2, 9}, ShotResult::Miss, std::nullopt, false}});
    CHECK(miss.byYou);
    CHECK(miss.outcome.cell == Cell{2, 9});
    CHECK(miss.outcome.result == ShotResult::Miss);
    CHECK_FALSE(miss.outcome.sunk.has_value());
    CHECK_FALSE(miss.outcome.gameOver);

    Ship sub{"sub1", {3, 3}, 3, Direction::Horizontal};
    Shot sinking = roundTrip(Shot{false, {{5, 3}, ShotResult::Hit, sub, true}});
    CHECK_FALSE(sinking.byYou);
    CHECK(sinking.outcome.result == ShotResult::Hit);
    REQUIRE(sinking.outcome.sunk.has_value());
    CHECK(sinking.outcome.sunk->name == "sub1");
    CHECK(sinking.outcome.sunk->cells().size() == 3);
    CHECK(sinking.outcome.gameOver);
}

TEST_CASE("the wire format is plain JSON with a type field") {
    CHECK(encode(Fire{{3, 4}}) == R"({"cell":{"x":3,"y":4},"type":"fire"})");
}

TEST_CASE("decoded strings are cleaned and length-limited") {
    Hello hello = std::get<Hello>(decode(R"({"type":"hello","version":1,"name":"\u001b[31mEVIL\u0007"})"));
    CHECK(hello.name == "[31mEVIL");

    Hello longName = std::get<Hello>(decode(R"({"type":"hello","version":1,
                                                "name":"abcdefghijklmnopqrstuvwxyz"})"));
    CHECK(longName.name == "abcdefghijklmnop");     // 16 characters

    Error error = std::get<Error>(decode(R"({"type":"error","message":"\u001b]52;c;x\u0007hi"})"));
    CHECK(error.message == "]52;c;xhi");

    Shot shot = std::get<Shot>(decode(R"({"type":"shot","byYou":true,"cell":{"x":1,"y":1},
        "hit":true,"gameOver":false,"sunk":{"name":"\u001b[2Jboat","x":1,"y":1,"size":2,"dir":"H"}})"));
    CHECK(shot.outcome.sunk->name == "[2Jboat");
}

TEST_CASE("error texts never echo raw input") {
    try {
        decode("{\"type\":\"\x1b[31mevil\"}");
        FAIL("decoded an unknown type");
    } catch (const std::invalid_argument &e) {
        CHECK(std::string(e.what()).find('\x1b') == std::string::npos);
    }
    try {
        decode("not json \x1b[2J");
        FAIL("decoded bad JSON");
    } catch (const std::invalid_argument &e) {
        CHECK(std::string(e.what()).find('\x1b') == std::string::npos);
    }
}

TEST_CASE("anything malformed is rejected with invalid_argument") {
    CHECK_THROWS_AS(decode("not json"), std::invalid_argument);
    CHECK_THROWS_AS(decode("[1, 2]"), std::invalid_argument);                    // not an object
    CHECK_THROWS_AS(decode(R"({"cell":{"x":1,"y":1}})"), std::invalid_argument);  // no type
    CHECK_THROWS_AS(decode(R"({"type":"teleport"})"), std::invalid_argument);     // unknown type
    CHECK_THROWS_AS(decode(R"({"type":"fire"})"), std::invalid_argument);         // missing cell
    CHECK_THROWS_AS(decode(R"({"type":"fire","cell":{"x":"one","y":1}})"), std::invalid_argument);
    CHECK_THROWS_AS(decode(R"({"type":"shot","byYou":true,"cell":{"x":1,"y":1},"hit":true,
                               "gameOver":false,"sunk":{"name":"b","x":1,"y":1,"size":2,"dir":"D"}})"),
                    std::invalid_argument);                                       // bad direction
}
