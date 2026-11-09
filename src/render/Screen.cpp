#include "render/Screen.h"

#include <iostream>

namespace {

std::string cursorTo(int x, int y) {
    return "\033[" + std::to_string(y) + ";" + std::to_string(x) + "H";
}

std::string colorCode(int code) {
    return "\033[" + std::to_string(code) + "m";
}

const char *const kResetTerminal = "\033c";

}  // namespace

void Screen::clear() {
    std::cout << kResetTerminal;
}

void Screen::flush() {
    std::cout.flush();
}

void Screen::moveTo(int x, int y) {
    std::cout << cursorTo(x, y);
}

void Screen::setColor(Color foreground, Color background) {
    std::cout << colorCode(static_cast<int>(foreground))
              << colorCode(static_cast<int>(background) + 10);
}

void Screen::drawText(int x, int y, const std::string &text) {
    std::cout << cursorTo(x, y) << text;
}

void Screen::fillRect(int x, int y, int width, int height, const std::string &glyph) {
    for (int row = 0; row < height; ++row)
        for (int col = 0; col < width; ++col)
            drawText(x + col, y + row, glyph);
}

void Screen::drawTitledBox(int x, int y, int innerWidth, int innerHeight, const std::string &title) {
    int right = x + innerWidth + 1;
    int bottom = y + innerHeight + 1;

    fillRect(x, y, innerWidth + 2, 1, glyph::HLine);
    fillRect(x, bottom, innerWidth + 2, 1, glyph::HLine);
    fillRect(x, y, 1, innerHeight + 2, glyph::VLine);
    fillRect(right, y, 1, innerHeight + 2, glyph::VLine);

    drawText(x, y, glyph::TopLeft);
    drawText(right, y, glyph::TopRight);
    drawText(x, bottom, glyph::BottomLeft);
    drawText(right, bottom, glyph::BottomRight);

    std::string label = " " + title + " ";
    int labelX = x + innerWidth / 2 - static_cast<int>(label.size()) / 2;
    drawText(labelX, y, label);
}
