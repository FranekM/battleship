#include <chrono>
#include <iostream>
#include <memory>
#include <string>

#include "mcp/GameTools.h"
#include "mcp/McpServer.h"
#include "net/RemoteSession.h"

// battleship-mcp: an MCP server (stdio) that lets an AI assistant such as Claude
// Code join a Battleship game hosted with `battleship --host` and play it.
//
// stdout carries only MCP messages, one per line; nothing else may be printed there.
int main() {
    std::ios::sync_with_stdio(false);

    GameTools tools([](const std::string &url, const std::string &name) {
        auto session = std::make_unique<RemoteSession>(url, name);
        session->connect(std::chrono::seconds(15));
        return std::unique_ptr<Session>(std::move(session));
    });
    McpServer server(tools);

    std::string line;
    while (std::getline(std::cin, line)) {
        if (std::optional<std::string> reply = server.handleLine(line))
            std::cout << *reply << '\n' << std::flush;
    }
    return 0;   // the client closed stdin; leaving `tools` says goodbye to any host
}
