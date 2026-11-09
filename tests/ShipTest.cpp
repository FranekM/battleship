#include <catch2/catch_test_macros.hpp>

#include "game/Ship.h"

TEST_CASE("a horizontal ship extends right from its origin") {
    Ship ship{"cruiser", {2, 9}, 3, Direction::Horizontal};

    CHECK(ship.lastCell().x == 4);
    CHECK(ship.lastCell().y == 9);

    CHECK(ship.occupies({2, 9}));
    CHECK(ship.occupies({3, 9}));
    CHECK(ship.occupies({4, 9}));

    CHECK_FALSE(ship.occupies({1, 9}));   // left of the bow
    CHECK_FALSE(ship.occupies({5, 9}));   // past the stern
    CHECK_FALSE(ship.occupies({2, 10}));  // below the origin
    CHECK_FALSE(ship.occupies({2, 8}));
}

TEST_CASE("a vertical ship extends down from its origin") {
    Ship ship{"carrier", {8, 4}, 5, Direction::Vertical};

    CHECK(ship.lastCell().x == 8);
    CHECK(ship.lastCell().y == 8);

    CHECK(ship.occupies({8, 4}));
    CHECK(ship.occupies({8, 8}));

    CHECK_FALSE(ship.occupies({8, 3}));
    CHECK_FALSE(ship.occupies({8, 9}));
    CHECK_FALSE(ship.occupies({9, 4}));   // right of the origin
}

TEST_CASE("a one-cell ship occupies only its origin") {
    Ship ship{"dinghy", {5, 5}, 1, Direction::Vertical};

    CHECK(ship.occupies({5, 5}));
    CHECK_FALSE(ship.occupies({5, 6}));
    CHECK_FALSE(ship.occupies({6, 5}));
}
