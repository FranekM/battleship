#pragma once

#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "mcp/GameTools.h"

// The Model Context Protocol over stdio: one JSON-RPC 2.0 message per line.
//
// Dual-era, as the 2026-07-28 specification describes:
//  - modern clients put the protocol version and their capabilities in each
//    request's params._meta and may call server/discover;
//  - legacy clients (protocol 2025-11-25 and earlier) open with initialize, after
//    which their requests carry no _meta.
// Only tools are offered. Requests are handled one at a time.
class McpServer {
public:
    explicit McpServer(GameTools &tools);

    // Handles one line from the client. Returns the reply line, or nullopt for
    // notifications (which get no reply). The reply never contains a newline.
    std::optional<std::string> handleLine(const std::string &line);

    static const std::vector<std::string> &modernVersions();    // per-request _meta
    static const std::vector<std::string> &legacyVersions();    // initialize handshake
    static const char *instructions();

private:
    nlohmann::json handle(const nlohmann::json &message);
    nlohmann::json dispatch(const nlohmann::json &id, const std::string &method, const nlohmann::json &params);

    GameTools &tools_;
    bool legacyInitialized_ = false;
};
