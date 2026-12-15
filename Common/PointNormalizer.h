#ifndef PointNormalizer_h
#define PointNormalizer_h

#include <vector>
#include "Geometry.h"

//! Moves a point cloud so its centroid is at the origin and scales it so its root-mean-square
//! distance from the origin is 1. Least squares fits solved in these normalised coordinates are
//! far better conditioned (squares of coordinates stay near 1), and the result is mapped back with
//! denormalize(). Results are identical in exact arithmetic for circles and ellipses, because both
//! are preserved by translation and uniform scaling.
class PointNormalizer
{
public:
    explicit PointNormalizer(const std::vector<Point2D>& points);
    //! False if all points coincide (there is no scale to normalise by).
    bool isValid() const;
    //! Map the whole cloud into normalised coordinates.
    std::vector<Point2D> normalized(const std::vector<Point2D>& points) const;
    //! Map a normalised position back to the original coordinates.
    Point2D denormalize(const Point2D& p) const;
    //! Map a normalised length back to the original coordinates.
    double denormalizeLength(double length) const;
private:
    Point2D _centroid;
    double _scale;
    bool _valid;
};

#endif // PointNormalizer_h
