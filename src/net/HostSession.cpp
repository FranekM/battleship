#include "net/HostSession.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

#include <ixwebsocket/IXWebSocket.h>
#include <ixwebsocket/IXWebSocketServer.h>

#include "game/Fleet.h"

namespace {

using Clock = std::chrono::steady_clock;

int coinFlip(std::mt19937 &rng) {
    return std::uniform_int_distribution<int>(0, 1)(rng);
}

// 8 characters from 31 that can't be confused with each other (no 0/o, 1/l/i):
// about 40 bits. Drawn from std::random_device, never from the seeded generator,
// which --seed makes predictable.
std::string makeJoinCode() {
    static const std::string kAlphabet = "abcdefghjkmnpqrstuvwxyz23456789";
    std::random_device random;
    std::uniform_int_distribution<std::size_t> pick(0, kAlphabet.size() - 1);
    std::string code;
    for (int i = 0; i < 8; ++i)
        code += kAlphabet[pick(random)];
    return code;
}

bool fromWebPage(const std::string &origin) {
    return origin.rfind("http://", 0) == 0 || origin.rfind("https://", 0) == 0;
}

}  // namespace

HostSession::HostSession(const GameOptions &options, std::string myName,
                         std::chrono::milliseconds helloTimeout)
    : rng_(options.seed ? *options.seed : std::random_device{}()),
      match_(makeRandomMatch(myName, "GUEST", options.rows, options.cols, options.fleet,
                             coinFlip(rng_), rng_)),
      hostView_(options.rows, options.cols, options.fleet.lengths()),
      myName_(std::move(myName)),
      guestName_("GUEST"),
      fleet_(options.fleet),
      joinCode_(makeJoinCode()),
      helloTimeout_(helloTimeout),
      // Room for a few candidates plus one more to be told the game is full.
      server_(std::make_unique<ix::WebSocketServer>(options.port, options.bindAddress,
                                                    ix::SocketServer::kDefaultTcpBacklog,
                                                    kMaxCandidates + 1)) {
    server_->disablePerMessageDeflate();
    server_->setOnClientMessageCallback(
        [this](std::shared_ptr<ix::ConnectionState> connection, ix::WebSocket &socket,
               const ix::WebSocketMessagePtr &msg) {
            const std::string &id = connection->getId();

            switch (msg->type) {
                case ix::WebSocketMessageType::Open: {
                    auto origin = msg->openInfo.headers.find("Origin");
                    onOpen(id, socket, msg->openInfo.uri,
                           origin == msg->openInfo.headers.end() ? "" : origin->second);
                    break;
                }
                case ix::WebSocketMessageType::Message: {
                    bool known;
                    {
                        std::lock_guard<std::mutex> lock(connectionsMutex_);
                        known = connections_.count(id) > 0;
                    }
                    // A peer flooding faster than the game reads loses its connection.
                    if (known && !inbound_.push({Inbound::Kind::Message, id, msg->str}))
                        socket.close();
                    break;
                }
                case ix::WebSocketMessageType::Close: {
                    bool wasGuest;
                    {
                        std::lock_guard<std::mutex> lock(connectionsMutex_);
                        connections_.erase(id);
                        wasGuest = !guestId_.empty() && id == guestId_;
                        if (wasGuest)
                            guestId_.clear();
                    }
                    if (wasGuest)
                        inbound_.pushAlways({Inbound::Kind::Left, id, ""});
                    break;
                }
                default:
                    break;
            }
        });

    auto [ok, error] = server_->listen();
    if (!ok)
        throw std::runtime_error("cannot listen on " + options.bindAddress + ":"
                                 + std::to_string(options.port) + ": " + error);
    server_->start();
}

HostSession::~HostSession() {
    send(protocol::Bye{"the host left"});
    server_->stop();
}

