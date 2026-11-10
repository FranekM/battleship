#include "app/Game.h"

#include <cctype>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <random>
#include <sstream>
#include <utility>

#include "game/Fleet.h"
#include "render/Views.h"

namespace {

Player makePlayer(const std::string &name, const GameOptions &options, std::mt19937 &rng) {
    Board board(options.rows, options.cols);
    placeFleet(board, options.fleet, rng);
    return Player(name, std::move(board));
}

// Row letter ("A", "b", ...) and column number ("1", "12", ...) -> Cell.
// Only checks the format; the caller checks that the cell is on the board.
std::optional<Cell> parseCell(const std::string &row, const std::string &col) {
    if (row.size() != 1 || !std::isalpha(static_cast<unsigned char>(row[0])))
        return std::nullopt;

    std::istringstream in(col);
    int x;
    char extra;
    if (!(in >> x) || in >> extra || x < 1)
        return std::nullopt;

    int y = std::toupper(static_cast<unsigned char>(row[0])) - 'A' + 1;
    return Cell{x, y};
}

}  // namespace

Game::Game(const GameOptions &options)
    : layout_(Layout::forBoard(options.rows, options.cols)),
      rng_(options.seed ? *options.seed : std::random_device{}()),
      player_(makePlayer("PLAYER", options, rng_)),
      opponent_(makePlayer("OPPONENT", options, rng_)) {}

int Game::run() {
    while (true) {
        std::string command = ask("cmd: ");
        if (command == "q")
            break;
        if (command == "fire")
            fireCommand();
        else if (command == "err")
            errorCommand();
    }

    screen_.clear();
    return EXIT_SUCCESS;
}

void Game::redraw() {
    screen_.clear();
    drawBoard(screen_, opponent_.board(), opponent_.name(), layout_.opponent, /*showShips=*/false);
    drawBoard(screen_, player_.board(), player_.name(), layout_.player, /*showShips=*/true);

    const char *help[] = {
        "fire - shoot at the opponent",
        "err - show error screen",
        "q - quit the game",
    };
    int row = layout_.helpRow;
    for (const char *line : help)
        screen_.drawText(1, row++, line);

    screen_.flush();
}

std::string Game::ask(const std::string &prompt) {
    redraw();
    screen_.drawText(1, layout_.promptRow, prompt);
    std::string answer;
    if (!(std::cin >> answer))
        return "q";
    return answer;
}

void Game::waitForConfirm() {
    std::string answer;
    do {
        screen_.drawText(1, layout_.promptRow, "q = OK: ");
    } while (std::cin >> answer && answer != "q");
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

void Game::fireCommand() {
    std::string row = ask("row: ");
    std::string col = ask("column: ");

    Board &target = opponent_.board();
    std::optional<Cell> cell = parseCell(row, col);

    std::string message;
    if (!cell || !target.contains(*cell)) {
        message = "invalid coordinates: " + row + " " + col;
    } else {
        ShotResult result = target.fire(*cell);
        redraw();   // show the new shot marker
        message = (result == ShotResult::Hit ? "HIT: " : "MISSED: ") + row + " " + std::to_string(cell->x);
    }

    screen_.drawText(1, layout_.statusRow, message);
    waitForConfirm();
}

void Game::errorCommand() {
    screen_.drawText(1, layout_.promptRow, "error info: ");
    std::string info;
    std::cin.ignore();
    std::getline(std::cin, info);
    showErrorAndExit(info);
}
