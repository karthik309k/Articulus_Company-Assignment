#include "GridMapper.h"
#include <algorithm>

namespace
{
    // Keeps the scale positive when the window is minimised (zero size), avoiding divisions by zero.
    const double MinSpacing = 1e-6;
}

GridMapper::GridMapper(int gridSize, double canvasWidth, double canvasHeight)
: _gridSize(gridSize > 0 ? gridSize : 1)
{
    const double side = (std::min)(canvasWidth, canvasHeight);
    _spacing = (std::max)(side / _gridSize, MinSpacing);
    _left = (canvasWidth - _gridSize * _spacing) / 2.0;
    _top = (canvasHeight - _gridSize * _spacing) / 2.0;
}

Point2D GridMapper::canvasToGrid(const Point2D& p) const
{
    // Cell centres (the points) are half a cell in from the cell edges.
    return Point2D((p.x - _left) / _spacing - 0.5, (p.y - _top) / _spacing - 0.5);
}

Point2D GridMapper::gridToCanvas(const Point2D& g) const
{
    return Point2D(_left + (g.x + 0.5) * _spacing, _top + (g.y + 0.5) * _spacing);
}

double GridMapper::gridToCanvasLength(double gridLength) const
{
    return gridLength * _spacing;
}

double GridMapper::spacing() const
{
    return _spacing;
}

bool GridMapper::findGridIndex(const Point2D& canvasPoint, GridIndex& index) const
{
    const Point2D g = canvasToGrid(canvasPoint);
    // Round to the nearest grid point, i.e. find the unit cell [i-0.5, i+0.5) containing the position.
    const double col = std::floor(g.x + 0.5);
    const double row = std::floor(g.y + 0.5);
    if (col < 0.0 || row < 0.0 || col > _gridSize - 1 || row > _gridSize - 1) {
        return false;
    }
    index = GridIndex(static_cast<int>(col), static_cast<int>(row));
    return true;
}
