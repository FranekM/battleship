#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "support/NetTestSupport.h"
#include "support/TestSupport.h"

// Who may join a HostSession, and what happens to guests that misbehave.
// Raw clients play strangers, old versions, silent and flooding guests.

using namespace std::chrono_literals;
using namespace test;
using Kind = SessionEvent::Kind;

TEST_CASE("a wrong join code is refused, and the friend can still join") {
    int port = 0;
    auto host = startHost(21, port);

    RemoteSession stranger(urlFor(port, "wrongcode"), "STRANGER");
    try {
        stranger.connect(5s);
        FAIL("a wrong join code was accepted");
    } catch (const std::runtime_error &e) {
        CHECK(std::string(e.what()).find("wrong join code") != std::string::npos);
    }

    auto guest = joinHost(*host, port);
    CHECK(host->opponentName() == "GUEST");
}

TEST_CASE("a connection from a web page is refused") {
    int port = 0;
    auto host = startHost(22, port);

    RawClient page(urlFor(port, host->joinCode()), {{"Origin", "https://evil.example"}});
    CHECK(page.next().find("web pages") != std::string::npos);
    CHECK(page.waitClosed());

    auto guest = joinHost(*host, port);
    CHECK(host->opponentName() == "GUEST");
}

TEST_CASE("a guest with another protocol version is refused and doesn't keep the seat") {
    int port = 0;
    auto host = startHost(23, port);
    bool joined = false;
    std::thread waiter([&] { joined = host->waitForOpponent(10s); });

    {
        RawClient old(urlFor(port, host->joinCode()));
        REQUIRE(old.waitOpen());
        old.send(R"({"type":"hello","version":99,"name":"OLD"})");
        CHECK(old.next().find("version mismatch") != std::string::npos);
        CHECK(old.waitClosed());
    }

    RemoteSession guest(urlFor(port, host->joinCode()), "GUEST");
    guest.connect(10s);
    waiter.join();
    CHECK(joined);
}

TEST_CASE("a silent connection is closed and doesn't block the seat") {
    int port = 0;
    auto host = startHost(24, port, 300ms);
    bool joined = false;
    std::thread waiter([&] { joined = host->waitForOpponent(10s); });

    RawClient silent(urlFor(port, host->joinCode()));
    REQUIRE(silent.waitOpen());
    CHECK(silent.next().find("no hello") != std::string::npos);   // refused after ~300 ms
    CHECK(silent.waitClosed());

    RemoteSession guest(urlFor(port, host->joinCode()), "GUEST");
    guest.connect(10s);
    waiter.join();
    CHECK(joined);
}

TEST_CASE("a second guest is turned away") {
    Pair pair = connectPair(5);
    RemoteSession intruder(urlFor(pair.port, pair.host->joinCode()), "INTRUDER");
    CHECK_THROWS_AS(intruder.connect(5s), std::runtime_error);
}

TEST_CASE("escape codes in the guest's name never reach the host") {
    int port = 0;
    auto host = startHost(25, port);
    auto guest = joinHost(*host, port, "\x1b[31mEVIL\a");
    CHECK(host->opponentName() == "[31mEVIL");
}

TEST_CASE("a guest sending garbage is disconnected after a few invalid messages") {
    int port = 0;
    auto host = startHost(26, port);
    bool joined = false;
    std::thread waiter([&] { joined = host->waitForOpponent(10s); });

    RawClient rogue(urlFor(port, host->joinCode()));
    REQUIRE(rogue.waitOpen());
    rogue.send(R"({"type":"hello","version":1,"name":"ROGUE"})");
    CHECK(rogue.next().find("welcome") != std::string::npos);
    waiter.join();
    REQUIRE(joined);

    for (int i = 0; i < 5; ++i)
        rogue.send("garbage");

    SessionEvent event = host->waitForEvent();
    CHECK(event.kind == Kind::OpponentLeft);
    CHECK(host->over());
    CHECK(rogue.waitClosed());
}
