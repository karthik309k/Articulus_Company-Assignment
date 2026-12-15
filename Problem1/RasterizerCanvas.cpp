#include "RasterizerCanvas.h"
#include <cstdlib>

namespace
{
    const unsigned char EscapeKey = 27;
}

RasterizerCanvas::RasterizerCanvas()
: _phase(Idle)
{
}

RasterizerCanvas::~RasterizerCanvas()
{
}

Point2D RasterizerCanvas::mouseToGrid(int x, int y) const
{
    return makeMapper().canvasToGrid(mouseToCanvas(x, y));
}

void RasterizerCanvas::beginCircle(const Point2D& center)
{
    _grid.clear();
    _result = RasterizedCircle();
    _circle = Circle2D(center, 0.0);
    _phase = Dragging;
}

void RasterizerCanvas::dragTo(const Point2D& boundary)
{
    _circle.radius = distanceBetween(_circle.center, boundary);
}

void RasterizerCanvas::endCircle()
{
    if (!(_circle.radius > 0.0)) {
        _phase = Idle;      // a click without a drag does not define a circle
        return;
    }
    _result = CircleRasterizer::rasterize(_circle, _grid.size());
    for (std::size_t i = 0; i < _result.points.size(); ++i) {
        _grid.setMarked(_result.points[i], true);
    }
    _phase = Rasterized;
}

void RasterizerCanvas::display()
{
    clear();
    const GridMapper mapper = makeMapper();
    drawGrid(mapper);
    if (_phase == Rasterized && !_result.empty()) {
        // The thin red circles bound the ring of highlighted points.
        drawGridCircle(mapper, Circle2D(_circle.center, _result.innerRadius), Style::Red, Style::ThinPen);
        drawGridCircle(mapper, Circle2D(_circle.center, _result.outerRadius), Style::Red, Style::ThinPen);
    }
    if (_phase != Idle) {
        drawGridCircle(mapper, _circle, Style::Blue, Style::ThickPen);
    }
    swapBuffers();
}

void RasterizerCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }
    const Point2D position = mouseToGrid(x, y);
    if (state == GLUT_DOWN) {
        beginCircle(position);
    } else if (_phase == Dragging) {
        dragTo(position);
        endCircle();
    }
    refresh();
}

void RasterizerCanvas::onMouseMove(int x, int y)
{
    if (_phase == Dragging) {
        dragTo(mouseToGrid(x, y));
        refresh();
    }
}

void RasterizerCanvas::onKeyboard(unsigned char key, int, int)
{
    if (key == EscapeKey) {
        std::exit(0);
    }
}
