#include "PointNormalizer.h"
#include <cmath>

namespace
{
    // RMS spreads below this are considered "all points identical".
    const double MinScale = 1e-12;
}

PointNormalizer::PointNormalizer(const std::vector<Point2D>& points)
: _scale(1.0)
, _valid(false)
{
    if (points.empty()) {
        return;
    }
    double sumX = 0.0;
    double sumY = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        sumX += points[i].x;
        sumY += points[i].y;
    }
    _centroid = Point2D(sumX / points.size(), sumY / points.size());
    double sumSquares = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const double d = distanceBetween(points[i], _centroid);
        sumSquares += d * d;
    }
    const double rms = std::sqrt(sumSquares / points.size());
    if (rms > MinScale) {
        _scale = rms;
        _valid = true;
    }
}

bool PointNormalizer::isValid() const
{
    return _valid;
}

std::vector<Point2D> PointNormalizer::normalized(const std::vector<Point2D>& points) const
{
    std::vector<Point2D> result;
    result.reserve(points.size());
    for (std::size_t i = 0; i < points.size(); ++i) {
        result.push_back(Point2D((points[i].x - _centroid.x) / _scale, (points[i].y - _centroid.y) / _scale));
    }
    return result;
}

Point2D PointNormalizer::denormalize(const Point2D& p) const
{
    return Point2D(p.x * _scale + _centroid.x, p.y * _scale + _centroid.y);
}

double PointNormalizer::denormalizeLength(double length) const
{
    return length * _scale;
}
