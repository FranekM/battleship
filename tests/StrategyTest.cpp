#include <catch2/catch_test_macros.hpp>

#include <cstdlib>
#include <random>
#include <set>
#include <utility>

#include "ai/ShotStrategy.h"
#include "game/Fleet.h"
#include "game/TrackingGrid.h"

namespace {

constexpr Difficulty kAllLevels[] = {Difficulty::Easy, Difficulty::Normal, Difficulty::Hard};

// The outcome a Match would report for a shot at this board.
ShotOutcome fireAt(Board &target, Cell cell) {
    ShotOutcome outcome;
    outcome.cell = cell;
    outcome.result = target.fire(cell);
    if (const Ship *ship = target.shipAt(cell); ship && target.isSunk(*ship))
        outcome.sunk = *ship;
    outcome.gameOver = target.allSunk();
    return outcome;
}

// Lets a strategy fire at a randomly placed fleet until it is sunk. Fails the test
// if the strategy ever repeats a cell or fires off the board. Returns the shot count.
int shotsToSinkFleet(Difficulty difficulty, unsigned seed, int rows = 10, int cols = 10) {
    std::mt19937 rng(seed);
    FleetSpec fleet;
    Board target(rows, cols);
    placeFleet(target, fleet, rng);

    TrackingGrid grid(rows, cols, fleet.lengths());
    auto strategy = makeStrategy(difficulty);
    std::set<std::pair<int, int>> fired;

    int shots = 0;
    while (true) {
        Cell cell = strategy->nextShot(grid, rng);
        REQUIRE(grid.contains(cell));
        REQUIRE(fired.insert({cell.x, cell.y}).second);   // never the same cell twice

        ShotOutcome outcome = fireAt(target, cell);
        grid.record(outcome);
        ++shots;
        if (outcome.gameOver)
            return shots;
    }
}

double averageShots(Difficulty difficulty, int games) {
    int total = 0;
    for (int seed = 1; seed <= games; ++seed)
        total += shotsToSinkFleet(difficulty, static_cast<unsigned>(seed));
    return static_cast<double>(total) / games;
}

}  // namespace

TEST_CASE("difficulty names round-trip") {
    for (Difficulty level : kAllLevels)
        CHECK(parseDifficulty(toString(level)) == level);
    CHECK_FALSE(parseDifficulty("impossible").has_value());
}

TEST_CASE("every strategy sinks the whole fleet without repeating a cell") {
    for (Difficulty level : kAllLevels) {
        for (unsigned seed : {1u, 2u, 3u}) {
            CHECK(shotsToSinkFleet(level, seed) <= 100);
            CHECK(shotsToSinkFleet(level, seed, 7, 13) <= 91);   // non-square board
        }
    }
}

TEST_CASE("after a hit, normal and hard fire next to it") {
    for (Difficulty level : {Difficulty::Normal, Difficulty::Hard}) {
        TrackingGrid grid(10, 10, {3});
        grid.record({{5, 5}, ShotResult::Hit, std::nullopt, false});
        std::mt19937 rng(9);

        Cell next = makeStrategy(level)->nextShot(grid, rng);
        int distance = std::abs(next.x - 5) + std::abs(next.y - 5);
        CHECK(distance == 1);
    }
}

TEST_CASE("with two hits in a row, normal and hard continue the line") {
    for (Difficulty level : {Difficulty::Normal, Difficulty::Hard}) {
        TrackingGrid grid(10, 10, {4});
        grid.record({{4, 6}, ShotResult::Hit, std::nullopt, false});
        grid.record({{5, 6}, ShotResult::Hit, std::nullopt, false});
        std::mt19937 rng(3);

        Cell next = makeStrategy(level)->nextShot(grid, rng);
        CHECK(next.y == 6);
        CHECK((next.x == 3 || next.x == 6));
    }
}

TEST_CASE("harder levels need fewer shots on average") {
    double easy = averageShots(Difficulty::Easy, 200);
    double normal = averageShots(Difficulty::Normal, 200);
    double hard = averageShots(Difficulty::Hard, 200);

    INFO("easy " << easy << ", normal " << normal << ", hard " << hard);
    CHECK(hard < normal);
    CHECK(normal < easy);
}
