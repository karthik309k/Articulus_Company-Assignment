#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>

namespace
{
    //! Inclusive range of grid indices along one axis.
    struct IndexRange
    {
        IndexRange() : first(0), last(-1) {}
        bool empty() const { return first > last; }
        int first;
        int last;
    };

    //! Indices i in [0, gridSize-1] whose cell [i-0.5, i+0.5] overlaps the interval [low, high].
    IndexRange cellsOverlapping(double low, double high, int gridSize)
    {
        // Clamp in floating point first so huge values cannot overflow the int conversion.
        const double first = (std::max)(std::ceil(low - 0.5), 0.0);
        const double last = (std::min)(std::floor(high + 0.5), static_cast<double>(gridSize - 1));
        IndexRange range;
        if (first <= last) {
            range.first = static_cast<int>(first);
            range.last = static_cast<int>(last);
        }
        return range;
    }

    void appendRange(std::vector<GridIndex>& points, int row, const IndexRange& range)
    {
        for (int col = range.first; col <= range.last; ++col) {
            points.push_back(GridIndex(col, row));
        }
    }
}

RasterizedCircle CircleRasterizer::rasterize(const Circle2D& circle, int gridSize)
{
    RasterizedCircle result;
    const double r = circle.radius;
    if (gridSize <= 0 || r < 0.0) {
        return result;
    }
    const Point2D& c = circle.center;

    // Only rows whose band of cells reaches the circle's vertical extent can contain the circle.
    const IndexRange rows = cellsOverlapping(c.y - r, c.y + r, gridSize);
    for (int row = rows.first; row <= rows.last; ++row) {
        // Vertical offsets from the centre of the two edges of this row's band of cells.
        const double offsetA = std::fabs(row - 0.5 - c.y);
        const double offsetB = std::fabs(row + 0.5 - c.y);
        const bool bandCrossesCentre = (row - 0.5 <= c.y) && (c.y <= row + 0.5);
        const double nearest = bandCrossesCentre ? 0.0 : (std::min)(offsetA, offsetB);
        const double farthest = (std::min)(r, (std::max)(offsetA, offsetB));
        if (nearest > r) {
            continue;
        }
        // Inside the band the circle's horizontal half-chord shrinks monotonically as the vertical
        // offset grows, so over the band it sweeps exactly [narrow, wide] to each side of the centre.
        const double wide = std::sqrt((std::max)(0.0, r * r - nearest * nearest));
        const double narrow = std::sqrt((std::max)(0.0, r * r - farthest * farthest));
        IndexRange left = cellsOverlapping(c.x - wide, c.x - narrow, gridSize);
        IndexRange right = cellsOverlapping(c.x + narrow, c.x + wide, gridSize);
        // Near the top and bottom of the circle the two arcs may touch the same cell: emit it once.
        if (!left.empty() && !right.empty() && right.first <= left.last) {
            left.last = (std::max)(left.last, right.last);
            right = IndexRange();
        }
        appendRange(result.points, row, left);
        appendRange(result.points, row, right);
    }

    if (!result.points.empty()) {
        result.innerRadius = result.outerRadius = distanceBetween(c, Point2D(result.points[0].col, result.points[0].row));
        for (std::size_t i = 1; i < result.points.size(); ++i) {
            const double d = distanceBetween(c, Point2D(result.points[i].col, result.points[i].row));
            result.innerRadius = (std::min)(result.innerRadius, d);
            result.outerRadius = (std::max)(result.outerRadius, d);
        }
    }
    return result;
}
