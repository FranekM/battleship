#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "support/NetTestSupport.h"
#include "support/TestSupport.h"

// A RemoteSession facing a hostile host: a FakeHost sends impossible games,
// false shot results and escape codes, which the guest must refuse.

using namespace std::chrono_literals;
using namespace test;
using Kind = SessionEvent::Kind;

TEST_CASE("a guest refuses an impossible welcome instead of crashing") {
    const std::vector<std::string> badWelcomes = {
        // enormous board
        R"({"type":"welcome","version":1,"opponentName":"X","rows":100000,"cols":100000,
            "fleet":[2],"yourTurn":true,"yourShips":[{"name":"b","x":1,"y":1,"size":2,"dir":"H"}]})",
        // negative size
        R"({"type":"welcome","version":1,"opponentName":"X","rows":10,"cols":-3,
            "fleet":[2],"yourTurn":true,"yourShips":[{"name":"b","x":1,"y":1,"size":2,"dir":"H"}]})",
        // a ship of length 2^31 - 1
        R"({"type":"welcome","version":1,"opponentName":"X","rows":10,"cols":10,
            "fleet":[2147483647],"yourTurn":true,
            "yourShips":[{"name":"b","x":1,"y":1,"size":2147483647,"dir":"H"}]})",
        // overlapping ships
        R"({"type":"welcome","version":1,"opponentName":"X","rows":10,"cols":10,
            "fleet":[3,3],"yourTurn":true,"yourShips":[{"name":"a","x":1,"y":1,"size":3,"dir":"H"},
            {"name":"b","x":2,"y":1,"size":3,"dir":"V"}]})",
        // ships that don't match the fleet
        R"({"type":"welcome","version":1,"opponentName":"X","rows":10,"cols":10,
            "fleet":[5],"yourTurn":true,"yourShips":[{"name":"b","x":1,"y":1,"size":2,"dir":"H"}]})",
        // a ship off the board
        R"({"type":"welcome","version":1,"opponentName":"X","rows":10,"cols":10,
            "fleet":[3],"yourTurn":true,"yourShips":[{"name":"b","x":9,"y":1,"size":3,"dir":"H"}]})",
    };

    for (const std::string &welcome : badWelcomes) {
        FakeHost fake({welcome});
        RemoteSession guest(fake.url(), "GUEST");
        try {
            guest.connect(5s);
            FAIL("accepted: " << welcome);
        } catch (const std::runtime_error &e) {
            CHECK(std::string(e.what()).find("invalid game") != std::string::npos);
        }
    }
}

TEST_CASE("a guest checks the host's shots against its own board") {
    SECTION("a true miss is accepted") {
        FakeHost fake({kWelcome, hostShot(5, 5, false)});
        RemoteSession guest(fake.url(), "GUEST");
        guest.connect(5s);
        SessionEvent event = guest.waitForEvent();
        CHECK(event.kind == Kind::ShotResolved);
        CHECK(guest.myTurn());
        CHECK_FALSE(guest.over());
    }

    const std::vector<std::string> lies = {
        hostShot(11, 1, false),          // off the board
        hostShot(5, 5, true),            // a hit on open water
        hostShot(1, 1, false),           // a miss on the boat
        hostShot(1, 1, true, true),      // game over after one hit
    };
    for (const std::string &lie : lies) {
        FakeHost fake({kWelcome, lie});
        RemoteSession guest(fake.url(), "GUEST");
        guest.connect(5s);
        SessionEvent event = guest.waitForEvent();
        CHECK(event.kind == Kind::Error);
        CHECK(event.message.find("broke the rules") != std::string::npos);
        CHECK(guest.over());
        CHECK_FALSE(guest.iWon().has_value());
    }
}

TEST_CASE("a guest refuses shots out of turn and results for shots it didn't fire") {
    std::string myTurnWelcome = kWelcome;
    myTurnWelcome.replace(myTurnWelcome.find("\"yourTurn\":false"), 16, "\"yourTurn\":true");

    for (const std::string &bad : {
             hostShot(5, 5, false),     // the host fires on the guest's turn
             std::string(R"({"type":"shot","byYou":true,"cell":{"x":2,"y":2},"hit":false,"gameOver":false})"),
         }) {
        FakeHost fake({myTurnWelcome, bad});
        RemoteSession guest(fake.url(), "GUEST");
        guest.connect(5s);
        SessionEvent event = guest.waitForEvent();
        CHECK(event.kind == Kind::Error);
        CHECK(guest.over());
    }
}

TEST_CASE("escape codes from the host never reach the guest's screen") {
    std::string evil = kWelcome;
    evil.replace(evil.find("\"FAKE\""), 6, R"("\u001b]52;c;cGF5bG9hZA==\u0007FAKE")");
    FakeHost fake({evil, R"({"type":"error","message":"\u001b[2Jcleared"})"});

    RemoteSession guest(fake.url(), "GUEST");
    guest.connect(5s);
    CHECK(guest.opponentName() == "]52;c;cGF5bG9hZA");   // cleaned, then cut to 16

    SessionEvent event = guest.waitForEvent();
    CHECK(event.kind == Kind::Error);
    CHECK(event.message == "[2Jcleared");
}
