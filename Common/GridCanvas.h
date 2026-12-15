#ifndef GridCanvas_h
#define GridCanvas_h

#include "Canvas.h"
#include "Geometry.h"
#include "GridMapper.h"
#include "PointGrid.h"
#include "Style.h"

//! Base class of both programs: a Canvas that shows a square grid of points.
//!
//! It owns the PointGrid (logical space of the grid) and offers drawing helpers that take geometry
//! in grid space and convert it to pixels through a GridMapper, so that derived classes work purely
//! in grid space and never mix in pixel arithmetic. The mapper is rebuilt for every use from the
//! current window size, which makes the programs behave correctly when the window is resized.
class GridCanvas : public Canvas
{
public:
    //! Number of points along each side of the grid, as required by the assignment.
    static const int DefaultGridSize = 20;
    //! Initial window size in pixels.
    static const int DefaultWindowSize = 400;
    //! Create a canvas showing a gridSize x gridSize grid of points.
    explicit GridCanvas(int gridSize = DefaultGridSize);
    virtual ~GridCanvas();
protected:
    //! Mapper for the current window size.
    GridMapper makeMapper() const;
    //! Convert mouse pixel coordinates to canvas space.
    static Point2D mouseToCanvas(int x, int y);
    //! Draw every grid point: blue if marked, gray otherwise.
    void drawGrid(const GridMapper& mapper);
    //! Draw a circle given in grid space.
    void drawGridCircle(const GridMapper& mapper, const Circle2D& circle, const Color& color, float penWidth);
    //! Draw an ellipse given in grid space.
    void drawGridEllipse(const GridMapper& mapper, const Ellipse2D& ellipse, const Color& color, float penWidth);
    PointGrid _grid;
};

#endif // GridCanvas_h
