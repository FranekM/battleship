#pragma once

#include <string>
#include <vector>

#include "game/Board.h"
#include "game/Ship.h"

// Fleet files list one ship per line:
//
//   jet 1 1 2 HOR          <- name x y size HOR|VER
//   carrier 3 6 5 VER
//
// Blank lines are ignored, and both LF and CRLF line endings are accepted.
// Not used by the game yet (ships are placed at random); kept for manual placement.
namespace fleet_config {

// A missing file gives no ships. A malformed line throws std::runtime_error.
std::vector<Ship> load(const std::string &path);

// Writes the board's ships. Returns false if the file can't be written.
bool save(const std::string &path, const Board &board);

}  // namespace fleet_config
