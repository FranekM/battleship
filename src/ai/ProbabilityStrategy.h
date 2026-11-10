#pragma once

#include "ai/ShotStrategy.h"

// Hard: a probability heat map. For every ship still afloat, it counts each way
// that ship could lie on the board given what is known (not across misses or sunk
// ships), and fires at the cell covered by the most placements.
// While a ship is hit but not sunk, only placements through those hits count,
// weighted by how many hits they cover, so it finishes off ships quickly.
// While hunting it sticks to a checkerboard pattern as long as a 2-cell ship is afloat.
class ProbabilityStrategy : public ShotStrategy {
public:
    Cell nextShot(const TrackingGrid &grid, std::mt19937 &rng) override;
};
