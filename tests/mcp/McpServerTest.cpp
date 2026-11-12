#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <memory>
#include <string>

#include <nlohmann/json.hpp>

#include "app/LocalSession.h"
#include "mcp/McpServer.h"

using nlohmann::json;

namespace {

const json kModernMeta = {{"io.modelcontextprotocol/protocolVersion", "2026-07-28"},
                          {"io.modelcontextprotocol/clientCapabilities", json::object()},
                          {"io.modelcontextprotocol/clientInfo", {{"name", "test"}, {"version", "1"}}}};

// A server whose join_game opens a local game against the AI.
struct Fixture {
    GameTools tools{[](const std::string &, const std::string &) {
        GameOptions options;
        options.seed = 1;
        return std::unique_ptr<Session>(new LocalSession(options, std::chrono::milliseconds(0)));
    }};
    McpServer server{tools};

    json send(const json &message) {
        std::optional<std::string> reply = server.handleLine(message.dump());
        REQUIRE(reply.has_value());
        CHECK(reply->find('\n') == std::string::npos);     // one message per line
        return json::parse(*reply);
    }

    json request(int id, const std::string &method, json params = json::object()) {
        params["_meta"] = kModernMeta;
        return send({{"jsonrpc", "2.0"}, {"id", id}, {"method", method}, {"params", params}});
    }
};

}  // namespace

TEST_CASE("server/discover lists versions, the tools capability and instructions") {
    Fixture f;
    json reply = f.request(1, "server/discover");
    REQUIRE(reply.contains("result"));
    const json &result = reply["result"];
    CHECK(reply["id"] == 1);
    CHECK(result["resultType"] == "complete");
    CHECK(result["supportedVersions"][0] == "2026-07-28");
    CHECK(result["capabilities"].contains("tools"));
    CHECK(result["instructions"].get<std::string>().find("join_game") != std::string::npos);
    CHECK(result["_meta"]["io.modelcontextprotocol/serverInfo"]["name"] == "battleship");
}

TEST_CASE("legacy clients get an initialize handshake") {
    Fixture f;

    // Before initialize, a request without _meta is refused.
    json early = f.send({{"jsonrpc", "2.0"}, {"id", 1}, {"method", "tools/list"}});
    CHECK(early["error"]["code"] == -32602);

    json init = f.send({{"jsonrpc", "2.0"}, {"id", 2}, {"method", "initialize"},
                        {"params", {{"protocolVersion", "2025-06-18"}, {"capabilities", json::object()},
                                    {"clientInfo", {{"name", "old"}, {"version", "1"}}}}}});
    CHECK(init["result"]["protocolVersion"] == "2025-06-18");
    CHECK(init["result"]["serverInfo"]["name"] == "battleship");
    CHECK(init["result"].contains("instructions"));

    // A version we don't know falls back to our newest legacy one.
    json unknown = f.send({{"jsonrpc", "2.0"}, {"id", 3}, {"method", "initialize"},
                           {"params", {{"protocolVersion", "2023-01-01"}}}});
    CHECK(unknown["result"]["protocolVersion"] == "2025-11-25");

    // The initialized notification gets no reply; later requests need no _meta.
    CHECK_FALSE(f.server.handleLine(R"({"jsonrpc":"2.0","method":"notifications/initialized"})").has_value());
    json list = f.send({{"jsonrpc", "2.0"}, {"id", 4}, {"method", "tools/list"}});
    CHECK(list["result"]["tools"].size() == 5);
}

TEST_CASE("tools/list returns the five tools with object schemas") {
    Fixture f;
    json tools = f.request(1, "tools/list")["result"]["tools"];
    REQUIRE(tools.size() == 5);
    const char *names[] = {"join_game", "get_state", "fire", "wait_for_turn", "leave_game"};
    for (std::size_t i = 0; i < 5; ++i) {
        CHECK(tools[i]["name"] == names[i]);
        CHECK(tools[i]["inputSchema"]["type"] == "object");
        CHECK_FALSE(tools[i]["description"].get<std::string>().empty());
    }
    CHECK(tools[0]["inputSchema"]["required"] == json::array({"url"}));
    CHECK(tools[2]["inputSchema"]["required"] == json::array({"game_id", "cell"}));
}

