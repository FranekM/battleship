#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

#include "app/LocalSession.h"
#include "mcp/GameTools.h"
#include "mcp/TextView.h"

// The tools driven against a local game with the AI, so no sockets are involved.

using nlohmann::json;

namespace {

GameTools localTools(unsigned seed = 1) {
    return GameTools([seed](const std::string &, const std::string &) {
        GameOptions options;
        options.seed = seed;
        options.ai = Difficulty::Easy;
        return std::unique_ptr<Session>(new LocalSession(options, std::chrono::milliseconds(0)));
    });
}

std::string join(GameTools &tools) {
    GameTools::Result result = tools.call("join_game", {{"url", "ws://local/game"}});
    REQUIRE_FALSE(result.isError);
    std::size_t at = result.text.find("game_id: ");
    REQUIRE(at != std::string::npos);
    return result.text.substr(at + 9, 14);
}

bool has(const GameTools::Result &result, const std::string &text) {
    return result.text.find(text) != std::string::npos;
}

}  // namespace

TEST_CASE("join_game returns a game id, the rules and the boards") {
    GameTools tools = localTools();
    GameTools::Result result = tools.call("join_game", {{"url", "ws://local/game"}, {"name", "Claude"}});
    REQUIRE_FALSE(result.isError);
    CHECK(has(result, "game_id: g-"));
    CHECK(has(result, "10 rows (A-J) x 10 columns (1-10)"));
    CHECK(has(result, "Fleet (ship lengths): 5 4 3 2 2"));
    CHECK(has(result, "YOUR TURN"));        // you fire first in a local game
}

TEST_CASE("join_game checks its arguments and reports join failures") {
    GameTools tools = localTools();
    CHECK(tools.call("join_game", json::object()).isError);
    CHECK(tools.call("join_game", {{"url", 42}}).isError);
    CHECK(tools.call("join_game", {{"url", "http://example.com"}}).isError);

    GameTools failing([](const std::string &, const std::string &) -> std::unique_ptr<Session> {
        throw std::runtime_error("the host refused: wrong join code");
    });
    GameTools::Result refused = failing.call("join_game", {{"url", "ws://x/bad"}});
    CHECK(refused.isError);
    CHECK(has(refused, "wrong join code"));
}

TEST_CASE("fire reports the shot and refuses bad cells") {
    GameTools tools = localTools();
    std::string id = join(tools);

    GameTools::Result shot = tools.call("fire", {{"game_id", id}, {"cell", "a1"}});
    REQUIRE_FALSE(shot.isError);
    CHECK(has(shot, "You fired at A1"));
    CHECK(has(shot, "OPPONENT'S TURN"));

    CHECK(has(tools.call("fire", {{"game_id", id}, {"cell", "B2"}}), "not your turn"));

    tools.call("wait_for_turn", {{"game_id", id}});
    CHECK(has(tools.call("fire", {{"game_id", id}, {"cell", "A1"}}), "already fired at A1"));
    CHECK(has(tools.call("fire", {{"game_id", id}, {"cell", "K1"}}), "off the board"));
    CHECK(has(tools.call("fire", {{"game_id", id}, {"cell", "fire!"}}), "is not a cell"));
    CHECK(tools.call("fire", {{"game_id", id}}).isError);
    CHECK(tools.call("fire", {{"game_id", "g-nope"}, {"cell", "B2"}}).isError);
}

TEST_CASE("wait_for_turn reports the opponent's shot and hands the turn back") {
    GameTools tools = localTools();
    std::string id = join(tools);
    tools.call("fire", {{"game_id", id}, {"cell", "E5"}});

    GameTools::Result waited = tools.call("wait_for_turn", {{"game_id", id}, {"timeout_seconds", 5}});
    REQUIRE_FALSE(waited.isError);
    CHECK(has(waited, "OPPONENT (easy) fired at "));
    CHECK(has(waited, "YOUR TURN"));

    // Waiting on your own turn returns straight away.
    CHECK(has(tools.call("wait_for_turn", {{"game_id", id}}), "YOUR TURN"));
    CHECK(tools.call("wait_for_turn", {{"game_id", id}, {"timeout_seconds", "soon"}}).isError);
}

TEST_CASE("a whole game can be played through the tools") {
    GameTools tools = localTools(3);
    std::string id = join(tools);

    int shots = 0;
    GameTools::Result last;
    for (int row = 1; row <= 10 && !has(last, "GAME OVER"); ++row) {
        for (int col = 1; col <= 10 && !has(last, "GAME OVER"); ++col) {
            last = tools.call("fire", {{"game_id", id}, {"cell", text_view::cellName({col, row})}});
            REQUIRE_FALSE(last.isError);
            ++shots;
            if (!has(last, "GAME OVER"))
                last = tools.call("wait_for_turn", {{"game_id", id}});
        }
    }
    CHECK(has(last, "GAME OVER"));
    CHECK((has(last, "you won!") || has(last, "you lost.")));
    CHECK(shots <= 100);
    CHECK(has(tools.call("fire", {{"game_id", id}, {"cell", "J10"}}), "game is over"));
}

TEST_CASE("leave_game closes the game; too many games are refused") {
    GameTools tools = localTools();
    std::string id = join(tools);
    CHECK(has(tools.call("leave_game", {{"game_id", id}}), "left the game"));
    CHECK(tools.call("get_state", {{"game_id", id}}).isError);

    for (int i = 0; i < GameTools::kMaxGames; ++i)
        join(tools);
    CHECK(has(tools.call("join_game", {{"url", "ws://local/one-more"}}), "too many games"));
}

TEST_CASE("unknown tools throw UnknownTool") {
    GameTools tools = localTools();
    CHECK_THROWS_AS(tools.call("teleport", json::object()), GameTools::UnknownTool);
}
