#include "support/NetTestSupport.h"

#include <catch2/catch_test_macros.hpp>

#include <random>
#include <stdexcept>
#include <thread>

using namespace std::chrono_literals;

namespace test {

namespace {

bool waitFor(const std::atomic<bool> &flag) {
    for (int i = 0; i < 100 && !flag; ++i)
        std::this_thread::sleep_for(30ms);
    return flag;
}

}  // namespace

int randomPort() {
    static std::mt19937 pick(std::random_device{}());
    return std::uniform_int_distribution<int>(20000, 40000)(pick);
}

std::unique_ptr<HostSession> startHost(unsigned seed, int &port,
                                       std::chrono::milliseconds helloTimeout) {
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

std::unique_ptr<RemoteSession> joinHost(HostSession &host, int port, const std::string &name) {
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

Pair connectPair(unsigned seed) {
    Pair pair;
    pair.host = startHost(seed, pair.port);
    pair.guest = joinHost(*pair.host, pair.port);
    return pair;
}

int drainGameOvers(Session &session) {
    int count = 0;
    while (std::optional<SessionEvent> event = session.pollEvent())
        if (event->kind == SessionEvent::Kind::GameOver)
            ++count;
    return count;
}

// --- RawClient ---------------------------------------------------------------

RawClient::RawClient(const std::string &url, const ix::WebSocketHttpHeaders &headers) {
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

RawClient::~RawClient() {
    socket_.stop();
}

bool RawClient::waitOpen() {
    return waitFor(opened_);
}

bool RawClient::waitClosed() {
    return waitFor(closed_);
}

void RawClient::send(const std::string &text) {
    socket_.send(text);
}

std::string RawClient::next() {
    return received_.popFor(3s).value_or("");
}

// --- FakeHost ----------------------------------------------------------------

FakeHost::FakeHost(std::vector<std::string> replies) : replies_(std::move(replies)) {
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

FakeHost::~FakeHost() {
    server_->stop();
}

std::string FakeHost::url() const {
    return "ws://127.0.0.1:" + std::to_string(port_) + "/any";
}

void FakeHost::send(const std::string &text) {
    if (ix::WebSocket *socket = socket_.load())
        socket->send(text);
}

// --- Scripted host messages ----------------------------------------------------

const std::string kWelcome = R"({"type":"welcome","version":1,"opponentName":"FAKE","rows":10,
    "cols":10,"fleet":[3,2],"yourTurn":false,"yourShips":[
    {"name":"boat1","x":1,"y":1,"size":2,"dir":"H"},{"name":"sub1","x":1,"y":3,"size":3,"dir":"H"}]})";

std::string hostShot(int x, int y, bool hit, bool gameOver) {
    return R"({"type":"shot","byYou":false,"cell":{"x":)" + std::to_string(x) + R"(,"y":)"
         + std::to_string(y) + R"(},"hit":)" + (hit ? "true" : "false") + R"(,"gameOver":)"
         + (gameOver ? "true" : "false") + "}";
}

}  // namespace test
