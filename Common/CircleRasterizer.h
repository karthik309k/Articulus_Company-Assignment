#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include <vector>
#include "Geometry.h"
#include "PointGrid.h"

//! Outcome of rasterizing a circle onto a grid.
struct RasterizedCircle
{
    RasterizedCircle() : innerRadius(0.0), outerRadius(0.0) {}
    //! True if no grid point represents the circle (it lies entirely outside the grid).
    bool empty() const { return points.empty(); }
    std::vector<GridIndex> points;  //!< The grid points nearest to the circle, in row-major order.
    double innerRadius;             //!< Distance from the circle centre to the closest of those points.
    double outerRadius;             //!< Distance from the circle centre to the farthest of those points.
};

//! Finds the grid points that best represent a circle.
//!
//! Definition used: a grid point P "represents" the circle when P is the nearest grid point of at
//! least one point Q of the circle. The set of positions whose nearest grid point is P is P's unit
//! cell (the square of side 1 centred on P), so P qualifies exactly when the circle passes through
//! P's cell. This yields a gap-free outline, which a "distance to circle < threshold" rule does not
//! guarantee (it can miss cells that the circle clips near a corner).
class CircleRasterizer
{
public:
    //! \param circle   Circle in grid space. Centre and radius are real numbers, never snapped.
    //! \param gridSize Number of points along each side of the grid.
    //! Runs in O(gridSize + k) where k is the number of points found: one pass over the rows, no
    //! per-point distance tests (see the README for the derivation).
    static RasterizedCircle rasterize(const Circle2D& circle, int gridSize);
};

#endif // CircleRasterizer_h
