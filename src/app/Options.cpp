#include "app/Options.h"

#include <stdexcept>
#include <vector>

#include "net/SafeText.h"

namespace {

// Whole-string integer parse: "12" -> 12; "12x", "", "abc" -> nullopt.
std::optional<long> parseInteger(const std::string &text) {
    try {
        size_t used = 0;
        long value = std::stol(text, &used);
        if (used == text.size())
            return value;
    } catch (const std::exception &) {
    }
    return std::nullopt;
}

int parseInRange(const std::string &what, const std::string &text, long min, long max) {
    std::optional<long> value = parseInteger(text);
    if (!value)
        throw std::invalid_argument(what + " must be a number, got '" + text + "'");
    if (*value < min || *value > max) {
        throw std::invalid_argument(what + " must be between " + std::to_string(min) + " and "
                                    + std::to_string(max) + ", got " + text);
    }
    return static_cast<int>(*value);
}

// Maps a count flag to the FleetSpec field it sets, or nullptr if it isn't one.
int *countFor(const std::string &flag, FleetSpec &fleet) {
    if (flag == "--boats")    return &fleet.boats;
    if (flag == "--subs")     return &fleet.subs;
    if (flag == "--cruisers") return &fleet.cruisers;
    if (flag == "--carriers") return &fleet.carriers;
    return nullptr;
}

}  // namespace

GameOptions parseOptions(int argc, const char *const argv[]) {
    GameOptions options;
    std::vector<std::string> sizes;
    constexpr long kMaxCount = 100;

    // Which options were given, for the checks between modes below.
    bool host = false, join = false, gameSettings = false, aiGiven = false, portGiven = false,
         bindGiven = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--help" || arg == "-h") {
            options.help = true;
            continue;
        }
        if (arg == "--host") {
            host = true;
            continue;
        }

        if (arg.rfind("--", 0) != 0) {
            sizes.push_back(arg);
            continue;
        }

        if (i + 1 >= argc)
            throw std::invalid_argument(arg + " needs a value");
        std::string value = argv[++i];

        if (int *count = countFor(arg, options.fleet)) {
            *count = parseInRange(arg, value, 0, kMaxCount);
            gameSettings = true;
        } else if (arg == "--ai") {
            std::optional<Difficulty> difficulty = parseDifficulty(value);
            if (!difficulty)
                throw std::invalid_argument("--ai must be easy, normal or hard, got '" + value + "'");
            options.ai = *difficulty;
            aiGiven = true;
        } else if (arg == "--seed") {
            options.seed = static_cast<unsigned>(parseInRange(arg, value, 0, 2147483647L));
            gameSettings = true;
        } else if (arg == "--port") {
            options.port = parseInRange(arg, value, 1, 65535);
            portGiven = true;
        } else if (arg == "--bind") {
            if (value.empty())
                throw std::invalid_argument("--bind needs an address, e.g. 127.0.0.1");
            options.bindAddress = value;
            bindGiven = true;
        } else if (arg == "--join") {
            options.joinUrl = value;
            join = true;
        } else if (arg == "--name") {
            // Names go to the other player's terminal, so no control characters.
            if (value.empty() || safeText(value, kMaxNameLength) != value)
                throw std::invalid_argument("--name must be 1 to " + std::to_string(kMaxNameLength)
                                            + " printable characters");
            options.name = value;
        } else {
            throw std::invalid_argument("unknown option " + arg);
        }
    }

    if (sizes.size() == 2) {
        options.rows = parseInRange("ROWS", sizes[0], kMinBoardSize, kMaxBoardSize);
        options.cols = parseInRange("COLS", sizes[1], kMinBoardSize, kMaxBoardSize);
        gameSettings = true;
    } else if (!sizes.empty()) {
        throw std::invalid_argument("give both ROWS and COLS, or neither");
    }

    if (options.fleet.total() == 0)
        throw std::invalid_argument("the fleet needs at least one ship");

    if (host && join)
        throw std::invalid_argument("use either --host or --join, not both");
    if (portGiven && !host)
        throw std::invalid_argument("--port only works with --host");
    if (bindGiven && !host)
        throw std::invalid_argument("--bind only works with --host");
    if (aiGiven && (host || join))
        throw std::invalid_argument("--ai is for games against the computer");
    if (join && gameSettings)
        throw std::invalid_argument("the host chooses the board, fleet and seed; "
                                    "--join takes only --name");
    if (join && options.joinUrl.rfind("ws://", 0) != 0 && options.joinUrl.rfind("wss://", 0) != 0)
        throw std::invalid_argument("--join needs a ws:// or wss:// address, got '"
                                    + options.joinUrl + "'");

    options.mode = host ? GameOptions::Mode::Host
                 : join ? GameOptions::Mode::Join
                        : GameOptions::Mode::Local;
    return options;
}

std::string usage() {
    return "usage: battleship [ROWS COLS] [--boats N] [--subs N] [--cruisers N] [--carriers N]\n"
           "                  [--ai easy|normal|hard] [--seed N]\n"
           "       battleship [ROWS COLS] [fleet options] [--seed N] --host [--port N] [--bind ADDR]\n"
           "                  [--name NAME]\n"
           "       battleship --join URL [--name NAME]\n"
           "\n"
           "  ROWS COLS     board size, each 5-26 (default 10 10)\n"
           "  --boats N     boats, length 2 (default 2)\n"
           "  --subs N      submarines, length 3 (default 1)\n"
           "  --cruisers N  cruisers, length 4 (default 1)\n"
           "  --carriers N  carriers, length 5 (default 1)\n"
           "  --ai LEVEL    computer opponent: easy, normal or hard (default normal)\n"
           "  --seed N      seed for ship placement (and the computer's shots), to replay a game\n"
           "  --host        wait for a friend to join over the network\n"
           "  --port N      port to listen on with --host (default 7777)\n"
           "  --bind ADDR   address to listen on with --host (default 0.0.0.0, all interfaces;\n"
           "                use 127.0.0.1 when friends come in through a tunnel)\n"
           "  --join URL    join a friend's game with the address the host shares,\n"
           "                e.g. ws://192.168.1.20:7777/k7f3q9xa\n"
           "  --name NAME   your name, shown to your opponent (default PLAYER)\n";
}
