#include "net/RemoteSession.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

#include <ixwebsocket/IXWebSocket.h>

#include "app/Options.h"
#include "game/FleetValidator.h"
#include "net/SafeText.h"

namespace {

constexpr std::size_t kMaxFleetSize = 100;

// Throws std::runtime_error unless the welcome describes a game this side can play:
// a board of a supported size, a sensible fleet, and the guest's own ships matching
// that fleet and lying validly on the board.
void checkWelcome(const protocol::Welcome &welcome) {
    auto invalid = [](const std::string &why) {
        throw std::runtime_error("the host sent an invalid game: " + why);
    };

    if (welcome.rows < kMinBoardSize || welcome.rows > kMaxBoardSize
        || welcome.cols < kMinBoardSize || welcome.cols > kMaxBoardSize)
        invalid("unsupported board size");

    int longest = std::max(welcome.rows, welcome.cols);
    if (welcome.fleet.empty() || welcome.fleet.size() > kMaxFleetSize)
        invalid("unsupported fleet size");
    for (int length : welcome.fleet)
        if (length < 1 || length > longest)
            invalid("unsupported ship length");

    // The guest's ships must be exactly the announced fleet...
    std::vector<int> announced = welcome.fleet;
    std::vector<int> mine;
    for (const Ship &ship : welcome.yourShips)
        mine.push_back(ship.size);
    std::sort(announced.begin(), announced.end());
    std::sort(mine.begin(), mine.end());
    if (announced != mine)
        invalid("your ships don't match the fleet");

    // ...on the board, without overlaps.
    try {
        validateBoard(Board(welcome.rows, welcome.cols, welcome.yourShips));
    } catch (const std::runtime_error &e) {
        invalid(e.what());
    }
}

bool sameShip(const Ship &a, const Ship &b) {
    return a.origin == b.origin && a.size == b.size && a.direction == b.direction;
}

}  // namespace

RemoteSession::RemoteSession(std::string url, std::string myName)
    : url_(std::move(url)), myName_(std::move(myName)), socket_(std::make_unique<ix::WebSocket>()) {}

RemoteSession::~RemoteSession() {
    send(protocol::Bye{"the guest left"});
    socket_->stop();
}

