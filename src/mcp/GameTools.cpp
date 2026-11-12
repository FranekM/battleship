#include "mcp/GameTools.h"

#include <algorithm>
#include <random>
#include <sstream>

#include "app/Command.h"
#include "mcp/TextView.h"
#include "net/SafeText.h"

using nlohmann::json;
using Kind = SessionEvent::Kind;

namespace {

constexpr std::size_t kRecentEvents = 6;

GameTools::Result failure(const std::string &text) {
    return {text, true};
}

// An opaque handle, e.g. "g-3f9a0c71d2e4". Not a secret: it only names a game
// inside this one server process.
std::string newGameId() {
    static std::mt19937 random(std::random_device{}());
    std::uniform_int_distribution<int> hex(0, 15);
    std::string id = "g-";
    for (int i = 0; i < 12; ++i)
        id += "0123456789abcdef"[hex(random)];
    return id;
}

std::string joinLengths(const std::vector<int> &lengths) {
    std::ostringstream out;
    for (std::size_t i = 0; i < lengths.size(); ++i)
        out << (i ? " " : "") << lengths[i];
    return lengths.empty() ? "none" : out.str();
}

// Optional string argument; returns false (with `error`) if present but not a string.
bool optionalString(const json &arguments, const char *key, std::string &value, GameTools::Result &error) {
    if (!arguments.contains(key))
        return true;
    if (!arguments[key].is_string()) {
        error = failure(std::string("'") + key + "' must be a string");
        return false;
    }
    value = arguments[key].get<std::string>();
    return true;
}

json schema(json properties, std::vector<std::string> required) {
    return {{"type", "object"},
            {"properties", std::move(properties)},
            {"required", std::move(required)},
            {"additionalProperties", false}};
}

const json kGameId = {{"type", "string"}, {"description", "The game_id returned by join_game."}};

}  // namespace

GameTools::GameTools(SessionFactory factory) : factory_(std::move(factory)) {}

// Leaving the map destroys each session, which says goodbye to its host.
GameTools::~GameTools() = default;

json GameTools::definitions() {
    return json::array({
        {{"name", "join_game"},
         {"title", "Join a Battleship game"},
         {"description",
          "Join a Battleship game that a human is hosting, as their opponent. The host gives you "
          "the join address (ws://... or wss://..., ending in the join code). Returns a game_id "
          "to pass to every other tool, the rules of this game and the boards."},
         {"inputSchema",
          schema({{"url", {{"type", "string"},
                           {"description", "Join address from the host, e.g. ws://127.0.0.1:7777/k7f3q9xa"}}},
                  {"name", {{"type", "string"},
                            {"description", "Your name, shown to your opponent (default \"Claude\", up to 16 characters)."}}}},
                 {"url"})}},
        {{"name", "get_state"},
         {"title", "Show the game"},
         {"description",
          "Show both boards, whose turn it is, which ships are still afloat and what happened "
          "recently. Use it if you are unsure of the situation."},
         {"inputSchema", schema({{"game_id", kGameId}}, {"game_id"})}},
        {{"name", "fire"},
         {"title", "Fire at a cell"},
         {"description",
          "Fire at a cell of your opponent's board, on your turn. Cells are a row letter and a "
          "column number, e.g. \"B7\". Returns HIT or MISS (and any ship you sank) and the boards. "
          "After firing it is your opponent's turn: call wait_for_turn."},
         {"inputSchema",
          schema({{"game_id", kGameId},
                  {"cell", {{"type", "string"}, {"description", "Row letter then column number, e.g. \"B7\"."}}}},
                 {"game_id", "cell"})}},
        {{"name", "wait_for_turn"},
         {"title", "Wait for your turn"},
         {"description",
          "Wait while your opponent (a human) takes their shot. Returns when it is your turn again "
          "or the game ends, reporting their shot and the boards. If they take longer than "
          "timeout_seconds it says so; then just call wait_for_turn again."},
         {"inputSchema",
          schema({{"game_id", kGameId},
                  {"timeout_seconds", {{"type", "integer"},
                                       {"minimum", 1},
                                       {"maximum", kMaxWaitSeconds},
                                       {"description", "How long to wait at most (default 120)."}}}},
                 {"game_id"})}},
        {{"name", "leave_game"},
         {"title", "Leave the game"},
         {"description", "Leave a game (for example when it is over) and disconnect from the host."},
         {"inputSchema", schema({{"game_id", kGameId}}, {"game_id"})}},
    });
}

