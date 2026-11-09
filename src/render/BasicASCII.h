#ifndef BASIC_ASCII_H
#define BASIC_ASCII_H

#include <string>
#include <iostream>
#include "render/Matrix.h"
#include "render/GraphicsContext.h"

using namespace std;


#define MOV(x, y)   "\033[" << (y) << ";" << (x) << "H"
#define COL(col)    "\033[" << (col) << "m"
#define CLS         "\033c"

#define LT_CORNER   "\u2557" //187
#define RT_CORNER   "\u2554" //201
#define LB_CORNER   "\u255D" //200
#define RB_CORNER   "\u255A" //188
#define H_LINE      "\u2550" //205
#define V_LINE      "\u2551" //186
#define FILL_1      "\u2591" //176
#define FILL_2      "\u2592" //177
#define FILL_3      "\u2593" //178
#define RECT        "\u2588" //219
#define SQUR        "\u25FC" //254

#define FG_BLACK    30
#define FG_RED      31
#define FG_GREEN    32
#define FG_BROWN    33
#define FG_BLUE     34
#define FG_MAGENTA  35
#define FG_CYAN     36
#define FG_WHITE    37

#define BG_BLACK    40
#define BG_RED      41
#define BG_GREEN    42
#define BG_BROWN    43
#define BG_BLUE     44
#define BG_MAGENTA  45
#define BG_CYAN     46
#define BG_WHITE    47


class BasicASCII : public GraphicsContext {

    public:
        BasicASCII();
        //~BasicASCII() = default;

        void setFgColor(int fgc);
        void setBgColor(int bgc);
        void setSign(string c);

        void drawTitledBox(int x, int y, int w, int h, string title);
        void fillMatrix(int x, int y, Matrix m);
        void fillRect(int x, int y, int w, int h);
        void drawText(int x, int y, string text);
        void drawText(string text);
        void lineToH(int w);
        void lineToV(int h);
        void moveTo(int x, int y);
        void clear();

        void redraw() override;

    private:
        int bg_color;
        int fg_color;
        int x, y;
        string sign;

};

#endif // BASIC_ASCII_H