#include <string>
#include <iostream>
#include "game/Ship.h"
#include "render/Pixel.h"
#include "render/BasicASCII.h"

using namespace std;

Ship::Ship() : Drawable("no-name", 1, 1), matrix(1, 1) {
    this->size = 1;
    this->dir = 1;
}

Ship::Ship(string name, int x, int y, int size, int dir, Matrix matrix)
    : Drawable(name, x, y), matrix(matrix) {
    this->size = size;
    this->dir = dir;
}


void Ship::setSize(int size) {
    this->size = size;
}

void Ship::setDir(int dir) {
    this->dir = dir;
}

void Ship::setBoardXY(int x, int y) {
    this->boardX = x;
    this->boardY = y;
}


int Ship::getSize() {
    return this->size;
}

int Ship::getDir() {
    return this->dir;
}

int Ship::getBoardX() {
    return this->boardX;
}

int Ship::getBoardY() {
    return this->boardY;
}


// HOR ships extend right along x (columns), VER ships extend down along y (rows).
bool Ship::occupies(int x, int y) {
    if (this->dir == HOR)
        return y == getY() && x >= getX() && x < getX() + this->size;
    return x == getX() && y >= getY() && y < getY() + this->size;
}

void Ship::draw(GraphicsContext *gc) {
    BasicASCII *b = dynamic_cast<BasicASCII *>(gc);

    int x = getBoardX() + (getX() * 2) + 1;
    int y = getBoardY() + getY();
    b->fillMatrix(x, y, this->matrix);
}

ostream &operator<<(ostream &s, Ship *&ship) {
    string dir = "VER";
    if (ship->getDir() == HOR)
        dir = "HOR";
    s << ship->getName()
      << " " << ship->getX()
      << " " << ship->getY()
      << " " << ship->getSize()
      << " " << dir
      << endl;

    return s;
}

istream &operator>>(istream &i, Ship *&ship) {
    string name, d;
    int x, y, size, dir;
    i >> name >> x >> y >> size >> d;

    // Each board cell is two characters wide.
    if (d == "HOR") {
        dir = HOR;
        ship->matrix = Matrix(1, size * 2, Pixel(RECT, FG_GREEN, BG_BLACK));
    } else {
        dir = VER;
        ship->matrix = Matrix(size, 2, Pixel(RECT, FG_GREEN, BG_BLACK));
    }

    ship->setName(name);
    ship->setX(x);
    ship->setY(y);
    ship->setSize(size);
    ship->setDir(dir);

    return i;
}