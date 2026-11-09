#include "app/Game.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "game/FleetValidator.h"
#include "io/FleetConfig.h"
#include "render/Layout.h"
#include "render/Views.h"

namespace {

Player loadPlayer(const std::string &name, const std::string &configPath) {
    Fleet fleet = fleet_config::load(configPath);
    std::map<Layer, Board> boards;
    for (Layer layer : kAllLayers)
        boards.emplace(layer, Board(layout::kBoardRows, layout::kBoardCols, fleet[layer]));
    return Player(name, std::move(boards));
}

std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::toupper(c); });
    return s;
}

// Row letter ("A", "b", ...) and column number ("1".."10") -> Cell.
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

int Game::run() {
    try {
        player_ = loadPlayer("PLAYER", "player1.txt");
        opponent_ = loadPlayer("OPPONENT", "player2.txt");
        validatePlayer(player_);
        validatePlayer(opponent_);
    } catch (const std::exception &e) {
        showErrorAndExit(e.what());
    }

    while (true) {
        std::string command = ask("cmd: ");
        if (command == "q")
            break;
        if (command == "fire")
            fireCommand();
        else if (command == "out")
            saveCommand();
        else if (command == "err")
            errorCommand();
    }

    screen_.clear();
    return EXIT_SUCCESS;
}

void Game::redraw() {
    screen_.clear();
    drawPlayer(screen_, player_, layout::kPlayerBoardsY, /*showShips=*/true);
    drawPlayer(screen_, opponent_, layout::kOpponentBoardsY, /*showShips=*/false);

    const char *help[] = {
        "fire - shoot at the opponent",
        "out - save positions",
        "err - show error screen",
        "q - quit the game",
    };
    int row = layout::kHelpRow;
    for (const char *line : help)
        screen_.drawText(1, row++, line);

    screen_.flush();
}

std::string Game::ask(const std::string &prompt) {
    redraw();
    screen_.drawText(1, layout::kPromptRow, prompt);
    std::string answer;
    if (!(std::cin >> answer))
        return "q";
    return answer;
}

void Game::waitForConfirm() {
    std::string answer;
    do {
        screen_.drawText(1, layout::kPromptRow, "q = OK: ");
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
    std::string boardName = ask("board: ");
    std::string row = ask("y: ");
    std::string col = ask("x: ");

    std::optional<Layer> layer = parseLayer(boardName);
    std::optional<Cell> cell = parseCell(row, col);

    std::string message;
    if (!layer) {
        message = "unknown board: " + toUpper(boardName) + " (use AIR, SEA or UNDER)";
    } else if (!cell || !opponent_.board(*layer).contains(*cell)) {
        message = "invalid coordinates: " + row + " " + col;
    } else {
        ShotResult result = opponent_.board(*layer).fire(*cell);
        redraw();   // show the new shot marker
        message = (result == ShotResult::Hit ? "HIT: " : "MISSED: ") + row + " " + std::to_string(cell->x);
    }

    screen_.drawText(1, layout::kStatusRow, message);
    waitForConfirm();
}

void Game::saveCommand() {
    std::string playerFile = ask("filename for player 1: ");
    std::string opponentFile = ask("filename for player 2: ");
    fleet_config::save(playerFile, player_);
    fleet_config::save(opponentFile, opponent_);
}

void Game::errorCommand() {
    screen_.drawText(1, layout::kPromptRow, "error info: ");
    std::string info;
    std::cin.ignore();
    std::getline(std::cin, info);
    showErrorAndExit(info);
}
