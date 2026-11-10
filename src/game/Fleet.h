#pragma once

#include <random>
#include <string>
#include <vector>

#include "game/Board.h"

enum class ShipType { Boat, Sub, Cruiser, Carrier };

int shipLength(ShipType type);              // 2, 3, 4, 5
std::string shipTypeName(ShipType type);    // "boat", "sub", "cruiser", "carrier"

// How many ships of each type a fleet has.
struct FleetSpec {
    int boats = 2;
    int subs = 1;
    int cruisers = 1;
    int carriers = 1;

    int count(ShipType type) const;
    int total() const { return boats + subs + cruisers + carriers; }

    // Every ship's length, longest first, e.g. {5, 4, 3, 2, 2}.
    std::vector<int> lengths() const;
};

// Places the fleet at random on an empty board, with no ships overlapping.
// Ships are named after their type and number: "carrier1", "boat2", ...
// Throws std::runtime_error if the fleet doesn't fit.
void placeFleet(Board &board, const FleetSpec &fleet, std::mt19937 &rng);
