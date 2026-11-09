#pragma once

#include <string>

#include "game/Player.h"
#include "render/Screen.h"

// Loads both fleets, then runs the command loop until the user quits.
class Game {
public:
    int run();

private:
    void redraw();

    // Redraws, shows the prompt and returns the next word typed ("q" on end of input).
    std::string ask(const std::string &prompt);
    void waitForConfirm();
    [[noreturn]] void showErrorAndExit(const std::string &message);

    // One method per command at the "cmd:" prompt.
    void fireCommand();
    void saveCommand();
    void errorCommand();

    Screen screen_;
    Player player_;
    Player opponent_;
};
