#include "app/Game.h"

#include <chrono>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <thread>
#include <utility>

#include <unistd.h>

#include "app/Command.h"
#include "game/Fleet.h"
#include "render/Views.h"

namespace {

constexpr auto kAiPause = std::chrono::milliseconds(700);

Player makePlayer(const std::string &name, const GameOptions &options, std::mt19937 &rng) {
    Board board(options.rows, options.cols);
    placeFleet(board, options.fleet, rng);
    return Player(name, std::move(board));
}

// Cell -> "C4", the way the player types it.
std::string cellName(Cell cell) {
    return std::string(1, static_cast<char>('A' + cell.y - 1)) + std::to_string(cell.x);
}

// "You: C4 HIT, sank cruiser1" / "Opponent: D7 MISS" / "Opponent: B2 HIT, sank your boat1"
std::string describe(const std::string &shooter, const ShotOutcome &outcome, const std::string &owner) {
    std::string text = shooter + ": " + cellName(outcome.cell)
                     + (outcome.result == ShotResult::Hit ? " HIT" : " MISS");
    if (outcome.sunk)
        text += ", sank " + owner + outcome.sunk->name;
    return text;
}

}  // namespace

Game::Game(const GameOptions &options)
    : layout_(Layout::forBoard(options.rows, options.cols)),
      rng_(options.seed ? *options.seed : std::random_device{}()),
      match_(makePlayer("PLAYER", options, rng_), makePlayer("OPPONENT", options, rng_), kYou),
      yourView_(options.rows, options.cols, options.fleet.lengths()),
      aiView_(options.rows, options.cols, options.fleet.lengths()),
      ai_(makeStrategy(options.ai)),
      opponentTitle_("OPPONENT (" + toString(options.ai) + ")"),
      pauseForAi_(isatty(STDIN_FILENO)) {}

int Game::run() {
    try {
        while (true) {
            if (!match_.over() && match_.turn() == kAi) {
                aiShot();
                continue;
            }

            std::string prompt = "cmd: ";
            if (match_.over())
                prompt = match_.winner() == kYou ? "You win! Type /exit: " : "You lose. Type /exit: ";

            std::optional<std::string> line = ask(prompt);
            if (!line)
                break;      // end of input

            Command command = parseCommand(*line);
            status_.clear();

            switch (command.kind) {
                case Command::Kind::Exit:
                    screen_.clear();
                    return EXIT_SUCCESS;
                case Command::Kind::Fire:
                    if (match_.over())
                        status_ = "the game is over";
                    else
                        yourShot(command.cell, command.text);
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

    screen_.clear();
    return EXIT_SUCCESS;
}

void Game::redraw() {
    screen_.clear();

    // When the game ends, reveal where the opponent's ships were.
    if (match_.over())
        drawBoard(screen_, match_.player(kAi).board(), opponentTitle_, layout_.opponent);
    else
        drawTrackingGrid(screen_, yourView_, opponentTitle_, layout_.opponent);
    drawBoard(screen_, match_.player(kYou).board(), match_.player(kYou).name(), layout_.player);

    screen_.drawText(1, layout_.statusRow, status_);

    std::string cellRange = "A1-" + cellName({yourView_.cols(), yourView_.rows()});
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

void Game::yourShot(Cell cell, const std::string &typed) {
    if (!yourView_.contains(cell)) {
        status_ = "invalid coordinates: " + typed;
        return;
    }
    if (yourView_.tried(cell)) {
        status_ = "you already fired at " + cellName(cell);
        return;
    }

    ShotOutcome outcome = match_.fire(kYou, cell);
    yourView_.record(outcome);
    status_ = describe("You", outcome, "");
}

void Game::aiShot() {
    if (pauseForAi_) {
        redraw();
        screen_.drawText(1, layout_.promptRow, "Opponent is aiming...");
        screen_.flush();
        std::this_thread::sleep_for(kAiPause);
    }

    ShotOutcome outcome = match_.fire(kAi, ai_->nextShot(aiView_, rng_));
    aiView_.record(outcome);
    status_ += (status_.empty() ? "" : "    ") + describe("Opponent", outcome, "your ");
}
