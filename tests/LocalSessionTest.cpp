#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <stdexcept>

#include "app/LocalSession.h"

using Kind = SessionEvent::Kind;

namespace {

LocalSession makeSession(unsigned seed, Difficulty ai = Difficulty::Normal) {
    GameOptions options;
    options.seed = seed;
    options.ai = ai;
    return LocalSession(options, std::chrono::milliseconds(0));
}

// The next untried cell of the opponent's grid, row by row.
Cell nextUntried(const TrackingGrid &grid) {
    for (int y = 1; y <= grid.rows(); ++y)
        for (int x = 1; x <= grid.cols(); ++x)
            if (!grid.tried({x, y}))
                return {x, y};
    throw std::logic_error("grid is full");
}

}  // namespace

TEST_CASE("a new session starts on your turn with nothing to report") {
    LocalSession session = makeSession(1);
    CHECK(session.myTurn());
    CHECK_FALSE(session.over());
    CHECK_FALSE(session.iWon().has_value());
    CHECK(session.revealedOpponentBoard() == nullptr);   // hidden until the end
    CHECK_FALSE(session.pollEvent().has_value());
    CHECK(session.myBoard().ships().size() == 5);
    CHECK(session.opponentName() == "OPPONENT (normal)");
}

TEST_CASE("your shot is reported, then the opponent's comes on waitForEvent") {
    LocalSession session = makeSession(2);
    session.fire({3, 4});

    std::optional<SessionEvent> mine = session.pollEvent();
    REQUIRE(mine.has_value());
    CHECK(mine->kind == Kind::ShotResolved);
    CHECK(mine->byMe);
    CHECK(mine->outcome.cell == Cell{3, 4});
    CHECK(session.opponentGrid().tried({3, 4}));

    CHECK_FALSE(session.myTurn());
    CHECK_FALSE(session.pollEvent().has_value());   // the AI shoots only when waited for

    SessionEvent theirs = session.waitForEvent();
    CHECK(theirs.kind == Kind::ShotResolved);
    CHECK_FALSE(theirs.byMe);
    CHECK(session.myBoard().alreadyShot(theirs.outcome.cell));
    CHECK(session.myTurn());
}

TEST_CASE("firing out of turn, twice at a cell or off the board is rejected") {
    LocalSession session = makeSession(3);
    session.fire({1, 1});
    CHECK_THROWS_AS(session.fire({2, 2}), std::invalid_argument);   // AI's turn now
    session.pollEvent();
    session.waitForEvent();

    CHECK_THROWS_AS(session.fire({1, 1}), std::invalid_argument);   // already tried
    CHECK_THROWS_AS(session.fire({11, 1}), std::invalid_argument);  // off the board
    CHECK(session.myTurn());
}

TEST_CASE("a full game through the session ends with GameOver and reveals the board") {
    for (Difficulty ai : {Difficulty::Easy, Difficulty::Hard}) {
        LocalSession session = makeSession(4, ai);
        int gameOverEvents = 0;

        while (!session.over()) {
            if (session.myTurn())
                session.fire(nextUntried(session.opponentGrid()));
            else
                if (session.waitForEvent().kind == Kind::GameOver) ++gameOverEvents;
            while (std::optional<SessionEvent> event = session.pollEvent())
                if (event->kind == Kind::GameOver) ++gameOverEvents;
        }

        CHECK(gameOverEvents == 1);
        REQUIRE(session.iWon().has_value());
        REQUIRE(session.revealedOpponentBoard() != nullptr);
        if (*session.iWon())
            CHECK(session.revealedOpponentBoard()->allSunk());
        else
            CHECK(session.myBoard().allSunk());
        CHECK_FALSE(session.myTurn());
        CHECK_THROWS_AS(session.waitForEvent(), std::logic_error);  // nothing left to wait for
    }
}
