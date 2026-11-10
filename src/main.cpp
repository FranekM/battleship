#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "app/Game.h"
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

    try {
        Game game(options);
        return game.run();
    } catch (const std::runtime_error &e) {
        std::cerr << "battleship: " << e.what() << "\n";
        return EXIT_FAILURE;
    }
}
