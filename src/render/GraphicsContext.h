#ifndef GRAPHICS_CONTEXT_H
#define GRAPHICS_CONTEXT_H

class GraphicsContext {

    public:
        GraphicsContext();
        virtual ~GraphicsContext() = default;

        virtual void redraw();

    private:

};

#endif // GRAPHICS_CONTEXT_H