#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "support/NetTestSupport.h"
#include "support/TestSupport.h"

// Normal online play between a real host and guest on localhost.

using namespace std::chrono_literals;
using namespace test;
using Kind = SessionEvent::Kind;

TEST_CASE("the guest learns the board, its own fleet and the host's name") {
    Pair pair = connectPair(11);

    CHECK(pair.guest->opponentName() == "HOST");
    CHECK(pair.host->opponentName() == "GUEST");
    CHECK(pair.guest->opponentGrid().rows() == 10);
    CHECK(pair.guest->opponentGrid().remainingShips().size() == 5);
    CHECK(pair.guest->myBoard().ships().size() == 5);

    CHECK(pair.host->myTurn() != pair.guest->myTurn());     // exactly one side starts
    CHECK(pair.guest->revealedOpponentBoard() == nullptr);  // the host's ships stay hidden
    CHECK(pair.host->joinCode().size() == 8);
}

TEST_CASE("host and guest play a whole game and agree on every shot and the winner") {
    for (unsigned seed : {1u, 2u}) {
        Pair pair = connectPair(seed);
        HostSession &host = *pair.host;
        RemoteSession &guest = *pair.guest;
        int hostGameOvers = 0, guestGameOvers = 0;

        while (!host.over()) {
            if (host.myTurn()) {
                Cell cell = firstUntried(host.opponentGrid());
                host.fire(cell);
                std::optional<SessionEvent> mine = host.pollEvent();
                REQUIRE(mine.has_value());
                REQUIRE(mine->kind == Kind::ShotResolved);
                CHECK(mine->byMe);

                SessionEvent atGuest = guest.waitForEvent();
                REQUIRE(atGuest.kind == Kind::ShotResolved);
                CHECK_FALSE(atGuest.byMe);
                CHECK(atGuest.outcome.cell == cell);
                CHECK(atGuest.outcome.result == mine->outcome.result);
            } else {
                REQUIRE(guest.myTurn());
                Cell cell = firstUntried(guest.opponentGrid());
                guest.fire(cell);
                CHECK_FALSE(guest.myTurn());    // waiting for the host's verdict

                SessionEvent atHost = host.waitForEvent();
                REQUIRE(atHost.kind == Kind::ShotResolved);
                CHECK_FALSE(atHost.byMe);
                CHECK(atHost.outcome.cell == cell);

                SessionEvent back = guest.waitForEvent();
                REQUIRE(back.kind == Kind::ShotResolved);
                CHECK(back.byMe);
                CHECK(back.outcome.cell == cell);
                CHECK(back.outcome.result == atHost.outcome.result);
                CHECK(back.outcome.sunk.has_value() == atHost.outcome.sunk.has_value());
            }
            hostGameOvers += drainGameOvers(host);
            guestGameOvers += drainGameOvers(guest);
        }

        CHECK(hostGameOvers == 1);
        CHECK(guestGameOvers == 1);
        REQUIRE(guest.over());
        REQUIRE(host.iWon().has_value());
        REQUIRE(guest.iWon().has_value());
        CHECK(*host.iWon() != *guest.iWon());

        // The guest's board matches the one the host kept for it, shots included.
        const Board *guestBoardAtHost = host.revealedOpponentBoard();
        REQUIRE(guestBoardAtHost != nullptr);
        REQUIRE(guestBoardAtHost->ships().size() == guest.myBoard().ships().size());
        for (size_t i = 0; i < guest.myBoard().ships().size(); ++i)
            CHECK(guestBoardAtHost->ships()[i].origin == guest.myBoard().ships()[i].origin);
        CHECK(guestBoardAtHost->shots().size() == guest.myBoard().shots().size());
    }
}

TEST_CASE("the host is told when the guest leaves") {
    Pair pair = connectPair(3);
    pair.guest.reset();

    SessionEvent event = pair.host->waitForEvent();
    CHECK(event.kind == Kind::OpponentLeft);
    CHECK(pair.host->over());
    CHECK_FALSE(pair.host->iWon().has_value());
}

TEST_CASE("the guest is told when the host leaves") {
    Pair pair = connectPair(4);
    pair.host.reset();

    SessionEvent event = pair.guest->waitForEvent();
    CHECK(event.kind == Kind::OpponentLeft);
    CHECK(pair.guest->over());
}

TEST_CASE("joining where nobody is hosting fails cleanly") {
    int port = 0;
    { auto host = startHost(6, port); }   // find a free port, then close it again

    RemoteSession guest(urlFor(port, "whatever"), "LOST");
    CHECK_THROWS_AS(guest.connect(5s), std::runtime_error);
}

TEST_CASE("a wss:// address needs a build with TLS") {
#ifndef IXWEBSOCKET_USE_TLS
    RemoteSession guest("wss://example.invalid/code", "NOTLS");
    CHECK_THROWS_AS(guest.connect(1s), std::runtime_error);
#else
    SUCCEED("this build has TLS");
#endif
}
