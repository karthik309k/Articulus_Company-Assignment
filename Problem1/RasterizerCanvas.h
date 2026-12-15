#ifndef RasterizerCanvas_h
#define RasterizerCanvas_h

#include "CircleRasterizer.h"
#include "GridCanvas.h"

//! Problem 1: the user drags out a circle; on release the grid points that best represent it are
//! highlighted, together with the circle itself and the inner and outer circles of those points.
//!
//! Interaction is a small state machine:
//!   Idle --left button down--> Dragging --left button up--> Rasterized --left button down--> Dragging ...
//! Pressing the button again always restores the original grid before the new circle is started.
class RasterizerCanvas : public GridCanvas
{
public:
    RasterizerCanvas();
    virtual ~RasterizerCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMove(int x, int y) override;
private:
    enum Phase { Idle, Dragging, Rasterized };
    //! Convert mouse pixels to grid space with the current window size.
    Point2D mouseToGrid(int x, int y) const;
    //! Start a new circle centred at the given grid space position (clears any previous result).
    void beginCircle(const Point2D& center);
    //! Set the radius of the circle being dragged so that its boundary passes through the position.
    void dragTo(const Point2D& boundary);
    //! Finish the circle and highlight the grid points that represent it.
    void endCircle();

    Phase _phase;
    Circle2D _circle;           // the user's circle, in grid space, never snapped to the grid
    RasterizedCircle _result;   // valid when _phase == Rasterized
};

#endif // RasterizerCanvas_h