GameTools::Result GameTools::call(const std::string &name, const json &arguments) {
    try {
        if (name == "join_game")     return joinGame(arguments);
        if (name == "get_state")     return getState(arguments);
        if (name == "fire")          return fire(arguments);
        if (name == "wait_for_turn") return waitForTurn(arguments);
        if (name == "leave_game")    return leaveGame(arguments);
    } catch (const std::exception &e) {
        // Anything a session throws (a refused move, a broken connection) is a
        // tool error the model can read, not a crash.
        return failure(std::string("error: ") + safeText(e.what(), kMaxNetworkMessage));
    }
    throw UnknownTool("Unknown tool: " + safeText(name, 64));
}

GameTools::Result GameTools::joinGame(const json &arguments) {
    Result error;
    std::string url, name = "Claude";
    if (!arguments.contains("url"))
        return failure("'url' is required: the join address the host gave you");
    if (!optionalString(arguments, "url", url, error) || !optionalString(arguments, "name", name, error))
        return error;
    if (url.rfind("ws://", 0) != 0 && url.rfind("wss://", 0) != 0)
        return failure("'url' must start with ws:// or wss://, as the host printed it");
    name = safeText(name, kMaxNetworkName);
    if (name.empty())
        name = "Claude";
    if (games_.size() >= static_cast<std::size_t>(kMaxGames))
        return failure("too many games open; leave one with leave_game first");

    std::unique_ptr<Session> session;
    try {
        session = factory_(url, name);
    } catch (const std::exception &e) {
        return failure(std::string("could not join: ") + safeText(e.what(), kMaxNetworkMessage));
    }

    std::string id = newGameId();
    Game &game = games_[id];
    game.session = std::move(session);

    const TrackingGrid &grid = game.session->opponentGrid();
    std::ostringstream out;
    out << "Joined " << game.session->opponentName() << "'s game as " << name << ".\n"
        << "game_id: " << id << " (pass it to every other tool)\n"
        << "Board: " << grid.rows() << " rows (A-" << static_cast<char>('A' + grid.rows() - 1)
        << ") x " << grid.cols() << " columns (1-" << grid.cols() << "). "
        << "Fleet (ship lengths): " << joinLengths(grid.remainingShips()) << ".\n"
        << "Ships lie horizontally or vertically and never overlap. You and your opponent take "
           "turns, one shot each; sink every enemy ship to win.\n\n"
        << describeState(game);
    return {out.str()};
}

GameTools::Result GameTools::getState(const json &arguments) {
    Result error;
    Game *game = findGame(arguments, error);
    if (!game)
        return error;
    std::vector<std::string> news = drainEvents(*game);
    std::ostringstream out;
    for (const std::string &line : news)
        out << line << '\n';
    out << (news.empty() ? "" : "\n") << describeState(*game);
    return {out.str()};
}

GameTools::Result GameTools::fire(const json &arguments) {
    Result error;
    Game *game = findGame(arguments, error);
    if (!game)
        return error;
    Session &session = *game->session;

    std::string cellText;
    if (!arguments.contains("cell"))
        return failure("'cell' is required, e.g. \"B7\"");
    if (!optionalString(arguments, "cell", cellText, error))
        return error;

    drainEvents(*game);     // anything that happened meanwhile, e.g. the opponent leaving
    if (session.over())
        return failure("the game is over\n\n" + describeState(*game));
    if (!session.myTurn())
        return failure("it is not your turn; call wait_for_turn\n\n" + describeState(*game));

    Command command = parseCommand(cellText);
    const TrackingGrid &grid = session.opponentGrid();
    if (command.kind != Command::Kind::Fire)
        return failure("'" + safeText(cellText, 16) + "' is not a cell; use a row letter and a column number, e.g. \"B7\"");
    if (!grid.contains(command.cell))
        return failure(text_view::cellName(command.cell) + " is off the board (rows A-"
                       + std::string(1, static_cast<char>('A' + grid.rows() - 1)) + ", columns 1-"
                       + std::to_string(grid.cols()) + ")");
    if (grid.tried(command.cell))
        return failure("you already fired at " + text_view::cellName(command.cell) + "; pick another cell");

    session.fire(command.cell);

    // Wait for the verdict on this shot (immediate in a local game, a round trip
    // to the host otherwise).
    std::ostringstream out;
    bool resolved = false;
    auto deadline = std::chrono::steady_clock::now() + kShotVerdictTimeout;
    while (!resolved) {
        std::optional<SessionEvent> event = session.pollEvent();
        if (!event) {
            if (session.over())
                break;
            auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
            if (left.count() <= 0)
                break;
            event = session.waitForEventFor(left);
            if (!event)
                break;
        }
        out << record(*game, *event) << '\n';
        resolved = (event->kind == Kind::ShotResolved && event->byMe) || event->kind == Kind::Error;
    }
    if (!resolved && !session.over())
        out << "The host hasn't answered yet; call get_state in a moment.\n";

    out << '\n' << describeState(*game);
    return {out.str()};
}

