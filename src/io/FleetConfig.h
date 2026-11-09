#pragma once

#include <map>
#include <string>
#include <vector>

#include "game/Player.h"
#include "game/Ship.h"
#include "game/Types.h"

// Ships grouped by the board they belong to.
using Fleet = std::map<Layer, std::vector<Ship>>;

// Fleet config format:
//
//   AIR:
//   jet 1 1 2 HOR          <- name x y size HOR|VER
//   SEA:
//   ...
//   UNDER:
//   ...
//
// Ship lines before the first header belong to AIR. Blank lines are ignored,
// and both LF and CRLF line endings are accepted.
namespace fleet_config {

// A missing file gives an empty fleet. A malformed line throws std::runtime_error.
Fleet load(const std::string &path);

// Returns false if the file can't be written.
bool save(const std::string &path, const Player &player);

}  // namespace fleet_config
