#include "ai/ShotStrategy.h"

#include <stdexcept>

#include "ai/HuntTargetStrategy.h"
#include "ai/ProbabilityStrategy.h"
#include "ai/RandomStrategy.h"

std::string toString(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy:   return "easy";
        case Difficulty::Normal: return "normal";
        case Difficulty::Hard:   return "hard";
    }
    return "";
}

std::optional<Difficulty> parseDifficulty(const std::string &text) {
    for (Difficulty difficulty : {Difficulty::Easy, Difficulty::Normal, Difficulty::Hard}) {
        if (toString(difficulty) == text)
            return difficulty;
    }
    return std::nullopt;
}

std::unique_ptr<ShotStrategy> makeStrategy(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy:   return std::make_unique<RandomStrategy>();
        case Difficulty::Normal: return std::make_unique<HuntTargetStrategy>();
        case Difficulty::Hard:   return std::make_unique<ProbabilityStrategy>();
    }
    return nullptr;
}

namespace ai {

std::vector<Cell> untriedCells(const TrackingGrid &grid) {
    std::vector<Cell> cells;
    for (int y = 1; y <= grid.rows(); ++y)
        for (int x = 1; x <= grid.cols(); ++x)
            if (!grid.tried({x, y}))
                cells.push_back({x, y});
    return cells;
}

Cell pickRandom(const std::vector<Cell> &cells, std::mt19937 &rng) {
    if (cells.empty())
        throw std::logic_error("no cell to pick from");
    std::uniform_int_distribution<size_t> pick(0, cells.size() - 1);
    return cells[pick(rng)];
}

bool isMarked(const TrackingGrid &grid, Cell cell, TrackingGrid::Mark mark) {
    return grid.contains(cell) && grid.at(cell) == mark;
}

}  // namespace ai