TEST_CASE("protocol errors use the JSON-RPC and MCP codes") {
    Fixture f;

    json parse = json::parse(*f.server.handleLine("{not json"));
    CHECK(parse["error"]["code"] == -32700);
    CHECK(parse["id"].is_null());

    CHECK(f.send(json::array({1, 2}))["error"]["code"] == -32600);                       // batch / not an object
    CHECK(f.send({{"jsonrpc", "2.0"}, {"id", 1}})["error"]["code"] == -32600);            // no method
    CHECK(f.send({{"jsonrpc", "1.0"}, {"id", 1}, {"method", "ping"}})["error"]["code"] == -32600);
    CHECK(f.send({{"jsonrpc", "2.0"}, {"id", nullptr}, {"method", "ping"}})["error"]["code"] == -32600);
    CHECK(f.request(1, "resources/list")["error"]["code"] == -32601);

    json pingOld = {{"jsonrpc", "2.0"}, {"id", 2}, {"method", "ping"}};
    pingOld["params"]["_meta"]["io.modelcontextprotocol/protocolVersion"] = "1999-01-01";
    pingOld["params"]["_meta"]["io.modelcontextprotocol/clientCapabilities"] = json::object();
    json old = f.send(pingOld);
    CHECK(old["error"]["code"] == -32022);
    CHECK(old["error"]["data"]["requested"] == "1999-01-01");
    CHECK(old["error"]["data"]["supported"][0] == "2026-07-28");

    json pingNoCaps = {{"jsonrpc", "2.0"}, {"id", 3}, {"method", "ping"}};
    pingNoCaps["params"]["_meta"]["io.modelcontextprotocol/protocolVersion"] = "2026-07-28";
    CHECK(f.send(pingNoCaps)["error"]["code"] == -32602);

    CHECK(f.request(4, "ping")["result"]["resultType"] == "complete");
}

TEST_CASE("tools/call: unknown tools are protocol errors, bad arguments are tool errors") {
    Fixture f;
    CHECK(f.request(1, "tools/call", {{"name", "teleport"}})["error"]["code"] == -32602);
    CHECK(f.request(2, "tools/call", {{"name", "fire"}, {"arguments", "B7"}})["error"]["code"] == -32602);

    json missing = f.request(3, "tools/call", {{"name", "join_game"}, {"arguments", json::object()}});
    CHECK(missing["result"]["isError"] == true);
    CHECK(missing["result"]["content"][0]["type"] == "text");

    json badUrl = f.request(4, "tools/call", {{"name", "join_game"}, {"arguments", {{"url", "http://x"}}}});
    CHECK(badUrl["result"]["isError"] == true);
}

TEST_CASE("a game can be joined and played through tools/call") {
    Fixture f;
    json joined = f.request(1, "tools/call", {{"name", "join_game"}, {"arguments", {{"url", "ws://local/test"}}}});
    REQUIRE(joined["result"]["isError"] == false);
    std::string text = joined["result"]["content"][0]["text"];
    std::string id = text.substr(text.find("game_id: ") + 9, 14);
    CHECK(id.rfind("g-", 0) == 0);

    json shot = f.request(2, "tools/call", {{"name", "fire"}, {"arguments", {{"game_id", id}, {"cell", "A1"}}}});
    CHECK(shot["result"]["isError"] == false);
    CHECK(shot["result"]["content"][0]["text"].get<std::string>().find("You fired at A1") != std::string::npos);
}

TEST_CASE("notifications never get a reply, even unknown ones") {
    Fixture f;
    CHECK_FALSE(f.server.handleLine(R"({"jsonrpc":"2.0","method":"notifications/cancelled","params":{}})").has_value());
    CHECK_FALSE(f.server.handleLine(R"({"jsonrpc":"2.0","method":"whatever"})").has_value());
    CHECK_FALSE(f.server.handleLine("   ").has_value());
}
