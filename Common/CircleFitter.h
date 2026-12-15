#ifndef CircleFitter_h
#define CircleFitter_h

#include <vector>
#include "Geometry.h"

//! Best fit circle through a set of points.
//!
//! "Best" means the circle minimising the sum of squared geometric (orthogonal) distances from the
//! points to the circle, sum_i (|p_i - c| - r)^2. The problem is not linear, so it is solved in two
//! stages: a closed form algebraic estimate (Kasa) as starting point, then Levenberg-Marquardt
//! refinement of the geometric error. See the README for the derivation.
class CircleFitter
{
public:
    //! Fit a circle.
    //! \param points   Points to fit, in any consistent coordinate space.
    //! \param circle   Receives the fitted circle on success.
    //! \return false if fewer than 3 points are given or the points are (nearly) collinear, in which
    //!         case no finite circle represents them.
    static bool fit(const std::vector<Point2D>& points, Circle2D& circle);
    //! Root mean square of the orthogonal distances from the points to the circle.
    static double rmsError(const std::vector<Point2D>& points, const Circle2D& circle);
};

#endif // CircleFitter_h
