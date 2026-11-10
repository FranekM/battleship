#include "ai/RandomStrategy.h"

Cell RandomStrategy::nextShot(const TrackingGrid &grid, std::mt19937 &rng) {
    return ai::pickRandom(ai::untriedCells(grid), rng);
}
