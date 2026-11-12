#include "app/LocalSession.h"

#include <stdexcept>
#include <thread>
#include <utility>

#include "game/Fleet.h"

LocalSession::LocalSession(const GameOptions &options, std::chrono::milliseconds thinkTime)
    : rng_(options.seed ? *options.seed : std::random_device{}()),
      match_(makeRandomMatch("PLAYER", "OPPONENT", options.rows, options.cols, options.fleet,
                             kYou, rng_)),
      yourView_(options.rows, options.cols, options.fleet.lengths()),
      aiView_(options.rows, options.cols, options.fleet.lengths()),
      ai_(makeStrategy(options.ai)),
      opponentName_("OPPONENT (" + toString(options.ai) + ")"),
      thinkTime_(thinkTime) {}

std::optional<bool> LocalSession::iWon() const {
    if (!match_.winner())
        return std::nullopt;
    return *match_.winner() == kYou;
}

const Board *LocalSession::revealedOpponentBoard() const {
    return match_.over() ? &match_.player(kAi).board() : nullptr;
}

void LocalSession::fire(Cell cell) {
    if (!myTurn())
        throw std::invalid_argument("not your turn");
    ShotOutcome outcome = match_.fire(kYou, cell);
    yourView_.record(outcome);
    pushShot(true, outcome);
}

std::optional<SessionEvent> LocalSession::pollEvent() {
    if (events_.empty())
        return std::nullopt;
    SessionEvent event = std::move(events_.front());
    events_.pop_front();
    return event;
}

SessionEvent LocalSession::waitForEvent() {
    // Nothing queued: the only thing left to wait for is the AI's shot.
    if (events_.empty()) {
        if (match_.over() || match_.turn() != kAi)
            throw std::logic_error("waitForEvent called with nothing to wait for");

        std::this_thread::sleep_for(thinkTime_);
        ShotOutcome outcome = match_.fire(kAi, ai_->nextShot(aiView_, rng_));
        aiView_.record(outcome);
        pushShot(false, outcome);
    }
    return *pollEvent();
}

void LocalSession::pushShot(bool byMe, const ShotOutcome &outcome) {
    SessionEvent shot;
    shot.kind = SessionEvent::Kind::ShotResolved;
    shot.byMe = byMe;
    shot.outcome = outcome;
    events_.push_back(shot);

    if (outcome.gameOver) {
        SessionEvent end;
        end.kind = SessionEvent::Kind::GameOver;
        events_.push_back(end);
    }
}

std::optional<SessionEvent> LocalSession::waitForEventFor(std::chrono::milliseconds) {
    // The AI shoots as soon as it's asked to, so there is never anything to wait out.
    if (events_.empty() && (match_.over() || match_.turn() != kAi))
        return std::nullopt;
    return waitForEvent();
}
