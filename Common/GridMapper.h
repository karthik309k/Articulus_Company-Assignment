#ifndef GridMapper_h
#define GridMapper_h

#include "Geometry.h"
#include "PointGrid.h"

//! Converts between the two logical spaces of the programs:
//!  - canvas space: pixels, origin at the upper left corner, Y pointing down;
//!  - grid space:   grid point (col,row) sits at (col,row), neighbouring points are 1 unit apart.
//! The grid is drawn as large as possible, centred in the window, with a uniform scale (so circles
//! stay circles). Because geometry (user circle, fitted circle...) is stored in grid space, it
//! survives window resizes unchanged, and it is never snapped to grid points.
class GridMapper
{
public:
    //! \param gridSize     Number of grid points along each side.
    //! \param canvasWidth  Current canvas width in pixels.
    //! \param canvasHeight Current canvas height in pixels.
    GridMapper(int gridSize, double canvasWidth, double canvasHeight);
    //! Convert a canvas position to grid space.
    Point2D canvasToGrid(const Point2D& canvasPoint) const;
    //! Convert a grid space position to the canvas.
    Point2D gridToCanvas(const Point2D& gridPoint) const;
    //! Convert a length from grid units to pixels.
    double gridToCanvasLength(double gridLength) const;
    //! Find the grid point whose cell contains a canvas position.
    //! \return false if the position lies outside the grid.
    bool findGridIndex(const Point2D& canvasPoint, GridIndex& index) const;
    //! Pixels between two neighbouring grid points.
    double spacing() const;
private:
    int _gridSize;
    double _spacing;
    double _left;   // canvas X of the left edge of the first cell
    double _top;    // canvas Y of the top edge of the first cell
};

#endif // GridMapper_h
