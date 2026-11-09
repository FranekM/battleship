#ifndef DRAWABLE_H
#define DRAWABLE_H

#include <string>
#include "render/GraphicsContext.h"

using namespace std;


class Drawable {

    public:
        Drawable(string name, int x, int y);
        virtual ~Drawable() = default;
        
        virtual void draw(GraphicsContext *gc);

        string getName();
        int getX();
        int getY();

        void setName(string name);
        void setXY(int x, int y);
        void setX(int x);
        void setY(int y);

    private:
        string name;
        int x, y;

};

#endif // DRAWABLE_H