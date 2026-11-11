#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <chrono>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <ixwebsocket/IXWebSocket.h>
#include <ixwebsocket/IXWebSocketServer.h>

#include "net/EventQueue.h"
#include "net/HostSession.h"
#include "net/RemoteSession.h"

// A real host and guest in one process, talking WebSocket over localhost, plus raw
// IXWebSocket clients and servers playing hostile peers.

using namespace std::chrono_literals;
using Kind = SessionEvent::Kind;

namespace {

int randomPort() {
    static std::mt19937 pick(std::random_device{}());
    return std::uniform_int_distribution<int>(20000, 40000)(pick);
}

std::unique_ptr<HostSession> startHost(unsigned seed, int &port,
                                       std::chrono::milliseconds helloTimeout = 10s) {
    GameOptions options;
    options.mode = GameOptions::Mode::Host;
    options.seed = seed;
    options.bindAddress = "127.0.0.1";
    for (int attempt = 0; attempt < 20; ++attempt) {
        options.port = randomPort();
        try {
            auto host = std::make_unique<HostSession>(options, "HOST", helloTimeout);
            port = options.port;
            return host;
        } catch (const std::runtime_error &) {
            // port taken; try another
        }
    }
    FAIL("no free port found");
    return nullptr;
}

std::string urlFor(int port, const std::string &code) {
    return "ws://127.0.0.1:" + std::to_string(port) + "/" + code;
}

// Joins a waiting host with a RemoteSession; returns it once welcomed.
std::unique_ptr<RemoteSession> joinHost(HostSession &host, int port, const std::string &name = "GUEST") {
    bool joined = false;
    std::thread waiter([&] { joined = host.waitForOpponent(10s); });

    auto guest = std::make_unique<RemoteSession>(urlFor(port, host.joinCode()), name);
    try {
        guest->connect(10s);
    } catch (...) {
        waiter.join();
        throw;
    }
    waiter.join();
    REQUIRE(joined);
    return guest;
}

struct Pair {
    int port = 0;
    std::unique_ptr<HostSession> host;
    std::unique_ptr<RemoteSession> guest;
};

Pair connectPair(unsigned seed) {
    Pair pair;
    pair.host = startHost(seed, pair.port);
    pair.guest = joinHost(*pair.host, pair.port);
    return pair;
}

Cell firstUntried(const TrackingGrid &grid) {
    for (int y = 1; y <= grid.rows(); ++y)
        for (int x = 1; x <= grid.cols(); ++x)
            if (!grid.tried({x, y}))
                return {x, y};
    throw std::logic_error("grid is full");
}

// Drains ready events, counting GameOver.
int drainGameOvers(Session &session) {
    int count = 0;
    while (std::optional<SessionEvent> event = session.pollEvent())
        if (event->kind == Kind::GameOver)
            ++count;
    return count;
}

// A bare WebSocket client: sends whatever it's told and records what comes back.
class RawClient {
public:
    explicit RawClient(const std::string &url, const ix::WebSocketHttpHeaders &headers = {}) {
        socket_.setUrl(url);
        socket_.setExtraHeaders(headers);
        socket_.disableAutomaticReconnection();
        socket_.disablePerMessageDeflate();
        socket_.setOnMessageCallback([this](const ix::WebSocketMessagePtr &msg) {
            if (msg->type == ix::WebSocketMessageType::Open)
                opened_ = true;
            else if (msg->type == ix::WebSocketMessageType::Message)
                received_.push(msg->str);
            else if (msg->type == ix::WebSocketMessageType::Close
                     || msg->type == ix::WebSocketMessageType::Error)
                closed_ = true;
        });
        socket_.start();
    }
    ~RawClient() { socket_.stop(); }

    bool waitOpen() { return waitFor(opened_); }
    bool waitClosed() { return waitFor(closed_); }
    void send(const std::string &text) { socket_.send(text); }

    // The next message from the host, or "" if none arrives in time.
    std::string next() { return received_.popFor(3s).value_or(""); }

private:
    static bool waitFor(const std::atomic<bool> &flag) {
        for (int i = 0; i < 100 && !flag; ++i)
            std::this_thread::sleep_for(30ms);
        return flag;
    }

    ix::WebSocket socket_;
    std::atomic<bool> opened_{false};
    std::atomic<bool> closed_{false};
    EventQueue<std::string> received_;
};

// A fake host: answers a guest's hello with scripted messages, then can send more.
class FakeHost {
public:
    explicit FakeHost(std::vector<std::string> replies) : replies_(std::move(replies)) {
        for (int attempt = 0; attempt < 20; ++attempt) {
            port_ = randomPort();
            server_ = std::make_unique<ix::WebSocketServer>(port_, "127.0.0.1");
            server_->disablePerMessageDeflate();
            server_->setOnClientMessageCallback(
                [this](std::shared_ptr<ix::ConnectionState>, ix::WebSocket &socket,
                       const ix::WebSocketMessagePtr &msg) {
                    if (msg->type == ix::WebSocketMessageType::Open)
                        socket_ = &socket;
                    else if (msg->type == ix::WebSocketMessageType::Message)
                        for (const std::string &reply : replies_)
                            socket.send(reply);
                    else if (msg->type == ix::WebSocketMessageType::Close)
                        socket_ = nullptr;
                });
            if (server_->listen().first) {
                server_->start();
                return;
            }
        }
        FAIL("no free port found");
    }
    ~FakeHost() { server_->stop(); }

    std::string url() const { return "ws://127.0.0.1:" + std::to_string(port_) + "/any"; }
    void send(const std::string &text) {
        if (ix::WebSocket *socket = socket_.load())
            socket->send(text);
    }

private:
    std::vector<std::string> replies_;
    int port_ = 0;
    std::unique_ptr<ix::WebSocketServer> server_;
    std::atomic<ix::WebSocket *> socket_{nullptr};
};

// A valid welcome for a 10x10 game: the guest has a boat at A1-A2 and a sub at C1-C3,
// and it's the host's turn.
const std::string kWelcome = R"({"type":"welcome","version":1,"opponentName":"FAKE","rows":10,
    "cols":10,"fleet":[3,2],"yourTurn":false,"yourShips":[
    {"name":"boat1","x":1,"y":1,"size":2,"dir":"H"},{"name":"sub1","x":1,"y":3,"size":3,"dir":"H"}]})";

std::string hostShot(int x, int y, bool hit, bool gameOver = false) {
    return R"({"type":"shot","byYou":false,"cell":{"x":)" + std::to_string(x) + R"(,"y":)"
         + std::to_string(y) + R"(},"hit":)" + (hit ? "true" : "false") + R"(,"gameOver":)"
         + (gameOver ? "true" : "false") + "}";
}

}  // namespace

// --- Normal play ---------------------------------------------------------------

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

// --- Who may join ----------------------------------------------------------------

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

// --- A hostile host --------------------------------------------------------------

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
