#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "io/FleetConfig.h"

namespace {

void writeFile(const std::string &path, const std::string &content) {
    std::ofstream(path, std::ios::binary) << content;
}

std::string readFile(const std::string &path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream content;
    content << in.rdbuf();
    return content.str();
}

const std::string kConfig =
    "jet 1 1 2 HOR\n"
    "carrier 1 3 5 HOR\n"
    "destroyer 3 6 4 VER\n";

}  // namespace

TEST_CASE("load reads one ship per line") {
    writeFile("fleet.txt", kConfig);
    std::vector<Ship> ships = fleet_config::load("fleet.txt");

    REQUIRE(ships.size() == 3);
    const Ship &destroyer = ships[2];
    CHECK(destroyer.name == "destroyer");
    CHECK(destroyer.origin.x == 3);
    CHECK(destroyer.origin.y == 6);
    CHECK(destroyer.size == 4);
    CHECK(destroyer.direction == Direction::Vertical);
}

TEST_CASE("save then load gives back the same file") {
    writeFile("fleet.txt", kConfig);
    Board board(10, 10, fleet_config::load("fleet.txt"));
    REQUIRE(fleet_config::save("saved.txt", board));
    CHECK(readFile("saved.txt") == kConfig);
}

TEST_CASE("CRLF line endings and blank lines are accepted") {
    writeFile("crlf.txt", "jet 1 1 2 HOR\r\n\r\nboat 2 2 2 VER");
    std::vector<Ship> ships = fleet_config::load("crlf.txt");

    REQUIRE(ships.size() == 2);
    CHECK(ships[0].direction == Direction::Horizontal);
    CHECK(ships[1].name == "boat");
}

TEST_CASE("a missing file gives no ships") {
    CHECK(fleet_config::load("does-not-exist.txt").empty());
}

TEST_CASE("malformed lines are reported") {
    writeFile("bad.txt", "boat 1 1 two HOR\n");
    CHECK_THROWS_AS(fleet_config::load("bad.txt"), std::runtime_error);

    writeFile("baddir.txt", "boat 1 1 2 DIAGONAL\n");
    CHECK_THROWS_AS(fleet_config::load("baddir.txt"), std::runtime_error);

    // The old multi-board section headers are no longer part of the format.
    writeFile("header.txt", "SEA:\nboat 1 1 2 HOR\n");
    CHECK_THROWS_AS(fleet_config::load("header.txt"), std::runtime_error);
}
