#pragma once

#include <optional>
#include <random>
#include <string>

#include "app/Options.h"
#include "game/Player.h"
#include "render/Layout.h"
#include "render/Screen.h"

// Places both fleets, then runs the command loop until the user quits.
class Game {
public:
    // Throws std::runtime_error if the fleet doesn't fit on the board.
    explicit Game(const GameOptions &options);

    int run();

private:
    void redraw();

    // Redraws, shows the prompt and returns the line typed (nullopt at end of input).
    std::optional<std::string> ask(const std::string &prompt);
    [[noreturn]] void showErrorAndExit(const std::string &message);

    // Fires at the opponent's board and reports the result on the status line.
    void fireAt(Cell cell, const std::string &typed);

    Screen screen_;
    Layout layout_;
    std::mt19937 rng_;      // declared before the players: it is used to build them
    Player player_;
    Player opponent_;
    std::string status_;    // result of the last input, shown above the prompt
};
