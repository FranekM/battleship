#ifndef SHIP_H
#define SHIP_H

#include "render/Drawable.h"
#include "render/Matrix.h"

#define HOR 1
#define VER 2


class Ship : public Drawable {

    public:
        Ship();
        Ship(string name, int x, int y, int size, int dir, Matrix matrix);
        virtual ~Ship() = default;

        void draw(GraphicsContext *gc) override;

        void setSize(int size);
        void setDir(int dir);
        void setBoardXY(int x, int y);

        int getSize();
        int getDir();
        int getBoardX();
        int getBoardY();

        bool occupies(int x, int y);

        friend ostream &operator<<(ostream &s, Ship *&ship);
        friend istream &operator>>(istream &i, Ship *&ship);

    private:
        Matrix matrix;
        int boardX, boardY;
        int size;
        int dir;

};

#endif // SHIP_H