// Runs on a network thread.
void HostSession::onOpen(const std::string &id, ix::WebSocket &socket, const std::string &uri,
                         const std::string &origin) {
    std::string refusal;
    {
        std::lock_guard<std::mutex> lock(connectionsMutex_);
        if (uri != "/" + joinCode_ && uri != "/" + joinCode_ + "/")
            refusal = "wrong join code";
        else if (fromWebPage(origin))
            refusal = "connections from web pages are not allowed";
        else if (started_ || connections_.size() >= kMaxCandidates)
            refusal = "this game is full";
        else
            connections_[id] = {&socket, Clock::now()};
    }

    // Outside the lock: socket calls may trigger callbacks of their own.
    if (!refusal.empty()) {
        socket.send(protocol::encode(protocol::Error{refusal}));
        socket.close();
    }
}

bool HostSession::waitForOpponent(std::optional<std::chrono::milliseconds> timeout) {
    auto deadline = Clock::now() + timeout.value_or(std::chrono::milliseconds(0));

    while (!started_) {
        refuseSilentCandidates();

        // Wake at least every second to close candidates that never say hello.
        auto wait = std::chrono::duration_cast<Clock::duration>(std::chrono::seconds(1));
        if (timeout) {
            auto left = deadline - Clock::now();
            if (left <= Clock::duration::zero())
                return false;
            wait = std::min(wait, left);
        }
        std::optional<Inbound> inbound = inbound_.popFor(wait);
        if (!inbound || inbound->kind == Inbound::Kind::Left)
            continue;

        protocol::Message message;
        try {
            message = protocol::decode(inbound->text);
        } catch (const std::invalid_argument &e) {
            refuse(inbound->connectionId, e.what());
            continue;
        }

        const auto *hello = std::get_if<protocol::Hello>(&message);
        if (!hello) {
            refuse(inbound->connectionId, "say hello first");
            continue;
        }
        if (hello->version != protocol::kVersion) {
            refuse(inbound->connectionId, "version mismatch: the host speaks protocol "
                                          + std::to_string(protocol::kVersion) + ", you speak "
                                          + std::to_string(hello->version));
            continue;
        }

        // The first valid hello takes the seat, if that connection is still open.
        {
            std::lock_guard<std::mutex> lock(connectionsMutex_);
            if (connections_.count(inbound->connectionId) == 0)
                continue;
            guestId_ = inbound->connectionId;
        }
        guestName_ = hello->name.empty() ? "GUEST" : hello->name;   // cleaned by decode

        protocol::Welcome welcome;
        welcome.opponentName = myName_;
        welcome.rows = hostView_.rows();
        welcome.cols = hostView_.cols();
        welcome.fleet = fleet_.lengths();
        welcome.yourShips = match_.player(kGuest).board().ships();
        welcome.yourTurn = match_.turn() == kGuest;
        send(welcome);
        started_ = true;
        refuseOtherCandidates();
    }
    return true;
}

std::optional<bool> HostSession::iWon() const {
    if (!match_.winner())
        return std::nullopt;
    return *match_.winner() == kHost;
}

const Board *HostSession::revealedOpponentBoard() const {
    return match_.over() ? &match_.player(kGuest).board() : nullptr;
}

void HostSession::fire(Cell cell) {
    if (!myTurn())
        throw std::invalid_argument("not your turn");
    ShotOutcome outcome = match_.fire(kHost, cell);
    hostView_.record(outcome);
    pushShot(true, outcome);
    send(protocol::Shot{false, outcome});
}

std::optional<SessionEvent> HostSession::pollEvent() {
    while (std::optional<Inbound> inbound = inbound_.tryPop())
        handle(*inbound);

    if (events_.empty())
        return std::nullopt;
    SessionEvent event = std::move(events_.front());
    events_.pop_front();
    return event;
}

SessionEvent HostSession::waitForEvent() {
    while (events_.empty()) {
        if (over())
            throw std::logic_error("waitForEvent called with nothing to wait for");
        handle(inbound_.pop());
    }
    return *pollEvent();
}

