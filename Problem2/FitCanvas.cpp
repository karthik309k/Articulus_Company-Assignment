#include "FitCanvas.h"
#include <cctype>
#include <cstdlib>
#include <iostream>
#include "CircleFitter.h"
#include "EllipseFitter.h"

namespace
{
    const unsigned char EscapeKey = 27;
}

FitCanvas::FitCanvas()
: _fit(NoFit)
{
}

FitCanvas::~FitCanvas()
{
}

void FitCanvas::display()
{
    clear();
    const GridMapper mapper = makeMapper();
    drawGrid(mapper);
    if (_fit == CircleFit) {
        drawGridCircle(mapper, _circle, Style::Red, Style::ThickPen);
    } else if (_fit == EllipseFit) {
        drawGridEllipse(mapper, _ellipse, Style::Red, Style::ThickPen);
    }
    swapBuffers();
}

void FitCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }
    GridIndex index;
    if (makeMapper().findGridIndex(mouseToCanvas(x, y), index)) {
        _grid.toggle(index);
        _fit = NoFit;
        refresh();
    }
}

void FitCanvas::showCircle()
{
    const std::vector<Point2D> points = _grid.markedPoints();
    if (CircleFitter::fit(points, _circle)) {
        _fit = CircleFit;
        std::cout << "Best fit circle through " << points.size() << " points: center ("
                  << _circle.center.x << ", " << _circle.center.y << "), radius " << _circle.radius
                  << " grid units, rms error " << CircleFitter::rmsError(points, _circle) << std::endl;
    } else {
        _fit = NoFit;
        std::cout << "No circle: select at least 3 points that are not on one line." << std::endl;
    }
}

void FitCanvas::showEllipse()
{
    const std::vector<Point2D> points = _grid.markedPoints();
    if (EllipseFitter::fit(points, _ellipse)) {
        _fit = EllipseFit;
        std::cout << "Best fit ellipse through " << points.size() << " points: center ("
                  << _ellipse.center.x << ", " << _ellipse.center.y << "), semi-axes " << _ellipse.semiMajor
                  << " and " << _ellipse.semiMinor << ", major axis angle " << _ellipse.rotation << " rad" << std::endl;
    } else {
        _fit = NoFit;
        std::cout << "No ellipse: select at least 5 points that are not on one line." << std::endl;
    }
}

void FitCanvas::reset()
{
    _grid.clear();
    _fit = NoFit;
}

void FitCanvas::onKeyboard(unsigned char key, int, int)
{
    switch (std::toupper(key)) {
    case 'G':
        showCircle();
        break;
    case 'E':
        showEllipse();
        break;
    case 'C':
        reset();
        break;
    case EscapeKey:
        std::exit(0);
        break;
    default:
        return;
    }
    refresh();
}
