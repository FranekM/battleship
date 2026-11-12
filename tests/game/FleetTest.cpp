#include <catch2/catch_test_macros.hpp>

#include <map>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>

#include "game/Fleet.h"
#include "game/FleetValidator.h"

namespace {

// Ship name without its number: "carrier1" -> "carrier".
std::string typeOf(const Ship &ship) {
    return ship.name.substr(0, ship.name.find_first_of("0123456789"));
}

}  // namespace

TEST_CASE("ship types have lengths 2 to 5") {
    CHECK(shipLength(ShipType::Boat) == 2);
    CHECK(shipLength(ShipType::Sub) == 3);
    CHECK(shipLength(ShipType::Cruiser) == 4);
    CHECK(shipLength(ShipType::Carrier) == 5);
}

TEST_CASE("the default fleet is 2 boats, 1 sub, 1 cruiser and 1 carrier") {
    FleetSpec fleet;
    CHECK(fleet.total() == 5);
    CHECK(fleet.count(ShipType::Boat) == 2);
    CHECK(fleet.count(ShipType::Carrier) == 1);
}

TEST_CASE("placeFleet places every ship with the right length, validly") {
    FleetSpec fleet{3, 2, 1, 1};
    std::mt19937 rng(42);

    // Square, tall and small boards.
    for (auto [rows, cols] : {std::pair{10, 10}, std::pair{12, 8}, std::pair{6, 7}}) {
        Board board(rows, cols);
        placeFleet(board, fleet, rng);

        REQUIRE(board.ships().size() == 7);
        std::map<std::string, int> counts;
        for (const Ship &ship : board.ships()) {
            ++counts[typeOf(ship)];
            if (typeOf(ship) == "boat")    CHECK(ship.size == 2);
            if (typeOf(ship) == "sub")     CHECK(ship.size == 3);
            if (typeOf(ship) == "cruiser") CHECK(ship.size == 4);
            if (typeOf(ship) == "carrier") CHECK(ship.size == 5);
        }
        CHECK(counts["boat"] == 3);
        CHECK(counts["sub"] == 2);
        CHECK(counts["cruiser"] == 1);
        CHECK(counts["carrier"] == 1);

        // On the board and no overlaps.
        CHECK_NOTHROW(validateBoard(board));
    }
}

TEST_CASE("the same seed gives the same fleet") {
    auto placeWithSeed = [](unsigned seed) {
        std::mt19937 rng(seed);
        Board board(10, 10);
        placeFleet(board, FleetSpec{}, rng);
        return board;
    };

    Board a = placeWithSeed(7);
    Board b = placeWithSeed(7);
    REQUIRE(a.ships().size() == b.ships().size());
    for (size_t i = 0; i < a.ships().size(); ++i) {
        CHECK(a.ships()[i].name == b.ships()[i].name);
        CHECK(a.ships()[i].origin.x == b.ships()[i].origin.x);
        CHECK(a.ships()[i].origin.y == b.ships()[i].origin.y);
        CHECK(a.ships()[i].direction == b.ships()[i].direction);
    }
}

TEST_CASE("a fleet too big for the board is rejected") {
    std::mt19937 rng(1);
    Board board(5, 5);
    FleetSpec tooMany{0, 0, 0, 9};   // 45 cells on a 25-cell board

    CHECK_THROWS_AS(placeFleet(board, tooMany, rng), std::runtime_error);
    CHECK(board.ships().empty());     // the board is left untouched
}
