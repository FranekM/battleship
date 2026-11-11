#pragma once

#include <cstddef>
#include <string>

// Makes text from the network safe to print on the terminal.
//
// Keeps valid UTF-8 ("Łukasz" survives) but drops anything that could control the
// terminal or disguise the text:
//  - C0 controls (including ESC, which starts ANSI escape sequences) and DEL
//  - C1 controls (U+0080-U+009F), which some terminals also treat as escapes
//  - bidirectional overrides and isolates (U+202A-U+202E, U+2066-U+2069), which
//    can make text display in a misleading order
//  - invalid or overlong UTF-8
// The result is at most maxCodePoints characters, never cut mid-character.
std::string safeText(const std::string &text, std::size_t maxCodePoints);

// Network string limits.
inline constexpr std::size_t kMaxNetworkName = 16;      // player and ship names
inline constexpr std::size_t kMaxNetworkMessage = 120;  // error and bye texts