void HostSession::handle(const Inbound &inbound) {
    {
        std::lock_guard<std::mutex> lock(connectionsMutex_);
        bool fromGuest = inbound.connectionId == guestId_;
        // Left is pushed after guestId_ is cleared, so it is matched by kind alone.
        if (!fromGuest && inbound.kind != Inbound::Kind::Left)
            return;     // a refused candidate's last words
    }

    if (inbound.kind == Inbound::Kind::Left) {
        if (!over()) {
            opponentLeft_ = true;
            events_.push_back({SessionEvent::Kind::OpponentLeft, false, {}, ""});
        }
        return;
    }

    protocol::Message message;
    try {
        message = protocol::decode(inbound.text);
    } catch (const std::invalid_argument &e) {
        invalidFromGuest(e.what());
        return;
    }

    if (const auto *fire = std::get_if<protocol::Fire>(&message))
        guestFired(fire->cell);
    else if (std::holds_alternative<protocol::Bye>(message))
        handle({Inbound::Kind::Left, inbound.connectionId, ""});
    else if (std::holds_alternative<protocol::Hello>(message))
        invalidFromGuest("the game has already started");
    else
        invalidFromGuest("unexpected message");
}

void HostSession::guestFired(Cell cell) {
    ShotOutcome outcome;
    try {
        outcome = match_.fire(kGuest, cell);   // checks turn, bounds and repeats
    } catch (const std::invalid_argument &e) {
        invalidFromGuest(e.what());
        return;
    }
    pushShot(false, outcome);
    send(protocol::Shot{true, outcome});
}

// A well-behaved guest checks its shots before sending them, so invalid messages
// mean a broken or hostile client. After a few, it is disconnected; its Close
// callback then reports OpponentLeft.
void HostSession::invalidFromGuest(const std::string &reason) {
    std::string guest;
    {
        std::lock_guard<std::mutex> lock(connectionsMutex_);
        guest = guestId_;
    }
    if (++invalidMessages_ >= kMaxInvalidMessages)
        refuse(guest, "too many invalid messages");
    else
        sendTo(guest, protocol::Error{reason});
}

void HostSession::pushShot(bool byMe, const ShotOutcome &outcome) {
    events_.push_back({SessionEvent::Kind::ShotResolved, byMe, outcome, ""});
    if (outcome.gameOver)
        events_.push_back({SessionEvent::Kind::GameOver, false, {}, ""});
}

void HostSession::send(const protocol::Message &message) {
    std::lock_guard<std::mutex> lock(connectionsMutex_);
    auto it = connections_.find(guestId_);
    if (!guestId_.empty() && it != connections_.end())
        it->second.socket->send(protocol::encode(message));
}

void HostSession::sendTo(const std::string &id, const protocol::Message &message) {
    std::lock_guard<std::mutex> lock(connectionsMutex_);
    auto it = connections_.find(id);
    if (it != connections_.end())
        it->second.socket->send(protocol::encode(message));
}

void HostSession::refuse(const std::string &id, const std::string &reason) {
    std::lock_guard<std::mutex> lock(connectionsMutex_);
    auto it = connections_.find(id);
    if (it == connections_.end() || it->second.closing)
        return;
    it->second.closing = true;
    it->second.socket->send(protocol::encode(protocol::Error{reason}));
    it->second.socket->close();
}

void HostSession::refuseSilentCandidates() {
    std::vector<std::string> silent;
    {
        std::lock_guard<std::mutex> lock(connectionsMutex_);
        for (const auto &[id, connection] : connections_)
            if (id != guestId_ && Clock::now() - connection.openedAt > helloTimeout_)
                silent.push_back(id);
    }
    for (const std::string &id : silent)
        refuse(id, "no hello received in time");
}

void HostSession::refuseOtherCandidates() {
    std::vector<std::string> others;
    {
        std::lock_guard<std::mutex> lock(connectionsMutex_);
        for (const auto &[id, connection] : connections_)
            if (id != guestId_)
                others.push_back(id);
    }
    for (const std::string &id : others)
        refuse(id, "this game is full");
}

std::optional<SessionEvent> HostSession::waitForEventFor(std::chrono::milliseconds timeout) {
    auto deadline = std::chrono::steady_clock::now() + timeout;
    while (true) {
        if (std::optional<SessionEvent> event = pollEvent())
            return event;
        if (over())
            return std::nullopt;    // nothing more will come
        auto left = deadline - std::chrono::steady_clock::now();
        if (left <= std::chrono::steady_clock::duration::zero())
            return std::nullopt;
        if (std::optional<Inbound> inbound = inbound_.popFor(left))
            handle(*inbound);
    }
}
