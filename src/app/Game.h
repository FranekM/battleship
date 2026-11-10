#pragma once

#include <memory>
#include <optional>
#include <random>
#include <string>

#include "ai/ShotStrategy.h"
#include "app/Options.h"
#include "game/Match.h"
#include "game/TrackingGrid.h"
#include "render/Layout.h"
#include "render/Screen.h"

// A match against an AI opponent: places both fleets, then alternates your shots
// (typed at the prompt) with the AI's until one fleet is sunk.
class Game {
public:
    // Throws std::runtime_error if the fleet doesn't fit on the board.
    explicit Game(const GameOptions &options);

    int run();

private:
    static constexpr int kYou = 0;
    static constexpr int kAi = 1;

    void redraw();

    // Redraws, shows the prompt and returns the line typed (nullopt at end of input).
    std::optional<std::string> ask(const std::string &prompt);
    [[noreturn]] void showErrorAndExit(const std::string &message);

    void yourShot(Cell cell, const std::string &typed);
    void aiShot();

    Screen screen_;
    Layout layout_;
    std::mt19937 rng_;          // declared before match_: it is used to place the fleets
    Match match_;
    TrackingGrid yourView_;     // what you know about the AI's board
    TrackingGrid aiView_;       // what the AI knows about yours
    std::unique_ptr<ShotStrategy> ai_;
    std::string opponentTitle_;
    bool pauseForAi_;           // pause before the AI's shot so you can follow it
    std::string status_;        // results of the last round, shown above the prompt
};