void RemoteSession::connect(std::chrono::milliseconds timeout) {
#ifndef IXWEBSOCKET_USE_TLS
    if (url_.rfind("wss://", 0) == 0)
        throw std::runtime_error("this build has no TLS support for wss:// addresses; install "
                                 "libssl-dev and rebuild, or use a ws:// address");
#endif

    // For wss:// addresses IXWebSocket checks the server's certificate against the
    // system's trusted CAs (its default TLS options). Keep it that way: turning the
    // check off would let anyone in between impersonate the host.
    socket_->setUrl(url_);
    socket_->disableAutomaticReconnection();
    socket_->disablePerMessageDeflate();
    socket_->setOnMessageCallback([this](const ix::WebSocketMessagePtr &msg) {
        switch (msg->type) {
            case ix::WebSocketMessageType::Open:
                inbound_.push({Inbound::Kind::Opened, ""});
                break;
            case ix::WebSocketMessageType::Message:
                if (!inbound_.push({Inbound::Kind::Message, msg->str})) {
                    overflowed_ = true;     // reported by the game thread
                    socket_->close();
                }
                break;
            case ix::WebSocketMessageType::Close:
                // The close reason is chosen by the remote side.
                inbound_.pushAlways({Inbound::Kind::Closed,
                                     safeText(msg->closeInfo.reason, kMaxNetworkMessage)});
                break;
            case ix::WebSocketMessageType::Error:
                inbound_.pushAlways({Inbound::Kind::Closed,
                                     safeText(msg->errorInfo.reason, kMaxNetworkMessage)});
                break;
            default:
                break;
        }
    });
    socket_->start();

    auto deadline = std::chrono::steady_clock::now() + timeout;
    while (true) {
        if (overflowed_)
            throw std::runtime_error("the host sent too many messages");

        auto left = deadline - std::chrono::steady_clock::now();
        std::optional<Inbound> inbound;
        if (left > std::chrono::steady_clock::duration::zero())
            inbound = inbound_.popFor(left);
        if (!inbound)
            throw std::runtime_error("no answer from " + url_);

        switch (inbound->kind) {
            case Inbound::Kind::Opened:
                send(protocol::Hello{protocol::kVersion, myName_});
                continue;
            case Inbound::Kind::Closed:
                throw std::runtime_error("could not connect to " + url_
                                         + (inbound->text.empty() ? "" : ": " + inbound->text));
            case Inbound::Kind::Message:
                break;
        }

        protocol::Message message;
        try {
            message = protocol::decode(inbound->text);
        } catch (const std::invalid_argument &e) {
            throw std::runtime_error(std::string("unexpected answer from the host: ") + e.what());
        }

        if (const auto *error = std::get_if<protocol::Error>(&message))
            throw std::runtime_error("the host refused: " + error->message);

        if (const auto *welcome = std::get_if<protocol::Welcome>(&message)) {
            if (welcome->version != protocol::kVersion)
                throw std::runtime_error("the host speaks protocol version "
                                         + std::to_string(welcome->version) + ", this game "
                                         + std::to_string(protocol::kVersion));
            checkWelcome(*welcome);
            opponentName_ = welcome->opponentName.empty() ? "HOST" : welcome->opponentName;
            myBoard_.emplace(welcome->rows, welcome->cols, welcome->yourShips);
            opponentGrid_.emplace(welcome->rows, welcome->cols, welcome->fleet);
            myTurn_ = welcome->yourTurn;
            return;
        }
        // Anything else before the welcome is ignored (the timeout still applies).
    }
}

void RemoteSession::fire(Cell cell) {
    if (!myTurn())
        throw std::invalid_argument("not your turn");
    if (!opponentGrid_->contains(cell))
        throw std::invalid_argument("cell is off the board");
    if (opponentGrid_->tried(cell))
        throw std::invalid_argument("cell already fired at");

    send(protocol::Fire{cell});
    awaitingResult_ = true;     // the result comes back as a shot message
    lastShot_ = cell;
}

std::optional<SessionEvent> RemoteSession::pollEvent() {
    checkOverflow();
    while (std::optional<Inbound> inbound = inbound_.tryPop())
        handle(*inbound);

    if (events_.empty())
        return std::nullopt;
    SessionEvent event = std::move(events_.front());
    events_.pop_front();
    return event;
}

SessionEvent RemoteSession::waitForEvent() {
    while (events_.empty()) {
        checkOverflow();
        if (over())
            throw std::logic_error("waitForEvent called with nothing to wait for");
        handle(inbound_.pop());
    }
    return *pollEvent();
}

void RemoteSession::handle(const Inbound &inbound) {
    if (inbound.kind == Inbound::Kind::Opened)
        return;

    if (inbound.kind == Inbound::Kind::Closed) {
        if (!over()) {
            opponentLeft_ = true;
            events_.push_back({SessionEvent::Kind::OpponentLeft, false, {}, ""});
        }
        return;
    }
    if (over())
        return;     // nothing more counts once the game has ended

    protocol::Message message;
    try {
        message = protocol::decode(inbound.text);
    } catch (const std::invalid_argument &e) {
        hostBrokeRules(std::string("bad message: ") + e.what());
        return;
    }

    if (const auto *shot = std::get_if<protocol::Shot>(&message)) {
        handleShot(*shot);
    } else if (const auto *error = std::get_if<protocol::Error>(&message)) {
        awaitingResult_ = false;    // our shot, if any, was refused; it's still our turn
        events_.push_back({SessionEvent::Kind::Error, false, {}, error->message});   // cleaned by decode
    } else if (std::holds_alternative<protocol::Bye>(message)) {
        handle({Inbound::Kind::Closed, ""});
    } else {
        hostBrokeRules("unexpected message");
    }
}

