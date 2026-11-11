#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include <unistd.h>

#include "app/Game.h"
#include "app/LocalSession.h"
#include "app/Options.h"
#include "net/HostSession.h"
#include "net/RemoteSession.h"

namespace {

std::unique_ptr<Session> hostGame(const GameOptions &options) {
    auto host = std::make_unique<HostSession>(options, options.name);
    std::string port = std::to_string(options.port);
    const std::string &code = host->joinCode();

    // The join code is the only thing keeping strangers out: share it only with the
    // friend you're playing.
    std::cout << "Hosting a " << options.rows << "x" << options.cols << " game on "
              << options.bindAddress << ":" << port << ". Join code: " << code << "\n\n";
    if (options.bindAddress != "127.0.0.1" && options.bindAddress != "localhost")
        std::cout << "A friend on the same network joins with:\n"
                  << "    battleship --join ws://<this computer's address>:" << port << "/" << code
                  << "\n\n";
    std::cout << "Over the internet, run in another terminal:\n"
              << "    cloudflared tunnel --url http://localhost:" << port << "\n"
              << "and your friend joins with the https address it prints, as\n"
              << "    battleship --join wss://<words>.trycloudflare.com/" << code << "\n"
              << "(for tunnel-only play, start with --bind 127.0.0.1)\n\n"
              << "Waiting for a friend to join... (Ctrl+C to cancel)" << std::endl;
    host->waitForOpponent();
    return host;
}

std::unique_ptr<Session> joinGame(const GameOptions &options) {
    auto guest = std::make_unique<RemoteSession>(options.joinUrl, options.name);
    std::cout << "Connecting to " << options.joinUrl << "..." << std::endl;
    guest->connect(std::chrono::seconds(15));
    return guest;
}

}  // namespace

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

    std::unique_ptr<Session> session;
    try {
        switch (options.mode) {
            case GameOptions::Mode::Local: {
                // The computer pauses before each shot so you can follow it, but not
                // when input is piped in (scripts and tests).
                auto thinkTime = isatty(STDIN_FILENO) ? std::chrono::milliseconds(700)
                                                      : std::chrono::milliseconds(0);
                session = std::make_unique<LocalSession>(options, thinkTime);
                break;
            }
            case GameOptions::Mode::Host:
                session = hostGame(options);
                break;
            case GameOptions::Mode::Join:
                session = joinGame(options);
                break;
        }
    } catch (const std::exception &e) {
        // Anything that goes wrong before the game starts, including a fleet that
        // doesn't fit and network refusals.
        std::cerr << "battleship: " << e.what() << "\n";
        return EXIT_FAILURE;
    }

    Game game(std::move(session));
    return game.run();
}