GameTools::Result GameTools::waitForTurn(const json &arguments) {
    Result error;
    Game *game = findGame(arguments, error);
    if (!game)
        return error;
    Session &session = *game->session;

    int seconds = kDefaultWaitSeconds;
    if (arguments.contains("timeout_seconds")) {
        if (!arguments["timeout_seconds"].is_number_integer())
            return failure("'timeout_seconds' must be a whole number of seconds");
        seconds = std::clamp(arguments["timeout_seconds"].get<int>(), 1, kMaxWaitSeconds);
    }

    std::ostringstream out;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    bool timedOut = false;
    for (const std::string &line : drainEvents(*game))
        out << line << '\n';

    while (!session.over() && !session.myTurn()) {
        auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
        std::optional<SessionEvent> event;
        if (left.count() > 0)
            event = session.waitForEventFor(left);
        if (!event) {
            timedOut = true;
            break;
        }
        out << record(*game, *event) << '\n';
        for (const std::string &line : drainEvents(*game))
            out << line << '\n';
    }

    if (timedOut)
        out << "Still waiting for " << session.opponentName() << " to fire. Call wait_for_turn again.\n";
    out << '\n' << describeState(*game);
    return {out.str()};
}

GameTools::Result GameTools::leaveGame(const json &arguments) {
    Result error;
    if (!findGame(arguments, error))
        return error;
    games_.erase(arguments["game_id"].get<std::string>());
    return {"You left the game."};
}

GameTools::Game *GameTools::findGame(const json &arguments, Result &error) {
    if (!arguments.contains("game_id") || !arguments["game_id"].is_string()) {
        error = failure("'game_id' is required: the id join_game returned");
        return nullptr;
    }
    auto it = games_.find(arguments["game_id"].get<std::string>());
    if (it == games_.end()) {
        error = failure("no game with that game_id (it may have been left); join a game with join_game");
        return nullptr;
    }
    return &it->second;
}

std::string GameTools::record(Game &game, const SessionEvent &event) {
    const std::string opponent = game.session->opponentName();
    std::string text;
    switch (event.kind) {
        case Kind::ShotResolved: {
            const ShotOutcome &o = event.outcome;
            std::string hit = o.result == ShotResult::Hit ? "HIT" : "MISS";
            if (event.byMe)
                text = "You fired at " + text_view::cellName(o.cell) + ": " + hit
                     + (o.sunk ? ", you sank their " + o.sunk->name : "") + ".";
            else
                text = opponent + " fired at " + text_view::cellName(o.cell) + ": " + hit
                     + (o.sunk ? ", they sank your " + o.sunk->name : "") + ".";
            break;
        }
        case Kind::GameOver:
            text = "The game is over.";
            break;
        case Kind::OpponentLeft:
            text = opponent + " left the game.";
            break;
        case Kind::Error:
            text = "Problem: " + event.message;     // already cleaned by the session
            break;
    }
    game.recent.push_back(text);
    while (game.recent.size() > kRecentEvents)
        game.recent.pop_front();
    return text;
}

std::vector<std::string> GameTools::drainEvents(Game &game) {
    std::vector<std::string> lines;
    while (std::optional<SessionEvent> event = game.session->pollEvent())
        lines.push_back(record(game, *event));
    return lines;
}

std::string GameTools::describeState(const Game &game) const {
    const Session &session = *game.session;
    const Board &mine = session.myBoard();
    int afloat = static_cast<int>(std::count_if(mine.ships().begin(), mine.ships().end(),
                                                [&](const Ship &ship) { return !mine.isSunk(ship); }));

    std::ostringstream out;
    out << "Your shots at " << session.opponentName() << "'s board:  . unknown  o miss  X hit  # sunk\n"
        << text_view::trackingGrid(session.opponentGrid()) << '\n'
        << "Your board:  S ship  X your ship hit  # your ship sunk  o their miss  . water\n"
        << text_view::ownBoard(mine) << '\n'
        << "Enemy ships still afloat (lengths): " << joinLengths(session.opponentGrid().remainingShips())
        << ". Your ships afloat: " << afloat << " of " << mine.ships().size() << ".\n";

    if (!game.recent.empty()) {
        out << "Recently:";
        for (const std::string &line : game.recent)
            out << "\n  " << line;
        out << '\n';
    }

    if (session.over()) {
        std::optional<bool> won = session.iWon();
        out << (won ? (*won ? "GAME OVER: you won!" : "GAME OVER: you lost.") : "GAME OVER: the game ended without a winner.")
            << " Call leave_game when you are done.";
    } else if (session.myTurn()) {
        out << "YOUR TURN: call fire with a cell you haven't tried, e.g. \"B7\".";
    } else {
        out << "OPPONENT'S TURN: call wait_for_turn.";
    }
    return out.str();
}
