#pragma once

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

    // Redraws, shows the prompt and returns the next word typed ("q" on end of input).
    std::string ask(const std::string &prompt);
    void waitForConfirm();
    [[noreturn]] void showErrorAndExit(const std::string &message);

    // One method per command at the "cmd:" prompt.
    void fireCommand();
    void errorCommand();

    Screen screen_;
    Layout layout_;
    std::mt19937 rng_;      // declared before the players: it is used to build them
    Player player_;
    Player opponent_;
};
