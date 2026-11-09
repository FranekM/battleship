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
    for (Ship *ship : this->ships) {
        if (ship->getX() == x && ship->getY() <= y)
            return HIT;
        if (ship->getDir() == VER) {
            if (ship->getX() == x && ship->getY() >= y && ship->getY() + ship->getSize() < y) {
                return HIT;
            }
        } else {
            if (ship->getY() == y && ship->getX() >= x && ship->getX() + ship->getSize() < x) {
                return HIT;
            }
        }
    }
    return MISSED;
}


void Board::draw(GraphicsContext *gc) {
    BasicASCII *b = dynamic_cast<BasicASCII *>(gc);

    char a = 'A';
    int o = 1;
    for (int i = 1; i <= getRows(); ++i) {
        ostringstream ss1, ss2;
        ss1 << a++;
        b->setSign(ss1.str());
        b->fillRect(getX(), getY() + i, 1, 1);

        ss2 << o++;
        b->setSign(ss2.str());
        b->fillRect(getX() + (i * 2) + 1, getY() + getRows() + 2, 1, 1);
    }
    b->drawTitledBox(getX() + 2, getY(), getCols(), getRows(), getName());
}
