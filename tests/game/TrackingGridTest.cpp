#include <catch2/catch_test_macros.hpp>

#include <vector>

#include "game/TrackingGrid.h"

using Mark = TrackingGrid::Mark;

TEST_CASE("a new grid knows nothing") {
    TrackingGrid grid(6, 8, {5, 2});
    CHECK(grid.rows() == 6);
    CHECK(grid.cols() == 8);
    CHECK(grid.at({1, 1}) == Mark::Unknown);
    CHECK(grid.at({8, 6}) == Mark::Unknown);
    CHECK_FALSE(grid.tried({4, 4}));
    CHECK(grid.remainingShips() == std::vector<int>{5, 2});
}

TEST_CASE("hits and misses are recorded where they landed") {
    TrackingGrid grid(10, 10, {3});
    grid.record({{2, 3}, ShotResult::Miss, std::nullopt, false});
    grid.record({{4, 4}, ShotResult::Hit, std::nullopt, false});

    CHECK(grid.at({2, 3}) == Mark::Miss);
    CHECK(grid.at({4, 4}) == Mark::Hit);
    CHECK(grid.tried({2, 3}));
    CHECK(grid.at({3, 2}) == Mark::Unknown);   // x and y not swapped
}

TEST_CASE("a sunk ship marks all its cells and leaves the remaining fleet") {
    TrackingGrid grid(10, 10, {4, 2, 2});
    Ship boat{"boat2", {5, 5}, 2, Direction::Vertical};

    grid.record({{5, 5}, ShotResult::Hit, std::nullopt, false});
    grid.record({{5, 6}, ShotResult::Hit, boat, false});

    CHECK(grid.at({5, 5}) == Mark::Sunk);
    CHECK(grid.at({5, 6}) == Mark::Sunk);
    CHECK(grid.remainingShips() == std::vector<int>{4, 2});   // only one of the 2s goes
}
