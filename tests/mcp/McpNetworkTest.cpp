#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <memory>
#include <string>
#include <thread>

#include <nlohmann/json.hpp>

#include "mcp/GameTools.h"
#include "mcp/TextView.h"
#include "support/NetTestSupport.h"
#include "support/TestSupport.h"

// The MCP tools as a real guest: GameTools with a RemoteSession, joining a HostSession
// over localhost, while the test plays the host's side.

using namespace std::chrono_literals;
using namespace test;
using nlohmann::json;

namespace {

GameTools networkTools() {
    return GameTools([](const std::string &url, const std::string &name) {
        auto session = std::make_unique<RemoteSession>(url, name);
        session->connect(10s);
        return std::unique_ptr<Session>(std::move(session));
    });
}

// join_game while the host waits for its guest, in parallel.
std::string joinHosted(GameTools &tools, HostSession &host, int port) {
    bool joined = false;
    std::thread waiter([&] { joined = host.waitForOpponent(10s); });
    GameTools::Result result = tools.call("join_game", {{"url", urlFor(port, host.joinCode())}, {"name", "Claude"}});
    waiter.join();
    REQUIRE_FALSE(result.isError);
    REQUIRE(joined);
    return result.text.substr(result.text.find("game_id: ") + 9, 14);
}

bool has(const GameTools::Result &result, const std::string &text) {
    return result.text.find(text) != std::string::npos;
}

}  // namespace

TEST_CASE("the MCP guest joins a hosted game and trades shots with the host") {
    int port = 0;
    auto host = startHost(31, port);
    GameTools tools = networkTools();
    std::string id = joinHosted(tools, *host, port);
    CHECK(host->opponentName() == "Claude");

    int guestShots = 0;
    for (int round = 0; round < 4; ++round) {
        if (host->myTurn()) {
            Cell cell = firstUntried(host->opponentGrid());
            host->fire(cell);
            drainGameOvers(*host);
            GameTools::Result waited = tools.call("wait_for_turn", {{"game_id", id}, {"timeout_seconds", 5}});
            REQUIRE_FALSE(waited.isError);
            CHECK(has(waited, "HOST fired at " + text_view::cellName(cell)));
            CHECK(has(waited, "YOUR TURN"));
        } else {
            // The guest fires along row A; the host's session receives the shot meanwhile.
            std::string target = text_view::cellName({++guestShots, 1});
            std::thread hostSide([&] { host->waitForEvent(); });
            GameTools::Result shot = tools.call("fire", {{"game_id", id}, {"cell", target}});
            hostSide.join();
            REQUIRE_FALSE(shot.isError);
            CHECK(has(shot, "You fired at " + target));
            CHECK(has(shot, "OPPONENT'S TURN"));
        }
    }
    CHECK(guestShots >= 1);
}

TEST_CASE("wait_for_turn gives up politely when the host takes too long") {
    int port = 0;
    auto host = startHost(32, port);
    GameTools tools = networkTools();
    std::string id = joinHosted(tools, *host, port);

    if (!host->myTurn()) {
        // Make it the host's turn: the guest fires once.
        std::thread hostSide([&] { host->waitForEvent(); });
        tools.call("fire", {{"game_id", id}, {"cell", "A1"}});
        hostSide.join();
    }

    auto start = std::chrono::steady_clock::now();
    GameTools::Result waited = tools.call("wait_for_turn", {{"game_id", id}, {"timeout_seconds", 1}});
    auto took = std::chrono::steady_clock::now() - start;
    CHECK_FALSE(waited.isError);
    CHECK(has(waited, "Still waiting for HOST"));
    CHECK(took >= 900ms);
    CHECK(took < 5s);
}

TEST_CASE("the MCP guest is told when the host leaves") {
    int port = 0;
    auto host = startHost(33, port);
    GameTools tools = networkTools();
    std::string id = joinHosted(tools, *host, port);

    host.reset();
    std::this_thread::sleep_for(300ms);
    GameTools::Result state = tools.call("get_state", {{"game_id", id}});
    CHECK(has(state, "HOST left the game"));
    CHECK(has(state, "GAME OVER"));
}

TEST_CASE("join_game reports a wrong join code") {
    int port = 0;
    auto host = startHost(34, port);
    GameTools tools = networkTools();
    GameTools::Result result = tools.call("join_game", {{"url", urlFor(port, "wrongcode")}});
    CHECK(result.isError);
    CHECK(has(result, "wrong join code"));
}
