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

Player playerFrom(const Fleet &fleet) {
    std::map<Layer, Board> boards;
    for (Layer layer : kAllLayers) {
        auto it = fleet.find(layer);
        boards.emplace(layer, Board(10, 10, it == fleet.end() ? std::vector<Ship>{} : it->second));
    }
    return Player("TEST", std::move(boards));
}

const std::string kConfig =
    "AIR:\n"
    "jet 1 1 2 HOR\n"
    "SEA:\n"
    "carrier 1 1 5 HOR\n"
    "destroyer 3 6 4 VER\n"
    "UNDER:\n"
    "sub 6 6 3 VER\n";

}  // namespace

TEST_CASE("load puts each ship on the board named by the header above it") {
    writeFile("fleet.txt", kConfig);
    Fleet fleet = fleet_config::load("fleet.txt");

    REQUIRE(fleet[Layer::Air].size() == 1);
    REQUIRE(fleet[Layer::Sea].size() == 2);
    REQUIRE(fleet[Layer::Under].size() == 1);

    const Ship &destroyer = fleet[Layer::Sea][1];
    CHECK(destroyer.name == "destroyer");
    CHECK(destroyer.origin.x == 3);
    CHECK(destroyer.origin.y == 6);
    CHECK(destroyer.size == 4);
    CHECK(destroyer.direction == Direction::Vertical);
}

TEST_CASE("save then load gives back the same file") {
    writeFile("fleet.txt", kConfig);
    REQUIRE(fleet_config::save("saved.txt", playerFrom(fleet_config::load("fleet.txt"))));
    CHECK(readFile("saved.txt") == kConfig);
}

TEST_CASE("CRLF line endings and blank lines are accepted") {
    writeFile("crlf.txt", "AIR:\r\njet 1 1 2 HOR\r\n\r\nSEA:\r\nboat 2 2 2 VER");
    Fleet fleet = fleet_config::load("crlf.txt");

    REQUIRE(fleet[Layer::Air].size() == 1);
    REQUIRE(fleet[Layer::Sea].size() == 1);
    CHECK(fleet[Layer::Air][0].direction == Direction::Horizontal);
    CHECK(fleet[Layer::Sea][0].name == "boat");
}

TEST_CASE("ships before the first header belong to AIR") {
    writeFile("noheader.txt", "jet 1 1 2 HOR\n");
    CHECK(fleet_config::load("noheader.txt")[Layer::Air].size() == 1);
}

TEST_CASE("a missing file gives an empty fleet") {
    CHECK(fleet_config::load("does-not-exist.txt").empty());
}

TEST_CASE("malformed ship lines are reported") {
    writeFile("bad.txt", "SEA:\nboat 1 1 two HOR\n");
    CHECK_THROWS_AS(fleet_config::load("bad.txt"), std::runtime_error);

    writeFile("baddir.txt", "SEA:\nboat 1 1 2 DIAGONAL\n");
    CHECK_THROWS_AS(fleet_config::load("baddir.txt"), std::runtime_error);
}
