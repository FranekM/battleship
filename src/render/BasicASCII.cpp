#include <cmath>
#include <string>
#include "render/BasicASCII.h"

using namespace std;


BasicASCII::BasicASCII() {
    x = 1;
    y = 1;
    fg_color = FG_WHITE;
    bg_color = BG_BLACK;
    sign = " ";
}

void BasicASCII::setFgColor(int fgc) {
    fg_color = fgc;
    cout << COL(fg_color);
}

void BasicASCII::setBgColor(int bgc) {
    bg_color = bgc;
    cout << COL(bg_color);
}

void BasicASCII::setSign(string sign) {
    this->sign = sign;
}

void BasicASCII::drawTitledBox(int x, int y, int w, int h, string title) {
    moveTo(x, y);
    lineToH(w + 1);
    moveTo(x, y + h + 1);
    lineToH(w + 1);
    moveTo(x + w + 1, y);
    lineToV(h + 1);
    moveTo(x, y);
    lineToV(h + 1);

    setSign(RT_CORNER);
    fillRect(x, y, 1, 1);
    setSign(LT_CORNER);
    fillRect(x + w + 1, y, 1, 1);
    setSign(LB_CORNER);
    fillRect(x + w + 1, y + h + 1, 1, 1);
    setSign(RB_CORNER);
    fillRect(x, y + h + 1, 1, 1);

    int text_len = title.length() + 2;

    moveTo(x + (w/2) - (text_len/2), y);
    drawText(" ");
    drawText(title);
    drawText(" ");
}

void BasicASCII::fillMatrix(int x, int y, Matrix m) {
    for (int r = 0; r < m.getRows(); ++r)
        for (int c = 0; c < m.getCols(); ++c)
            cout << MOV(x + r, y + c)
                << COL(m.get(r, c).getFgColor())
                << COL(m.get(r, c).getBgColor())
                << m.get(r, c).getSign();
    cout << COL(this->fg_color) << COL(this->bg_color);
}

void BasicASCII::fillRect(int x, int y, int w, int h) {
    cout << MOV(x, y);
    for (int c = 0; c < w; ++c)
        for (int r = 0; r < h; ++r)
            cout << MOV(x+r, y+c) << sign;
}

void BasicASCII::drawText(int x, int y, string text) {
    this->x = x;
    this->y = y;
    cout << MOV(x, y) << text;
}

void BasicASCII::drawText(string text) {
    cout << text;
}

void BasicASCII::moveTo(int x, int y) {
    this->x = x;
    this->y = y;
    cout << MOV(x, y);
}

void BasicASCII::lineToH(int w) {
    for (int i = 0; i <= w; ++i) {
        cout << MOV(x, y) << H_LINE;
        x += 1;
    }
}

void BasicASCII::lineToV(int h) {
    for (int i = 0; i <= h; ++i) {
        cout << MOV(x, y) << V_LINE;
        y += 1;
    }
}


void BasicASCII::clear() {
    cout << CLS;
}

void BasicASCII::redraw() {
    cout.flush();
}