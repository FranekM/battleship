#pragma once

#include <optional>
#include <string>

#include "ai/ShotStrategy.h"
#include "game/Fleet.h"

inline constexpr int kMinBoardSize = 5;
inline constexpr int kMaxBoardSize = 26;   // rows are labelled A-Z

struct GameOptions {
    int rows = 10;
    int cols = 10;
    FleetSpec fleet;
    Difficulty ai = Difficulty::Normal;
    std::optional<unsigned> seed;   // unset: pick a random seed
    bool help = false;
};

// Parses: [ROWS COLS] [--boats N] [--subs N] [--cruisers N] [--carriers N]
//         [--ai easy|normal|hard] [--seed N] [--help]
// Throws std::invalid_argument with a message for the user if the arguments are bad.
GameOptions parseOptions(int argc, const char *const argv[]);

std::string usage();
