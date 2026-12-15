
#include "Canvas.h"
#include <algorithm>
#include <cmath>

std::unique_ptr<Canvas> Canvas::_instance;

namespace
{
    const double Pi = 3.14159265358979323846;
    // Curves are drawn as polygons. The polygon may stray from the true curve by at most this many pixels...
    const double ChordTolerance = 0.25;
    // ... but never has fewer than this many sides (the skeleton's value) ...
    const int MinSegments = 72;
    // ... nor more than this many (guards against absurd radii).
    const int MaxSegments = 20000;

    //! Number of polygon sides needed so a curve of the given radius deviates less than ChordTolerance.
    //! A chord spanning angle a lies at most radius*(1-cos(a/2)) from the arc.
    int segmentsFor(double radius)
    {
        if (!(radius > ChordTolerance)) {
            return MinSegments;
        }
        const double halfAngle = std::acos(1.0 - ChordTolerance / radius);
        const double segments = Pi / halfAngle;
        if (!(segments < MaxSegments)) {
            return MaxSegments;
        }
        return (std::max)(MinSegments, static_cast<int>(std::ceil(segments)));
    }
}

Canvas::Canvas()
: _width(0)
, _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::setLineWidth(GLfloat width)
{
    glLineWidth(width);
}

void Canvas::emitVertex(double x, double y) const
{
    // Canvas pixel (x,y) has its centre at (x+0.5, y+0.5); OpenGL's Y axis points up instead of down.
    glVertex2d(x + 0.5, static_cast<double>(_height) - y - 0.5);
}

void Canvas::drawPoint(double cx, double cy, GLubyte red, GLubyte green, GLubyte blue)
{
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    emitVertex(cx, cy);
    glEnd();
}

void Canvas::drawCircle(double cx, double cy, double radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawEllipse(cx, cy, radius, radius, 0.0, red, green, blue);
}

void Canvas::drawEllipse(double cx, double cy, double semiAxisU, double semiAxisV, double rotation,
                         GLubyte red, GLubyte green, GLubyte blue)
{
    const int segments = segmentsFor((std::max)(semiAxisU, semiAxisV));
    const double deltaAngle = 2.0 * Pi / segments;
    const double cosR = std::cos(rotation);
    const double sinR = std::sin(rotation);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segments; ++i) {
        const double u = semiAxisU * std::cos(i * deltaAngle);
        const double v = semiAxisV * std::sin(i * deltaAngle);
        emitVertex(cx + u * cosR - v * sinR, cy + u * sinR + v * cosR);
    }
    glEnd();
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void Canvas::onMouseMove(int, int)
{
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    Canvas::GetInstance().reshape(width, height);
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMove(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat pointSize = 10.0f;
    static const GLfloat lineWidth = 1.3f;
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = height;
    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(pointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(lineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
