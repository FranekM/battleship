#include <catch2/catch_test_macros.hpp>

#include "app/Command.h"

namespace {

using Kind = Command::Kind;

Kind kindOf(const std::string &line) {
    return parseCommand(line).kind;
}

}  // namespace

TEST_CASE("a row letter and column number fire at that cell") {
    Command a10 = parseCommand("A10");
    CHECK(a10.kind == Kind::Fire);
    CHECK(a10.cell.x == 10);
    CHECK(a10.cell.y == 1);

    Command e5 = parseCommand("e5");          // lower case
    CHECK(e5.kind == Kind::Fire);
    CHECK(e5.cell.x == 5);
    CHECK(e5.cell.y == 5);

    Command c7 = parseCommand("C 7");         // space before the number
    CHECK(c7.kind == Kind::Fire);
    CHECK(c7.cell.x == 7);
    CHECK(c7.cell.y == 3);

    Command b3 = parseCommand("  B3  \r");    // surrounding whitespace, CRLF input
    CHECK(b3.kind == Kind::Fire);
    CHECK(b3.text == "B3");
}

TEST_CASE("well-formed cells off the board still parse; Game rejects them") {
    Command z1 = parseCommand("Z1");
    CHECK(z1.kind == Kind::Fire);
    CHECK(z1.cell.y == 26);

    Command a0 = parseCommand("A0");
    CHECK(a0.kind == Kind::Fire);
    CHECK(a0.cell.x == 0);
}

TEST_CASE("/exit, /quit and /q exit, in any case") {
    CHECK(kindOf("/exit") == Kind::Exit);
    CHECK(kindOf("/quit") == Kind::Exit);
    CHECK(kindOf("/q") == Kind::Exit);
    CHECK(kindOf("/EXIT") == Kind::Exit);
    CHECK(kindOf(" /Quit ") == Kind::Exit);
}

TEST_CASE("other slash commands are unknown") {
    CHECK(kindOf("/err") == Kind::Unknown);
    CHECK(kindOf("/") == Kind::Unknown);
    CHECK(kindOf("/exit now") == Kind::Unknown);
    CHECK(parseCommand("/err").text == "/err");
}

TEST_CASE("anything else is invalid") {
    CHECK(kindOf("fire") == Kind::Invalid);
    CHECK(kindOf("q") == Kind::Invalid);      // bare q no longer quits
    CHECK(kindOf("10A") == Kind::Invalid);
    CHECK(kindOf("A") == Kind::Invalid);
    CHECK(kindOf("A1x") == Kind::Invalid);
    CHECK(kindOf("AA1") == Kind::Invalid);
    CHECK(kindOf("A-1") == Kind::Invalid);
    CHECK(kindOf("A 1 2") == Kind::Invalid);
    CHECK(kindOf("A99999") == Kind::Invalid);  // too many digits
}

TEST_CASE("blank input is empty") {
    CHECK(kindOf("") == Kind::Empty);
    CHECK(kindOf("   \t") == Kind::Empty);
}
