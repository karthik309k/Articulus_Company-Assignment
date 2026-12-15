#include "GridCanvas.h"

GridCanvas::GridCanvas(int gridSize)
: _grid(gridSize)
{
}

GridCanvas::~GridCanvas()
{
}

GridMapper GridCanvas::makeMapper() const
{
    return GridMapper(_grid.size(), _width, _height);
}

Point2D GridCanvas::mouseToCanvas(int x, int y)
{
    return Point2D(x, y);
}

void GridCanvas::drawGrid(const GridMapper& mapper)
{
    for (int row = 0; row < _grid.size(); ++row) {
        for (int col = 0; col < _grid.size(); ++col) {
            const Color& color = _grid.isMarked(GridIndex(col, row)) ? Style::Blue : Style::Gray;
            const Point2D p = mapper.gridToCanvas(Point2D(col, row));
            drawPoint(p.x, p.y, color.red, color.green, color.blue);
        }
    }
}

void GridCanvas::drawGridCircle(const GridMapper& mapper, const Circle2D& circle, const Color& color, float penWidth)
{
    const Point2D c = mapper.gridToCanvas(circle.center);
    setLineWidth(penWidth);
    drawCircle(c.x, c.y, mapper.gridToCanvasLength(circle.radius), color.red, color.green, color.blue);
}

void GridCanvas::drawGridEllipse(const GridMapper& mapper, const Ellipse2D& ellipse, const Color& color, float penWidth)
{
    const Point2D c = mapper.gridToCanvas(ellipse.center);
    setLineWidth(penWidth);
    drawEllipse(c.x, c.y, mapper.gridToCanvasLength(ellipse.semiMajor), mapper.gridToCanvasLength(ellipse.semiMinor),
                ellipse.rotation, color.red, color.green, color.blue);
}
