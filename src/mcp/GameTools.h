#pragma once

#include <chrono>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "app/Session.h"

// The MCP tools that let a language model play Battleship as the guest in a game
// someone else hosts. All state lives in games keyed by an opaque game_id, which
// join_game returns and every other tool takes, because MCP itself is stateless.
//
// The model sees only what any player may see: its own board and the results of
// its own shots (the Session guarantees this).
class GameTools {
public:
    // Opens a session for join_game; throws std::runtime_error if joining fails.
    using SessionFactory =
        std::function<std::unique_ptr<Session>(const std::string &url, const std::string &name)>;

    struct Result {
        std::string text;
        bool isError = false;
    };

    // tools/call named a tool that doesn't exist (a protocol error, not a tool error).
    struct UnknownTool : std::invalid_argument {
        using std::invalid_argument::invalid_argument;
    };

    explicit GameTools(SessionFactory factory);
    ~GameTools();

    // The tool definitions for tools/list, in a fixed order.
    static nlohmann::json definitions();

    // Runs a tool. Bad arguments or game errors come back as a Result with
    // isError set, so the model can correct itself; throws UnknownTool otherwise.
    Result call(const std::string &name, const nlohmann::json &arguments);

    static constexpr int kMaxGames = 4;
    static constexpr int kDefaultWaitSeconds = 120;
    static constexpr int kMaxWaitSeconds = 600;
    static constexpr std::chrono::seconds kShotVerdictTimeout{10};

private:
    struct Game {
        std::unique_ptr<Session> session;
        std::deque<std::string> recent;     // the last few things that happened
    };

    Result joinGame(const nlohmann::json &arguments);
    Result getState(const nlohmann::json &arguments);
    Result fire(const nlohmann::json &arguments);
    Result waitForTurn(const nlohmann::json &arguments);
    Result leaveGame(const nlohmann::json &arguments);

    // The game named by arguments.game_id, or nullptr with `error` set.
    Game *findGame(const nlohmann::json &arguments, Result &error);

    // Describes an event, records it in the game's history and returns the text.
    std::string record(Game &game, const SessionEvent &event);
    std::vector<std::string> drainEvents(Game &game);
    std::string describeState(const Game &game) const;

    SessionFactory factory_;
    std::map<std::string, Game> games_;
};
