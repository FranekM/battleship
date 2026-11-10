#include "ai/ProbabilityStrategy.h"

#include <algorithm>

namespace {

using Mark = TrackingGrid::Mark;

bool anyUnsunkHit(const TrackingGrid &grid) {
    for (int y = 1; y <= grid.rows(); ++y)
        for (int x = 1; x <= grid.cols(); ++x)
            if (grid.at({x, y}) == Mark::Hit)
                return true;
    return false;
}

}  // namespace

Cell ProbabilityStrategy::nextShot(const TrackingGrid &grid, std::mt19937 &rng) {
    const bool targeting = anyUnsunkHit(grid);
    std::vector<int> score(static_cast<size_t>(grid.rows() * grid.cols()), 0);
    auto scoreAt = [&](Cell cell) -> int & {
        return score[static_cast<size_t>((cell.y - 1) * grid.cols() + (cell.x - 1))];
    };

    for (int length : grid.remainingShips()) {
        for (Direction direction : {Direction::Horizontal, Direction::Vertical}) {
            for (int y = 1; y <= grid.rows(); ++y) {
                for (int x = 1; x <= grid.cols(); ++x) {
                    Ship placement{"", {x, y}, length, direction};
                    if (!grid.contains(placement.lastCell()))
                        continue;

                    int hitsCovered = 0;
                    bool blocked = false;
                    for (Cell cell : placement.cells()) {
                        Mark mark = grid.at(cell);
                        if (mark == Mark::Miss || mark == Mark::Sunk)
                            blocked = true;
                        else if (mark == Mark::Hit)
                            ++hitsCovered;
                    }
                    if (blocked || (targeting && hitsCovered == 0))
                        continue;

                    int weight = targeting ? hitsCovered : 1;
                    for (Cell cell : placement.cells())
                        if (grid.at(cell) == Mark::Unknown)
                            scoreAt(cell) += weight;
                }
            }
        }
    }

    // While hunting and a 2-cell ship is still afloat, every ship covers at least one
    // checkerboard cell, so the other half of the board can wait.
    const std::vector<int> &remaining = grid.remainingShips();
    bool checkerboardOnly = !targeting
        && std::find(remaining.begin(), remaining.end(), 2) != remaining.end();

    // Fire at one of the highest-scoring cells.
    std::vector<Cell> best;
    int bestScore = 0;
    for (int y = 1; y <= grid.rows(); ++y) {
        for (int x = 1; x <= grid.cols(); ++x) {
            int s = scoreAt({x, y});
            if (checkerboardOnly && (x + y) % 2 != 0)
                s = 0;
            if (s > bestScore) {
                bestScore = s;
                best.clear();
            }
            if (s == bestScore && s > 0)
                best.push_back({x, y});
        }
    }

    // No placement fits (shouldn't happen with consistent data): any untried cell.
    return ai::pickRandom(best.empty() ? ai::untriedCells(grid) : best, rng);
}
