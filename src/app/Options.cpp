#include "app/Options.h"

#include <stdexcept>
#include <vector>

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

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--help" || arg == "-h") {
            options.help = true;
            continue;
        }

        if (arg.rfind("--", 0) != 0) {
            sizes.push_back(arg);
            continue;
        }

        if (i + 1 >= argc)
            throw std::invalid_argument(arg + " needs a value");
        std::string value = argv[++i];

        if (int *count = countFor(arg, options.fleet))
            *count = parseInRange(arg, value, 0, kMaxCount);
        else if (arg == "--ai") {
            std::optional<Difficulty> difficulty = parseDifficulty(value);
            if (!difficulty)
                throw std::invalid_argument("--ai must be easy, normal or hard, got '" + value + "'");
            options.ai = *difficulty;
        }
        else if (arg == "--seed")
            options.seed = static_cast<unsigned>(parseInRange(arg, value, 0, 2147483647L));
        else
            throw std::invalid_argument("unknown option " + arg);
    }

    if (sizes.size() == 2) {
        options.rows = parseInRange("ROWS", sizes[0], kMinBoardSize, kMaxBoardSize);
        options.cols = parseInRange("COLS", sizes[1], kMinBoardSize, kMaxBoardSize);
    } else if (!sizes.empty()) {
        throw std::invalid_argument("give both ROWS and COLS, or neither");
    }

    if (options.fleet.total() == 0)
        throw std::invalid_argument("the fleet needs at least one ship");

    return options;
}

std::string usage() {
    return "usage: battleship [ROWS COLS] [--boats N] [--subs N] [--cruisers N] [--carriers N]\n"
           "                  [--ai easy|normal|hard] [--seed N] [--help]\n"
           "\n"
           "  ROWS COLS     board size, each 5-26 (default 10 10)\n"
           "  --boats N     boats, length 2 (default 2)\n"
           "  --subs N      submarines, length 3 (default 1)\n"
           "  --cruisers N  cruisers, length 4 (default 1)\n"
           "  --carriers N  carriers, length 5 (default 1)\n"
           "  --ai LEVEL    opponent: easy, normal or hard (default normal)\n"
           "  --seed N      seed for ship placement and the opponent's shots, to replay a game\n";
}
