#ifndef EllipseFitter_h
#define EllipseFitter_h

#include <vector>
#include "Geometry.h"

//! Best fit ellipse through a set of points.
//!
//! Uses the direct least squares method of Fitzgibbon, Pilu and Fisher, in the numerically stable
//! formulation of Halir and Flusser: minimise the algebraic error of the conic
//! a x^2 + b xy + c y^2 + d x + e y + f = 0 under the constraint 4ac - b^2 = 1, which forces the
//! solution to be an ellipse (never a hyperbola or parabola) and reduces to a 3x3 eigenproblem.
//! It is non-iterative and always returns an ellipse when one exists. It minimises the algebraic,
//! not the geometric, distance, so for noisy data the result is the standard direct-fit ellipse.
class EllipseFitter
{
public:
    //! Fit an ellipse.
    //! \param points   Points to fit, in any consistent coordinate space.
    //! \param ellipse  Receives the fitted ellipse on success.
    //! \return false if fewer than 5 points are given or the points are degenerate (e.g. collinear).
    static bool fit(const std::vector<Point2D>& points, Ellipse2D& ellipse);
};

#endif // EllipseFitter_h
