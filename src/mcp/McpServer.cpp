#include "mcp/McpServer.h"

#include <algorithm>

#include "net/SafeText.h"

using nlohmann::json;

namespace {

// JSON-RPC 2.0 error codes, and the MCP-specific ones from the 2026-07-28 spec.
constexpr int kParseError = -32700;
constexpr int kInvalidRequest = -32600;
constexpr int kMethodNotFound = -32601;
constexpr int kInvalidParams = -32602;
constexpr int kInternalError = -32603;
constexpr int kUnsupportedProtocolVersion = -32022;

const char *const kVersionKey = "io.modelcontextprotocol/protocolVersion";
const char *const kCapabilitiesKey = "io.modelcontextprotocol/clientCapabilities";

const json kServerInfo = {{"name", "battleship"}, {"version", "1.0.0"}};

json errorReply(const json &id, int code, const std::string &message, json data = nullptr) {
    json error = {{"code", code}, {"message", message}};
    if (!data.is_null())
        error["data"] = std::move(data);
    return {{"jsonrpc", "2.0"}, {"id", id}, {"error", std::move(error)}};
}

// Every result is a "complete" result and names this server (2026-07-28).
json resultReply(const json &id, json result) {
    result["resultType"] = "complete";
    result["_meta"]["io.modelcontextprotocol/serverInfo"] = kServerInfo;
    return {{"jsonrpc", "2.0"}, {"id", id}, {"result", std::move(result)}};
}

bool contains(const std::vector<std::string> &list, const std::string &value) {
    return std::find(list.begin(), list.end(), value) != list.end();
}

json allVersions() {
    json versions = json::array();
    for (const std::string &v : McpServer::modernVersions()) versions.push_back(v);
    for (const std::string &v : McpServer::legacyVersions()) versions.push_back(v);
    return versions;
}

}  // namespace

McpServer::McpServer(GameTools &tools) : tools_(tools) {}

const std::vector<std::string> &McpServer::modernVersions() {
    static const std::vector<std::string> versions = {"2026-07-28"};
    return versions;
}

const std::vector<std::string> &McpServer::legacyVersions() {
    static const std::vector<std::string> versions = {"2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05"};
    return versions;
}

const char *McpServer::instructions() {
    return "Battleship against a human. The human hosts the game and gives you a join address "
           "(ws://... or wss://...): call join_game with it and keep the game_id it returns. "
           "Then play in a loop: on your turn call fire with a cell such as \"B7\" (row letter, "
           "column number); then call wait_for_turn until it is your turn again. Each reply shows "
           "both boards and whose turn it is. Pick cells you haven't tried; after a HIT, try the "
           "cells next to it to find the rest of the ship. When the game is over, call leave_game.";
}

std::optional<std::string> McpServer::handleLine(const std::string &line) {
    if (line.find_first_not_of(" \t\r") == std::string::npos)
        return std::nullopt;    // blank line

    json reply;
    try {
        reply = handle(json::parse(line));
    } catch (const json::parse_error &) {
        reply = errorReply(nullptr, kParseError, "Parse error");
    } catch (const std::exception &e) {
        reply = errorReply(nullptr, kInternalError, std::string("Internal error: ") + e.what());
    }
    if (reply.is_null())
        return std::nullopt;
    // Replace (not throw on) invalid UTF-8, and keep everything on one line.
    return reply.dump(-1, ' ', false, json::error_handler_t::replace);
}

json McpServer::handle(const json &message) {
    if (!message.is_object())
        return errorReply(nullptr, kInvalidRequest, "Invalid Request: expected a JSON-RPC object");

    json id = message.contains("id") ? message["id"] : json();
    bool idValid = id.is_string() || id.is_number_integer();
    if (message.value("jsonrpc", "") != "2.0" || !message.contains("method") || !message["method"].is_string())
        return errorReply(idValid ? id : json(), kInvalidRequest, "Invalid Request");

    const std::string method = message["method"].get<std::string>();
    json params = message.contains("params") ? message["params"] : json::object();

    if (!message.contains("id"))
        return nullptr;     // a notification (initialized, cancelled, ...): never answered
    if (!idValid)
        return errorReply(nullptr, kInvalidRequest, "Invalid Request: id must be a string or an integer");
    if (!params.is_object())
        return errorReply(id, kInvalidParams, "Invalid params: expected an object");

    try {
        return dispatch(id, method, params);
    } catch (const std::exception &e) {
        return errorReply(id, kInternalError, std::string("Internal error: ") + safeText(e.what(), kMaxNetworkMessage));
    }
}

json McpServer::dispatch(const json &id, const std::string &method, const json &params) {
    // Legacy handshake: pick the client's version if we know it, else our newest legacy one.
    if (method == "initialize") {
        std::string requested = params.value("protocolVersion", "");
        std::string version = contains(legacyVersions(), requested) ? requested : legacyVersions().front();
        legacyInitialized_ = true;
        return resultReply(id, {{"protocolVersion", version},
                                {"capabilities", {{"tools", json::object()}}},
                                {"serverInfo", kServerInfo},
                                {"instructions", instructions()}});
    }

    // Modern requests declare their version and capabilities in _meta.
    const json meta = params.contains("_meta") && params["_meta"].is_object() ? params["_meta"] : json::object();
    if (meta.contains(kVersionKey)) {
        const json &version = meta[kVersionKey];
        if (!version.is_string() || !contains(modernVersions(), version.get<std::string>()))
            return errorReply(id, kUnsupportedProtocolVersion, "Unsupported protocol version",
                              {{"supported", allVersions()}, {"requested", version}});
        if (!meta.contains(kCapabilitiesKey) || !meta[kCapabilitiesKey].is_object())
            return errorReply(id, kInvalidParams,
                              std::string("Invalid params: _meta is missing ") + kCapabilitiesKey);
    } else if (!legacyInitialized_) {
        return errorReply(id, kInvalidParams,
                          "Invalid params: put the protocol version in _meta (this server speaks 2026-07-28) "
                          "or send initialize first (2025-11-25 and earlier)",
                          {{"supported", allVersions()}});
    }

    if (method == "server/discover")
        return resultReply(id, {{"supportedVersions", allVersions()},
                                {"capabilities", {{"tools", json::object()}}},
                                {"instructions", instructions()}});

    if (method == "ping")
        return resultReply(id, json::object());

    if (method == "tools/list")
        return resultReply(id, {{"tools", GameTools::definitions()}});

    if (method == "tools/call") {
        if (!params.contains("name") || !params["name"].is_string())
            return errorReply(id, kInvalidParams, "Invalid params: 'name' must be a string");
        json arguments = params.contains("arguments") ? params["arguments"] : json::object();
        if (!arguments.is_object())
            return errorReply(id, kInvalidParams, "Invalid params: 'arguments' must be an object");

        try {
            GameTools::Result result = tools_.call(params["name"].get<std::string>(), arguments);
            return resultReply(id, {{"content", json::array({{{"type", "text"}, {"text", result.text}}})},
                                    {"isError", result.isError}});
        } catch (const GameTools::UnknownTool &e) {
            return errorReply(id, kInvalidParams, e.what());
        }
    }

    return errorReply(id, kMethodNotFound, "Method not found: " + safeText(method, 64));
}
