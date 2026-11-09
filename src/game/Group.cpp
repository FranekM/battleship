#include <string>
#include <map>
#include "game/Group.h"
#include "game/Board.h"
#include "render/BasicASCII.h"

using namespace std;

Group::Group(string name, int x, int y, map<string, Board *> &boards)
    : Drawable(name, x, y) {
    this->boards = boards;
}

map<string, Board *>Group::getBoards() {
    return this->boards;
}

void Group::draw(GraphicsContext *gc) {
    BasicASCII *b = dynamic_cast<BasicASCII *>(gc);

    int min_x = 10000;
    int max_x = 0;
    int max_x_cols = 0;

    int min_y = 10000;
    int max_y = 0;
    int max_y_rows = 0;

    for (auto &p : this->getBoards()) {
        Board * board = p.second;
        if (board->getX() > max_x) {
            max_x = board->getX();
            max_x_cols = board->getCols() * 2;
        }

        if (board -> getX() < min_x) {
            min_x = board->getX();
        }

        if (board->getY() > max_y) {
            max_y = board->getY();
            max_y_rows = board->getRows();
        }

        if (board -> getY() < min_y) {
            min_y = board->getY();
        }

    }
    int w = max_x + max_x_cols + 3;
    int h = max_y_rows + 5;

    b->drawTitledBox(min_x - 3, min_y - 2, w, h, this->getName());
}