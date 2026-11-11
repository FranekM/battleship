#pragma once

#include <optional>
#include <string>

#include "ai/ShotStrategy.h"
#include "game/Fleet.h"
#include "net/SafeText.h"

inline constexpr int kMinBoardSize = 5;
inline constexpr int kMaxBoardSize = 26;   // rows are labelled A-Z
inline constexpr int kDefaultPort = 7777;
inline constexpr size_t kMaxNameLength = kMaxNetworkName;

struct GameOptions {
    enum class Mode {
        Local,  // against the computer
        Host,   // wait for a friend to join
        Join,   // join a friend's game
    };

    Mode mode = Mode::Local;
    int rows = 10;
    int cols = 10;
    FleetSpec fleet;
    Difficulty ai = Difficulty::Normal;
    std::optional<unsigned> seed;   // unset: pick a random seed
    int port = kDefaultPort;        // Host
    std::string bindAddress = "0.0.0.0";   // Host: all interfaces; 127.0.0.1 for a tunnel only
    std::string joinUrl;            // Join, e.g. ws://192.168.1.20:7777/<join code>
    std::string name = "PLAYER";    // shown to a network opponent
    bool help = false;
};

// Parses: [ROWS COLS] [--boats N] [--subs N] [--cruisers N] [--carriers N]
//         [--ai easy|normal|hard] [--seed N] [--host [--port N] [--bind ADDR]] [--join URL]
//         [--name NAME] [--help]
// Throws std::invalid_argument with a message for the user if the arguments are bad.
GameOptions parseOptions(int argc, const char *const argv[]);

std::string usage();
