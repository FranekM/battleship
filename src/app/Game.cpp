#include "app/Game.h"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <utility>

#include "app/Command.h"
#include "game/Fleet.h"
#include "render/Views.h"

namespace {

Player makePlayer(const std::string &name, const GameOptions &options, std::mt19937 &rng) {
    Board board(options.rows, options.cols);
    placeFleet(board, options.fleet, rng);
    return Player(name, std::move(board));
}

// Cell -> "C4", the way the player types it.
std::string cellName(Cell cell) {
    return std::string(1, static_cast<char>('A' + cell.y - 1)) + std::to_string(cell.x);
}

}  // namespace

Game::Game(const GameOptions &options)
    : layout_(Layout::forBoard(options.rows, options.cols)),
      rng_(options.seed ? *options.seed : std::random_device{}()),
      player_(makePlayer("PLAYER", options, rng_)),
      opponent_(makePlayer("OPPONENT", options, rng_)) {}

int Game::run() {
    try {
        while (std::optional<std::string> line = ask("cmd: ")) {
            Command command = parseCommand(*line);
            status_.clear();

            switch (command.kind) {
                case Command::Kind::Exit:
                    screen_.clear();
                    return EXIT_SUCCESS;
                case Command::Kind::Fire:
                    fireAt(command.cell, command.text);
                    break;
                case Command::Kind::Unknown:
                    status_ = "unknown command: " + command.text + " (use /exit)";
                    break;
                case Command::Kind::Invalid:
                    status_ = "type a cell like B7, or /exit";
                    break;
                case Command::Kind::Empty:
                    break;
            }
        }
    } catch (const std::exception &e) {
        showErrorAndExit(e.what());
    }

    screen_.clear();    // end of input
    return EXIT_SUCCESS;
}

void Game::redraw() {
    screen_.clear();
    drawBoard(screen_, opponent_.board(), opponent_.name(), layout_.opponent, /*showShips=*/false);
    drawBoard(screen_, player_.board(), player_.name(), layout_.player, /*showShips=*/true);

    screen_.drawText(1, layout_.statusRow, status_);

    const Board &board = opponent_.board();
    std::string cellRange = "A1-" + cellName({board.cols(), board.rows()});
    screen_.drawText(1, layout_.helpRow, cellRange + " - fire at a cell");
    screen_.drawText(1, layout_.helpRow + 1, "/exit (/quit, /q) - quit the game");

    screen_.flush();
}

std::optional<std::string> Game::ask(const std::string &prompt) {
    redraw();
    screen_.drawText(1, layout_.promptRow, prompt);
    screen_.flush();
    std::string line;
    if (!std::getline(std::cin, line))
        return std::nullopt;
    return line;
}

void Game::showErrorAndExit(const std::string &message) {
    int len = static_cast<int>(message.size());

    screen_.clear();
    screen_.setColor(Color::Red);
    screen_.drawTitledBox(4, 2, len + 10, 5, "ERROR");
    screen_.drawText(4 + (len + 10) / 2 - len / 2, 5, message);
    screen_.drawText(len + 3, 7, "exit with q");

    std::string answer;
    do {
        screen_.moveTo(1, 10);
    } while (std::cin >> answer && answer != "q");
    std::exit(EXIT_FAILURE);
}

void Game::fireAt(Cell cell, const std::string &typed) {
    Board &target = opponent_.board();
    if (!target.contains(cell)) {
        status_ = "invalid coordinates: " + typed;
        return;
    }

    ShotResult result = target.fire(cell);
    status_ = (result == ShotResult::Hit ? "HIT: " : "MISSED: ") + cellName(cell);
}
