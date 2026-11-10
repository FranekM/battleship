#include "io/FleetConfig.h"

#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>

namespace {

std::string trim(const std::string &s) {
    const char *whitespace = " \t\r\n";
    size_t first = s.find_first_not_of(whitespace);
    if (first == std::string::npos)
        return "";
    size_t last = s.find_last_not_of(whitespace);
    return s.substr(first, last - first + 1);
}

std::optional<Direction> parseDirection(const std::string &text) {
    if (text == "HOR") return Direction::Horizontal;
    if (text == "VER") return Direction::Vertical;
    return std::nullopt;
}

std::string toString(Direction direction) {
    return direction == Direction::Horizontal ? "HOR" : "VER";
}

// "jet 1 1 2 HOR" -> Ship; anything malformed -> nullopt.
std::optional<Ship> parseShip(const std::string &line) {
    std::istringstream in(line);
    Ship ship;
    std::string directionText, extra;

    if (!(in >> ship.name >> ship.origin.x >> ship.origin.y >> ship.size >> directionText))
        return std::nullopt;
    if (in >> extra)
        return std::nullopt;

    std::optional<Direction> direction = parseDirection(directionText);
    if (!direction)
        return std::nullopt;
    ship.direction = *direction;
    return ship;
}

}  // namespace

namespace fleet_config {

std::vector<Ship> load(const std::string &path) {
    std::vector<Ship> ships;
    std::ifstream in(path);
    if (!in)
        return ships;

    std::string rawLine;
    while (std::getline(in, rawLine)) {
        std::string line = trim(rawLine);
        if (line.empty())
            continue;

        std::optional<Ship> ship = parseShip(line);
        if (!ship)
            throw std::runtime_error("bad line in " + path + ": " + line);
        ships.push_back(*ship);
    }
    return ships;
}

bool save(const std::string &path, const Board &board) {
    std::ofstream out(path);
    if (!out)
        return false;

    for (const Ship &ship : board.ships()) {
        out << ship.name << ' ' << ship.origin.x << ' ' << ship.origin.y << ' '
            << ship.size << ' ' << toString(ship.direction) << '\n';
    }
    return static_cast<bool>(out);
}

}  // namespace fleet_config
