#include "app/Game.h"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <utility>

#include "app/Command.h"
#include "render/Views.h"

namespace {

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

Game::Game(std::unique_ptr<Session> session)
    : session_(std::move(session)),
      layout_(Layout::forBoard(session_->myBoard().rows(), session_->myBoard().cols())) {}

int Game::run() {
    try {
        while (true) {
            // Show whatever has happened, and wait out the opponent's turn.
            while (std::optional<SessionEvent> event = session_->pollEvent())
                apply(*event);
            if (!session_->over() && !session_->myTurn()) {
                redraw();
                screen_.drawText(1, layout_.promptRow, "Opponent's turn...");
                screen_.flush();
                apply(session_->waitForEvent());
                continue;
            }

            std::optional<std::string> line = ask(session_->over() ? endPrompt() : "cmd: ");
            if (!line)
                break;      // end of input

            Command command = parseCommand(*line);
            status_.clear();

            switch (command.kind) {
                case Command::Kind::Exit:
                    screen_.clear();
                    return EXIT_SUCCESS;
                case Command::Kind::Fire:
                    if (session_->over())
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

    // When the game ends, reveal where the opponent's ships were, if the session knows.
    const Board *revealed = session_->revealedOpponentBoard();
    if (revealed)
        drawBoard(screen_, *revealed, session_->opponentName(), layout_.opponent);
    else
        drawTrackingGrid(screen_, session_->opponentGrid(), session_->opponentName(), layout_.opponent);
    drawBoard(screen_, session_->myBoard(), "PLAYER", layout_.player);

    screen_.drawText(1, layout_.statusRow, status_);

    const TrackingGrid &grid = session_->opponentGrid();
    std::string cellRange = "A1-" + cellName({grid.cols(), grid.rows()});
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
    const TrackingGrid &grid = session_->opponentGrid();
    if (!grid.contains(cell)) {
        status_ = "invalid coordinates: " + typed;
        return;
    }
    if (grid.tried(cell)) {
        status_ = "you already fired at " + cellName(cell);
        return;
    }
    session_->fire(cell);
}

void Game::apply(const SessionEvent &event) {
    auto append = [this](const std::string &text) {
        status_ += (status_.empty() ? "" : "    ") + text;
    };

    switch (event.kind) {
        case SessionEvent::Kind::ShotResolved:
            if (event.byMe)
                append(describe("You", event.outcome, ""));
            else
                append(describe("Opponent", event.outcome, "your "));
            break;
        case SessionEvent::Kind::GameOver:
            break;      // the prompt says who won
        case SessionEvent::Kind::OpponentLeft:
            append("your opponent left the game");
            break;
        case SessionEvent::Kind::Error:
            append("error: " + event.message);
            break;
    }
}

std::string Game::endPrompt() const {
    std::optional<bool> won = session_->iWon();
    if (!won)
        return "Game over. Type /exit: ";
    return *won ? "You win! Type /exit: " : "You lose. Type /exit: ";
}
