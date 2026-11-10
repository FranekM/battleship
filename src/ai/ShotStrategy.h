#pragma once

#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "game/TrackingGrid.h"
#include "game/Types.h"

// Chooses where an AI player fires next. A strategy sees only the TrackingGrid, i.e.
// exactly what a human would know, so it can't cheat. A future LLM-driven opponent
// would be another implementation of this interface.
class ShotStrategy {
public:
    virtual ~ShotStrategy() = default;

    // Returns a cell on the grid that hasn't been fired at yet. The grid must have
    // at least one untried cell.
    virtual Cell nextShot(const TrackingGrid &grid, std::mt19937 &rng) = 0;
};

enum class Difficulty { Easy, Normal, Hard };

std::string toString(Difficulty difficulty);
std::optional<Difficulty> parseDifficulty(const std::string &text);   // "easy", "normal", "hard"

std::unique_ptr<ShotStrategy> makeStrategy(Difficulty difficulty);

// Helpers shared by the strategies.
namespace ai {

std::vector<Cell> untriedCells(const TrackingGrid &grid);
Cell pickRandom(const std::vector<Cell> &cells, std::mt19937 &rng);   // cells must not be empty
bool isMarked(const TrackingGrid &grid, Cell cell, TrackingGrid::Mark mark);  // false off the grid

}  // namespace ai
