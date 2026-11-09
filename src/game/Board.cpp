#include <sstream>
#include <vector>
#include "game/Board.h"
#include "render/BasicASCII.h"

using namespace std;


Board::Board(string name, int x, int y, int rows, int cols, vector<Ship *> &ships)
    : Drawable(name, x, y) {
    this->ships = ships;
    this->rows = rows;
    this->cols = cols;
}


vector<Ship *> Board::getShips() {
    return this->ships;
}

int Board::getRows() {
    return this->rows;
}

int Board::getCols() {
    return this->cols;
}


int Board::fire(int x, int y) {
    int result = MISSED;
    for (Ship *ship : this->ships) {
        if (ship->occupies(x, y)) {
            result = HIT;
            break;
        }
    }
    this->shots.push_back({x, y, result});
    return result;
}


void Board::draw(GraphicsContext *gc) {
    BasicASCII *b = dynamic_cast<BasicASCII *>(gc);

    for (int r = 1; r <= getRows(); ++r) {
        b->setSign(string(1, static_cast<char>('A' + r - 1)));
        b->fillRect(getX(), getY() + r, 1, 1);
    }
    for (int c = 1; c <= getCols(); ++c) {
        b->setSign(to_string(c));
        b->fillRect(getX() + (c * 2) + 1, getY() + getRows() + 2, 1, 1);
    }
    b->drawTitledBox(getX() + 2, getY(), getCols() * 2, getRows(), getName());

    // Shot markers: red block for a hit, light shade for a miss.
    for (const Shot &shot : this->shots) {
        b->setFgColor(shot.result == HIT ? FG_RED : FG_CYAN);
        string mark = shot.result == HIT ? RECT : FILL_1;
        b->drawText(getX() + (shot.x * 2) + 1, getY() + shot.y, mark + mark);
    }
    b->setFgColor(FG_WHITE);
}
