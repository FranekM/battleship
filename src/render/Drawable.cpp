#include <string>
#include "render/Drawable.h"

using namespace std;


Drawable::Drawable(string name, int x, int y) {
    this->name = name;
    this->x = x;
    this->y = y;
}

void Drawable::draw(GraphicsContext *gc) {}


string Drawable::getName() {
    return this->name;
}

int Drawable::getX() {
    return this->x;
}

int Drawable::getY() {
    return this->y;
}


void Drawable::setName(string name) {
    this->name = name;
}

void Drawable::setXY(int x, int y) {
    this->x = x;
    this->y = y;
}

void Drawable::setX(int x) {
    this->x = x;
}

void Drawable::setY(int y) {
    this->y = y;
}
