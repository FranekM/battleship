#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>

#include <unistd.h>

#include "app/Game.h"
#include "app/LocalSession.h"
#include "app/Options.h"

int main(int argc, char *argv[]) {
    GameOptions options;
    try {
        options = parseOptions(argc, argv);
    } catch (const std::invalid_argument &e) {
        std::cerr << "battleship: " << e.what() << "\n\n" << usage();
        return 2;
    }

    if (options.help) {
        std::cout << usage();
        return EXIT_SUCCESS;
    }

    // The AI pauses before each shot so you can follow it, but not when input is
    // piped in (scripts and tests).
    auto thinkTime = isatty(STDIN_FILENO) ? std::chrono::milliseconds(700)
                                          : std::chrono::milliseconds(0);

    std::unique_ptr<Session> session;
    try {
        session = std::make_unique<LocalSession>(options, thinkTime);
    } catch (const std::runtime_error &e) {
        std::cerr << "battleship: " << e.what() << "\n";
        return EXIT_FAILURE;
    }

    Game game(std::move(session));
    return game.run();
}
