#include <catch2/catch_test_macros.hpp>

#include <string>

#include "net/SafeText.h"

TEST_CASE("plain text and non-ASCII letters pass through") {
    CHECK(safeText("Bartek", 16) == "Bartek");
    CHECK(safeText("Łukasz Żółw", 16) == "Łukasz Żółw");
    CHECK(safeText("\xF0\x9F\x9A\xA2 ahoy", 16) == "\xF0\x9F\x9A\xA2 ahoy");   // 🚢
}

TEST_CASE("terminal control characters are removed") {
    CHECK(safeText("\x1b[31mred\x1b[0m", 50) == "[31mred[0m");      // ESC
    CHECK(safeText("ring\a", 50) == "ring");                         // BEL
    CHECK(safeText("tab\tnew\nline\r", 50) == "tabnewline");         // other C0
    CHECK(safeText("del\x7f", 50) == "del");                         // DEL
    CHECK(safeText("csi\xC2\x9B" "31m", 50) == "csi31m");            // C1 CSI (U+009B)
    CHECK(safeText("osc\xC2\x9D" "52", 50) == "osc52");              // C1 OSC (U+009D)
}

TEST_CASE("bidirectional overrides are removed") {
    CHECK(safeText("abc\xE2\x80\xAE" "def", 50) == "abcdef");        // U+202E RLO
    CHECK(safeText("\xE2\x81\xA6x\xE2\x81\xA9", 50) == "x");          // U+2066 / U+2069
}

TEST_CASE("invalid UTF-8 is dropped") {
    CHECK(safeText("a\xFF" "b", 50) == "ab");                        // never valid
    CHECK(safeText("a\x80" "b", 50) == "ab");                        // lone continuation
    CHECK(safeText("a\xC3", 50) == "a");                             // truncated sequence
    CHECK(safeText("\xC0\x9B", 50) == "");                           // overlong ESC
    CHECK(safeText("\xED\xA0\x80", 50) == "");                       // UTF-16 surrogate
}

TEST_CASE("the length limit counts characters and never splits one") {
    CHECK(safeText("abcdefgh", 3) == "abc");
    CHECK(safeText("ŁŁŁŁ", 2) == "ŁŁ");                              // 2 chars = 4 bytes
    CHECK(safeText("\x1b\x1b\x1b" "abc", 2) == "ab");                // removed ones don't count
    CHECK(safeText("", 5) == "");
}
