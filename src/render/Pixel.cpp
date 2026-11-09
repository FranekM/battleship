#include <string>
#include "render/Pixel.h"
#include "render/BasicASCII.h"

using namespace std;


Pixel::Pixel(string sign, int fg_color, int bg_color) {
    this->sign = sign;
    this->fg_color = fg_color;
    this->bg_color = bg_color;
}

Pixel::Pixel(const Pixel &pixel) {
    this->sign = pixel.sign;
    this->fg_color = pixel.fg_color;
    this->bg_color = pixel.bg_color;
}

Pixel::Pixel() {
    this->sign = "X";
    this->fg_color = FG_WHITE;
    this->bg_color = BG_BLACK;
}

string Pixel::getSign() {
    return sign;
}

int Pixel::getFgColor() {
    return fg_color;
}

int Pixel::getBgColor() {
    return bg_color;
}