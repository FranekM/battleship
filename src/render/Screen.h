#pragma once

#include <string>

// ANSI foreground colour codes. The background code for a colour is the same plus 10.
enum class Color {
    Black = 30,
    Red,
    Green,
    Brown,
    Blue,
    Magenta,
    Cyan,
    White,
};

namespace glyph {
inline constexpr const char *TopLeft     = "╔";  // ╔
inline constexpr const char *TopRight    = "╗";  // ╗
inline constexpr const char *BottomLeft  = "╚";  // ╚
inline constexpr const char *BottomRight = "╝";  // ╝
inline constexpr const char *HLine       = "═";  // ═
inline constexpr const char *VLine       = "║";  // ║
inline constexpr const char *Block       = "█";  // █
inline constexpr const char *LightShade  = "░";  // ░
}  // namespace glyph

// Draws on the terminal with ANSI escape codes. Coordinates are 1-based (column, row).
class Screen {
public:
    void clear();
    void flush();
    void moveTo(int x, int y);
    void setColor(Color foreground, Color background = Color::Black);

    void drawText(int x, int y, const std::string &text);
    void fillRect(int x, int y, int width, int height, const std::string &glyph);

    // A double-line frame around an innerWidth x innerHeight area whose top-left
    // corner is at (x, y), with the title centred in the top edge.
    void drawTitledBox(int x, int y, int innerWidth, int innerHeight, const std::string &title);
};
