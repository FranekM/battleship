#ifndef PIXEL_H
#define PIXEL_H

#include <string>

using namespace std;


class Pixel {

    public:
        Pixel(string sign, int fg_color, int bg_color);
        Pixel(const Pixel &pixel);
        Pixel();

        string getSign();
        int getFgColor();
        int getBgColor();

    private:
        string sign;
        int fg_color;
        int bg_color;

};

#endif // PIXEL_H