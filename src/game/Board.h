#ifndef BOARD_H
#define BOARD_H

#include <string>
#include <vector>
#include "render/Drawable.h"
#include "game/Ship.h"
#include "render/GraphicsContext.h"

using namespace std;

#define MISSED 0
#define HIT 1
#define SUNK 2


class Board : public Drawable {

    public:
        Board(string name, int x, int y, int rows, int cols, vector<Ship *> &ships);
        virtual ~Board() = default;

        void draw(GraphicsContext *gc) override;

        int fire(int x, int y);

        vector<Ship *> getShips();
        int getRows();
        int getCols();   // logical cells; each cell is drawn two characters wide

    private:
        struct Shot {
            int x, y, result;
        };

        vector<Ship *> ships;
        vector<Shot> shots;
        int rows;
        int cols;

};

#endif // BOARD_H