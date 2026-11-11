#include "net/Protocol.h"

#include <stdexcept>

#include <nlohmann/json.hpp>

#include "net/SafeText.h"

using nlohmann::json;

namespace protocol {
namespace {

// Every string from the network is cleaned on the way in, so nothing downstream
// (the terminal in particular) ever sees raw peer-controlled text.
std::string nameField(const json &j, const char *key) {
    return safeText(j.at(key).get<std::string>(), kMaxNetworkName);
}

std::string messageField(const json &j, const char *key) {
    return safeText(j.at(key).get<std::string>(), kMaxNetworkMessage);
}

json toJson(Cell cell) {
    return {{"x", cell.x}, {"y", cell.y}};
}

json toJson(const Ship &ship) {
    return {{"name", ship.name},
            {"x", ship.origin.x},
            {"y", ship.origin.y},
            {"size", ship.size},
            {"dir", ship.direction == Direction::Horizontal ? "H" : "V"}};
}

Cell cellFrom(const json &j) {
    return {j.at("x").get<int>(), j.at("y").get<int>()};
}

Ship shipFrom(const json &j) {
    std::string dir = j.at("dir").get<std::string>();
    if (dir != "H" && dir != "V")
        throw std::invalid_argument("bad ship direction '" + dir + "'");
    return {nameField(j, "name"),
            {j.at("x").get<int>(), j.at("y").get<int>()},
            j.at("size").get<int>(),
            dir == "H" ? Direction::Horizontal : Direction::Vertical};
}

struct Encoder {
    json operator()(const Hello &m) const {
        return {{"type", "hello"}, {"version", m.version}, {"name", m.name}};
    }
    json operator()(const Welcome &m) const {
        json ships = json::array();
        for (const Ship &ship : m.yourShips)
            ships.push_back(toJson(ship));
        return {{"type", "welcome"}, {"version", m.version}, {"opponentName", m.opponentName},
                {"rows", m.rows}, {"cols", m.cols}, {"fleet", m.fleet},
                {"yourShips", ships}, {"yourTurn", m.yourTurn}};
    }
    json operator()(const Fire &m) const {
        return {{"type", "fire"}, {"cell", toJson(m.cell)}};
    }
    json operator()(const Shot &m) const {
        json j = {{"type", "shot"},
                  {"byYou", m.byYou},
                  {"cell", toJson(m.outcome.cell)},
                  {"hit", m.outcome.result == ShotResult::Hit},
                  {"gameOver", m.outcome.gameOver}};
        if (m.outcome.sunk)
            j["sunk"] = toJson(*m.outcome.sunk);
        return j;
    }
    json operator()(const Error &m) const {
        return {{"type", "error"}, {"message", m.message}};
    }
    json operator()(const Bye &m) const {
        return {{"type", "bye"}, {"reason", m.reason}};
    }
};

Message decodeJson(const json &j) {
    std::string type = j.at("type").get<std::string>();

    if (type == "hello")
        return Hello{j.at("version").get<int>(), nameField(j, "name")};

    if (type == "welcome") {
        Welcome m;
        m.version = j.at("version").get<int>();
        m.opponentName = nameField(j, "opponentName");
        m.rows = j.at("rows").get<int>();
        m.cols = j.at("cols").get<int>();
        m.fleet = j.at("fleet").get<std::vector<int>>();
        for (const json &ship : j.at("yourShips"))
            m.yourShips.push_back(shipFrom(ship));
        m.yourTurn = j.at("yourTurn").get<bool>();
        return m;
    }

    if (type == "fire")
        return Fire{cellFrom(j.at("cell"))};

    if (type == "shot") {
        Shot m;
        m.byYou = j.at("byYou").get<bool>();
        m.outcome.cell = cellFrom(j.at("cell"));
        m.outcome.result = j.at("hit").get<bool>() ? ShotResult::Hit : ShotResult::Miss;
        m.outcome.gameOver = j.at("gameOver").get<bool>();
        if (j.contains("sunk"))
            m.outcome.sunk = shipFrom(j.at("sunk"));
        return m;
    }

    if (type == "error")
        return Error{messageField(j, "message")};

    if (type == "bye")
        return Bye{messageField(j, "reason")};

    throw std::invalid_argument("unknown message type '" + type + "'");
}

}  // namespace

std::string encode(const Message &message) {
    return std::visit(Encoder{}, message).dump();
}

Message decode(const std::string &text) {
    // Error texts can quote the peer's input (the JSON parser shows what it last
    // read; unknown types and directions are named), so they are cleaned too.
    try {
        json j = json::parse(text);
        if (!j.is_object())
            throw std::invalid_argument("message is not a JSON object");
        return decodeJson(j);
    } catch (const json::exception &e) {
        // Bad JSON, a missing field or a field of the wrong type.
        throw std::invalid_argument(safeText(std::string("malformed message: ") + e.what(),
                                             kMaxNetworkMessage));
    } catch (const std::invalid_argument &e) {
        throw std::invalid_argument(safeText(e.what(), kMaxNetworkMessage));
    }
}

}  // namespace protocol
