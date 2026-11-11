#pragma once

#include <memory>
#include <optional>
#include <string>

#include "app/Session.h"
#include "render/Layout.h"
#include "render/Screen.h"

// The terminal UI for one match: draws both boards, reads your shots and commands
// at the prompt, and reports what happens. Who the opponent is, and where the
// rules run, is the Session's business.
class Game {
public:
    explicit Game(std::unique_ptr<Session> session);

    int run();

private:
    void redraw();

    // Redraws, shows the prompt and returns the line typed (nullopt at end of input).
    std::optional<std::string> ask(const std::string &prompt);
    [[noreturn]] void showErrorAndExit(const std::string &message);

    void yourShot(Cell cell, const std::string &typed);
    void apply(const SessionEvent &event);
    std::string endPrompt() const;

    Screen screen_;
    std::unique_ptr<Session> session_;
    Layout layout_;
    std::string status_;        // results of the last round, shown above the prompt
};
