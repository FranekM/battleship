#pragma once

#include <chrono>
#include <deque>
#include <memory>
#include <random>

#include "ai/ShotStrategy.h"
#include "app/Options.h"
#include "app/Session.h"
#include "game/Match.h"
#include "game/TrackingGrid.h"

// A match against an AI opponent in this process. You are seat 0 and fire first.
class LocalSession : public Session {
public:
    // Places both fleets from the options; throws std::runtime_error if they don't fit.
    // thinkTime: how long the AI pauses before each shot, so a human can follow it.
    LocalSession(const GameOptions &options, std::chrono::milliseconds thinkTime);

    std::string opponentName() const override { return opponentName_; }
    const Board &myBoard() const override { return match_.player(kYou).board(); }
    const TrackingGrid &opponentGrid() const override { return yourView_; }

    bool myTurn() const override { return !match_.over() && match_.turn() == kYou; }
    bool over() const override { return match_.over(); }
    std::optional<bool> iWon() const override;
    const Board *revealedOpponentBoard() const override;

    void fire(Cell cell) override;
    std::optional<SessionEvent> pollEvent() override;
    SessionEvent waitForEvent() override;
    std::optional<SessionEvent> waitForEventFor(std::chrono::milliseconds timeout) override;

private:
    static constexpr int kYou = 0;
    static constexpr int kAi = 1;

    void pushShot(bool byMe, const ShotOutcome &outcome);

    std::mt19937 rng_;          // declared before match_: it is used to place the fleets
    Match match_;
    TrackingGrid yourView_;     // what you know about the AI's board
    TrackingGrid aiView_;       // what the AI knows about yours
    std::unique_ptr<ShotStrategy> ai_;
    std::string opponentName_;
    std::chrono::milliseconds thinkTime_;
    std::deque<SessionEvent> events_;
};
