#ifndef Geometry_h
#define Geometry_h

#include <cmath>

//! \file Geometry.h
//! Small value types shared by every module: points, circles and ellipses.
//! They carry no behaviour beyond construction, so they can be used in any coordinate space
//! (canvas pixels or logical grid units); the space is always stated by the code that uses them.

//! The constant pi.
static const double Pi = 3.14159265358979323846;

//! A point (or a 2D vector) with double precision coordinates.
struct Point2D
{
    Point2D() : x(0.0), y(0.0) {}
    Point2D(double px, double py) : x(px), y(py) {}
    double x;
    double y;
};

//! Euclidean distance between two points.
inline double distanceBetween(const Point2D& a, const Point2D& b)
{
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

//! A circle given by its center and radius.
struct Circle2D
{
    Circle2D() : radius(0.0) {}
    Circle2D(const Point2D& c, double r) : center(c), radius(r) {}
    Point2D center;
    double radius;
};

//! An ellipse given by its center, semi-axis lengths and orientation.
struct Ellipse2D
{
    Ellipse2D() : semiMajor(0.0), semiMinor(0.0), rotation(0.0) {}
    Point2D center;
    double semiMajor;   //!< Half the length of the long axis.
    double semiMinor;   //!< Half the length of the short axis.
    double rotation;    //!< Angle in radians of the long axis, measured from the +X axis, in (-pi/2, pi/2].
};

#endif // Geometry_h
