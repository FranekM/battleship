#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <vector>

#include "app/Options.h"

namespace {

GameOptions parse(std::vector<const char *> args) {
    args.insert(args.begin(), "battleship");
    return parseOptions(static_cast<int>(args.size()), args.data());
}

}  // namespace

TEST_CASE("no arguments gives a 10x10 board and the default fleet") {
    GameOptions options = parse({});
    CHECK(options.rows == 10);
    CHECK(options.cols == 10);
    CHECK(options.fleet.total() == 5);
    CHECK_FALSE(options.seed.has_value());
    CHECK_FALSE(options.help);
}

TEST_CASE("ROWS COLS set the board size") {
    GameOptions options = parse({"12", "8"});
    CHECK(options.rows == 12);
    CHECK(options.cols == 8);
}

TEST_CASE("count flags set the fleet and the rest keep their defaults") {
    GameOptions options = parse({"--boats", "3", "--carriers", "0"});
    CHECK(options.fleet.boats == 3);
    CHECK(options.fleet.subs == 1);
    CHECK(options.fleet.cruisers == 1);
    CHECK(options.fleet.carriers == 0);
}

TEST_CASE("size, counts, seed and help can be mixed in any order") {
    GameOptions options = parse({"--subs", "2", "15", "--seed", "99", "20", "--cruisers", "4", "--help"});
    CHECK(options.rows == 15);
    CHECK(options.cols == 20);
    CHECK(options.fleet.subs == 2);
    CHECK(options.fleet.cruisers == 4);
    CHECK(options.seed == 99u);
    CHECK(options.help);
}

TEST_CASE("the ai option picks the opponent's level, normal by default") {
    CHECK(parse({}).ai == Difficulty::Normal);
    CHECK(parse({"--ai", "easy"}).ai == Difficulty::Easy);
    CHECK(parse({"--ai", "hard"}).ai == Difficulty::Hard);
    CHECK_THROWS_AS(parse({"--ai", "insane"}), std::invalid_argument);
    CHECK_THROWS_AS(parse({"--ai"}), std::invalid_argument);
}

TEST_CASE("the host and join options pick the network modes") {
    GameOptions local = parse({});
    CHECK(local.mode == GameOptions::Mode::Local);

    GameOptions host = parse({"12", "12", "--host", "--port", "9000", "--name", "Bartek", "--seed", "5"});
    CHECK(host.mode == GameOptions::Mode::Host);
    CHECK(host.port == 9000);
    CHECK(host.rows == 12);
    CHECK(host.name == "Bartek");

    CHECK(parse({"--host"}).port == kDefaultPort);

    GameOptions join = parse({"--join", "wss://abc.trycloudflare.com", "--name", "Ola"});
    CHECK(join.mode == GameOptions::Mode::Join);
    CHECK(join.joinUrl == "wss://abc.trycloudflare.com");
    CHECK(join.name == "Ola");
}

TEST_CASE("network options that don't fit together are rejected") {
    CHECK_THROWS_AS(parse({"--host", "--join", "ws://x:1"}), std::invalid_argument);
    CHECK_THROWS_AS(parse({"--port", "9000"}), std::invalid_argument);              // no --host
    CHECK_THROWS_AS(parse({"--host", "--port", "70000"}), std::invalid_argument);
    CHECK_THROWS_AS(parse({"--host", "--ai", "hard"}), std::invalid_argument);
    CHECK_THROWS_AS(parse({"--join", "ws://x:1", "12", "12"}), std::invalid_argument);   // host picks
    CHECK_THROWS_AS(parse({"--join", "ws://x:1", "--boats", "3"}), std::invalid_argument);
    CHECK_THROWS_AS(parse({"--join", "ws://x:1", "--seed", "1"}), std::invalid_argument);
    CHECK_THROWS_AS(parse({"--join", "http://x:1"}), std::invalid_argument);         // not ws
    CHECK_THROWS_AS(parse({"--name", "a-name-that-is-far-too-long"}), std::invalid_argument);
    CHECK_THROWS_AS(parse({"--name", "\x1b[31mEVIL"}), std::invalid_argument);     // control chars
    CHECK_THROWS_AS(parse({"--bind", "127.0.0.1"}), std::invalid_argument);         // no --host
}

TEST_CASE("bind address and name defaults") {
    GameOptions host = parse({"--host"});
    CHECK(host.bindAddress == "0.0.0.0");
    CHECK(host.name == "PLAYER");      // not the login name
    CHECK(parse({"--host", "--bind", "127.0.0.1"}).bindAddress == "127.0.0.1");
    CHECK(parse({"--name", "Łukasz"}).name == "Łukasz");
}

TEST_CASE("bad arguments are rejected") {
    CHECK_THROWS_AS(parse({"10"}), std::invalid_argument);                 // only ROWS
    CHECK_THROWS_AS(parse({"10", "10", "10"}), std::invalid_argument);     // extra number
    CHECK_THROWS_AS(parse({"4", "10"}), std::invalid_argument);            // too small
    CHECK_THROWS_AS(parse({"10", "27"}), std::invalid_argument);           // too big
    CHECK_THROWS_AS(parse({"ten", "10"}), std::invalid_argument);          // not a number
    CHECK_THROWS_AS(parse({"12x", "10"}), std::invalid_argument);          // trailing junk
    CHECK_THROWS_AS(parse({"--boats", "-1"}), std::invalid_argument);      // negative count
    CHECK_THROWS_AS(parse({"--boats"}), std::invalid_argument);            // missing value
    CHECK_THROWS_AS(parse({"--frigates", "2"}), std::invalid_argument);    // unknown flag
    CHECK_THROWS_AS(parse({"--boats", "0", "--subs", "0", "--cruisers", "0", "--carriers", "0"}),
                    std::invalid_argument);                                // no ships at all
}
