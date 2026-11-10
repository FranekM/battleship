#pragma once

#include "ai/ShotStrategy.h"

// Easy: fires at a random cell it hasn't tried yet.
class RandomStrategy : public ShotStrategy {
public:
    Cell nextShot(const TrackingGrid &grid, std::mt19937 &rng) override;
};
