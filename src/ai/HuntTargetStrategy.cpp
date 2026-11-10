#include "ai/HuntTargetStrategy.h"

namespace {

using Mark = TrackingGrid::Mark;

struct Step {
    int dx;
    int dy;
};

constexpr Step kAxes[] = {{1, 0}, {0, 1}};
constexpr Step kNeighbours[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

bool isHit(const TrackingGrid &grid, Cell cell) {
    return ai::isMarked(grid, cell, Mark::Hit);
}

bool isOpen(const TrackingGrid &grid, Cell cell) {
    return ai::isMarked(grid, cell, Mark::Unknown);
}

Cell step(Cell cell, Step s, int times = 1) {
    return {cell.x + s.dx * times, cell.y + s.dy * times};
}

// Open cells at either end of a line of two or more hits.
std::vector<Cell> lineEnds(const TrackingGrid &grid, const std::vector<Cell> &hits) {
    std::vector<Cell> ends;
    for (Cell hit : hits) {
        for (Step axis : kAxes) {
            if (!isHit(grid, step(hit, axis)))
                continue;   // no line along this axis starting here

            Cell forward = hit;
            while (isHit(grid, forward))
                forward = step(forward, axis);
            Cell backward = hit;
            while (isHit(grid, backward))
                backward = step(backward, axis, -1);

            for (Cell end : {forward, backward})
                if (isOpen(grid, end))
                    ends.push_back(end);
        }
    }
    return ends;
}

std::vector<Cell> openNeighbours(const TrackingGrid &grid, const std::vector<Cell> &hits) {
    std::vector<Cell> cells;
    for (Cell hit : hits)
        for (Step s : kNeighbours)
            if (isOpen(grid, step(hit, s)))
                cells.push_back(step(hit, s));
    return cells;
}

}  // namespace

Cell HuntTargetStrategy::nextShot(const TrackingGrid &grid, std::mt19937 &rng) {
    std::vector<Cell> hits;   // hits on ships that aren't sunk yet
    for (int y = 1; y <= grid.rows(); ++y)
        for (int x = 1; x <= grid.cols(); ++x)
            if (isHit(grid, {x, y}))
                hits.push_back({x, y});

    if (!hits.empty()) {
        std::vector<Cell> ends = lineEnds(grid, hits);
        if (!ends.empty())
            return ai::pickRandom(ends, rng);

        std::vector<Cell> around = openNeighbours(grid, hits);
        if (!around.empty())
            return ai::pickRandom(around, rng);
    }

    std::vector<Cell> untried = ai::untriedCells(grid);
    std::vector<Cell> checkerboard;
    for (Cell cell : untried)
        if ((cell.x + cell.y) % 2 == 0)
            checkerboard.push_back(cell);
    return ai::pickRandom(checkerboard.empty() ? untried : checkerboard, rng);
}