void RemoteSession::handleShot(const protocol::Shot &shot) {
    if (shot.byYou)
        handleMyShot(shot.outcome);
    else
        handleHostShot(shot.outcome);
}

// The result of our own shot. We can't see the host's board, so we can only check
// that the claim is possible.
void RemoteSession::handleMyShot(const ShotOutcome &outcome) {
    if (!awaitingResult_ || outcome.cell != lastShot_)
        return hostBrokeRules("a result for a shot you didn't fire");

    if (outcome.sunk) {
        const Ship &sunk = *outcome.sunk;
        const std::vector<int> &afloat = opponentGrid_->remainingShips();
        if (outcome.result != ShotResult::Hit
            || std::find(afloat.begin(), afloat.end(), sunk.size) == afloat.end()
            || !opponentGrid_->contains(sunk.origin) || !opponentGrid_->contains(sunk.lastCell())
            || !sunk.occupies(outcome.cell))
            return hostBrokeRules("an impossible sunk ship");
        // Every other cell of the sunk ship must already be a hit of ours.
        for (Cell cell : sunk.cells())
            if (cell != outcome.cell && opponentGrid_->at(cell) != TrackingGrid::Mark::Hit)
                return hostBrokeRules("a ship sunk before it was hit everywhere");
    }

    opponentGrid_->record(outcome);
    if (outcome.gameOver != opponentGrid_->remainingShips().empty())
        return hostBrokeRules("a wrong game-over");

    awaitingResult_ = false;
    myTurn_ = false;
    events_.push_back({SessionEvent::Kind::ShotResolved, true, outcome, ""});
    if (outcome.gameOver) {
        won_ = true;
        events_.push_back({SessionEvent::Kind::GameOver, false, {}, ""});
    }
}

// The host's shot at our board: we know our board, so we work out the result
// ourselves and refuse any claim that doesn't match.
void RemoteSession::handleHostShot(const ShotOutcome &claimed) {
    if (myTurn_ || awaitingResult_)
        return hostBrokeRules("a shot out of turn");
    if (!myBoard_->contains(claimed.cell) || myBoard_->alreadyShot(claimed.cell))
        return hostBrokeRules("a shot off the board or at a cell already shot");

    ShotOutcome actual;
    actual.cell = claimed.cell;
    actual.result = myBoard_->fire(claimed.cell);
    if (const Ship *ship = myBoard_->shipAt(claimed.cell); ship && myBoard_->isSunk(*ship))
        actual.sunk = *ship;
    actual.gameOver = myBoard_->allSunk();

    bool sunkMatches = claimed.sunk.has_value() == actual.sunk.has_value()
                    && (!actual.sunk || sameShip(*claimed.sunk, *actual.sunk));
    if (claimed.result != actual.result || !sunkMatches || claimed.gameOver != actual.gameOver)
        return hostBrokeRules("a false result for a shot at your board");

    myTurn_ = true;
    events_.push_back({SessionEvent::Kind::ShotResolved, false, actual, ""});
    if (actual.gameOver) {
        won_ = false;
        events_.push_back({SessionEvent::Kind::GameOver, false, {}, ""});
    }
}

void RemoteSession::hostBrokeRules(const std::string &reason) {
    if (aborted_)
        return;
    aborted_ = true;
    events_.push_back({SessionEvent::Kind::Error, false, {}, "the host broke the rules: " + reason});
    socket_->close();
}

void RemoteSession::checkOverflow() {
    if (overflowed_ && !aborted_)
        hostBrokeRules("too many messages");
}

void RemoteSession::send(const protocol::Message &message) {
    socket_->send(protocol::encode(message));
}

std::optional<SessionEvent> RemoteSession::waitForEventFor(std::chrono::milliseconds timeout) {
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
