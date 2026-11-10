#pragma once

#include "ai/ShotStrategy.h"

// Normal: the classic hunt-and-target player.
//  - Hunt: fire at random on a checkerboard pattern (every ship is at least 2 long,
//    so it can't hide between the squares).
//  - Target: once a ship is hit but not sunk, follow the line of hits if there is
//    one, otherwise try the cells around the hit.
class HuntTargetStrategy : public ShotStrategy {
public:
    Cell nextShot(const TrackingGrid &grid, std::mt19937 &rng) override;
};
