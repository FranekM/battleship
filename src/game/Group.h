#ifndef GROUP_H
#define GROUP_H

#include <string>
#include <map>
#include "render/Drawable.h"
#include "game/Board.h"

using namespace std;


class Group : public Drawable {

    public:
        Group(string name, int x, int y, map<string, Board *> &boards);

        void draw(GraphicsContext *gc) override;

        map<string, Board *> getBoards();

    private:
        map<string, Board *> boards;

};

#endif //GROUP_H
