#include "game/Fleet.h"

#include <stdexcept>
#include <utility>
#include <vector>

#include "game/Match.h"

namespace {

// Longest first: big ships are the hardest to fit, so they go on the emptiest board.
constexpr ShipType kPlacementOrder[] = {
    ShipType::Carrier, ShipType::Cruiser, ShipType::Sub, ShipType::Boat,
};

constexpr int kMaxAttempts = 100;

// Every position where the ship fits on the board as it is now.
std::vector<Ship> validPositions(const Board &board, const std::string &shipName, int size) {
    std::vector<Ship> positions;
    for (Direction direction : {Direction::Horizontal, Direction::Vertical}) {
        for (int y = 1; y <= board.rows(); ++y) {
            for (int x = 1; x <= board.cols(); ++x) {
                Ship candidate{shipName, {x, y}, size, direction};
                if (board.canPlace(candidate))
                    positions.push_back(candidate);
            }
        }
    }
    return positions;
}

// One attempt at placing the whole fleet. Returns false if some ship had nowhere to go.
bool tryPlaceFleet(Board &board, const FleetSpec &fleet, std::mt19937 &rng) {
    for (ShipType type : kPlacementOrder) {
        for (int number = 1; number <= fleet.count(type); ++number) {
            std::vector<Ship> positions =
                validPositions(board, shipTypeName(type) + std::to_string(number), shipLength(type));
            if (positions.empty())
                return false;

            std::uniform_int_distribution<size_t> pick(0, positions.size() - 1);
            board.addShip(positions[pick(rng)]);
        }
    }
    return true;
}

}  // namespace

int shipLength(ShipType type) {
    switch (type) {
        case ShipType::Boat:    return 2;
        case ShipType::Sub:     return 3;
        case ShipType::Cruiser: return 4;
        case ShipType::Carrier: return 5;
    }
    return 0;
}

std::string shipTypeName(ShipType type) {
    switch (type) {
        case ShipType::Boat:    return "boat";
        case ShipType::Sub:     return "sub";
        case ShipType::Cruiser: return "cruiser";
        case ShipType::Carrier: return "carrier";
    }
    return "";
}

int FleetSpec::count(ShipType type) const {
    switch (type) {
        case ShipType::Boat:    return boats;
        case ShipType::Sub:     return subs;
        case ShipType::Cruiser: return cruisers;
        case ShipType::Carrier: return carriers;
    }
    return 0;
}

std::vector<int> FleetSpec::lengths() const {
    std::vector<int> result;
    for (ShipType type : kPlacementOrder) {
        for (int i = 0; i < count(type); ++i)
            result.push_back(shipLength(type));
    }
    return result;
}

void placeFleet(Board &board, const FleetSpec &fleet, std::mt19937 &rng) {
    for (int attempt = 0; attempt < kMaxAttempts; ++attempt) {
        Board candidate(board.rows(), board.cols());
        if (tryPlaceFleet(candidate, fleet, rng)) {
            board = candidate;
            return;
        }
    }
    throw std::runtime_error("fleet does not fit on a " + std::to_string(board.rows()) + "x"
                             + std::to_string(board.cols()) + " board");
}

Match makeRandomMatch(const std::string &name0, const std::string &name1, int rows, int cols,
                      const FleetSpec &fleet, int firstSeat, std::mt19937 &rng) {
    Board board1(rows, cols);
    placeFleet(board1, fleet, rng);
    Board board0(rows, cols);
    placeFleet(board0, fleet, rng);
    return Match(Player(name0, std::move(board0)), Player(name1, std::move(board1)), firstSeat);
}
