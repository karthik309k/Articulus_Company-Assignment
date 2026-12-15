#include "EllipseFitter.h"
#include <cmath>
#include "LinearAlgebra.h"
#include "PointNormalizer.h"

namespace
{
    const std::size_t MinPoints = 5;

    //! Coefficients of a x^2 + b xy + c y^2 + d x + e y + f = 0.
    struct Conic
    {
        double a, b, c, d, e, f;
    };

    //! Direct least squares fit of an ellipse-constrained conic (Halir & Flusser formulation).
    //!
    //! With design matrix D = [D1 D2], D1 = [x^2, xy, y^2] and D2 = [x, y, 1], the scatter matrix
    //! D^T D splits into the blocks S1 = D1^T D1, S2 = D1^T D2, S3 = D2^T D2. Eliminating the linear
    //! part a2 = T a1 with T = -S3^-1 S2^T leaves a 3x3 problem for the quadratic part a1:
    //!     (S1 + S2 T) a1 = mu C1 a1,   C1 = [[0,0,2],[0,-1,0],[2,0,0]]  (the constraint 4ac - b^2)
    //! Exactly one eigenvector of C1^-1 (S1 + S2 T) satisfies 4ac - b^2 > 0; it is the best ellipse.
    bool fitConic(const std::vector<Point2D>& pts, Conic& conic)
    {
        Mat3 s1, s2, s3;
        for (std::size_t k = 0; k < pts.size(); ++k) {
            const double x = pts[k].x;
            const double y = pts[k].y;
            const double d1[3] = { x * x, x * y, y * y };
            const double d2[3] = { x, y, 1.0 };
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    s1.at(i, j) += d1[i] * d1[j];
                    s2.at(i, j) += d1[i] * d2[j];
                    s3.at(i, j) += d2[i] * d2[j];
                }
            }
        }
        Mat3 s3Inverse;
        if (!s3.inverse(s3Inverse)) {
            return false;   // collinear points: no conic is determined
        }
        const Mat3 t = (s3Inverse * s2.transposed()) * -1.0;
        const Mat3 m = s1 + s2 * t;
        // Left-multiply by C1^-1 = [[0,0,1/2],[0,-1,0],[1/2,0,0]].
        Mat3 reduced;
        for (int col = 0; col < 3; ++col) {
            reduced.at(0, col) = 0.5 * m.at(2, col);
            reduced.at(1, col) = -m.at(1, col);
            reduced.at(2, col) = 0.5 * m.at(0, col);
        }
        double eigenvalues[3];
        const int count = realEigenvalues(reduced, eigenvalues);
        bool found = false;
        double bestCondition = 0.0;
        Vec3 best;
        for (int i = 0; i < count; ++i) {
            Vec3 candidate;
            if (!eigenvector(reduced, eigenvalues[i], candidate)) {
                continue;
            }
            const double condition = 4.0 * candidate[0] * candidate[2] - candidate[1] * candidate[1];
            if (condition > bestCondition) {
                bestCondition = condition;
                best = candidate;
                found = true;
            }
        }
        if (!found) {
            return false;
        }
        const Vec3 a2 = t * best;
        conic.a = best[0]; conic.b = best[1]; conic.c = best[2];
        conic.d = a2[0];   conic.e = a2[1];   conic.f = a2[2];
        return true;
    }

    //! Convert an ellipse-type conic (4ac - b^2 > 0) to centre, semi-axes and orientation.
    bool conicToEllipse(Conic q, Ellipse2D& ellipse)
    {
        // Choose the overall sign that makes the quadratic form positive definite.
        if (q.a + q.c < 0.0) {
            q.a = -q.a; q.b = -q.b; q.c = -q.c; q.d = -q.d; q.e = -q.e; q.f = -q.f;
        }
        const double det = 4.0 * q.a * q.c - q.b * q.b;
        if (!(det > 0.0)) {
            return false;
        }
        // The centre is where the gradient vanishes: [2a b; b 2c] [x0; y0] = [-d; -e].
        const double x0 = (q.b * q.e - 2.0 * q.c * q.d) / det;
        const double y0 = (q.b * q.d - 2.0 * q.a * q.e) / det;
        // Shifted to the centre the equation reads  a u^2 + b uv + c v^2 = -f0.
        const double f0 = q.f + 0.5 * (q.d * x0 + q.e * y0);
        if (!(f0 < 0.0)) {
            return false;   // imaginary ellipse
        }
        // Eigen-decomposition of the symmetric form [[a, b/2], [b/2, c]].
        const double mean = 0.5 * (q.a + q.c);
        const double deviation = std::sqrt(0.25 * (q.a - q.c) * (q.a - q.c) + 0.25 * q.b * q.b);
        const double largest = mean + deviation;     // strong curvature  -> short axis
        const double smallest = mean - deviation;    // weak curvature    -> long axis
        // The eigenvector of the largest eigenvalue points along the short axis; the long axis is
        // perpendicular to it.
        double rotation = 0.5 * std::atan2(q.b, q.a - q.c) + 0.5 * Pi;
        if (rotation > 0.5 * Pi) {
            rotation -= Pi;
        }
        ellipse.center = Point2D(x0, y0);
        ellipse.semiMajor = std::sqrt(-f0 / smallest);
        ellipse.semiMinor = std::sqrt(-f0 / largest);
        ellipse.rotation = rotation;
        return true;
    }
}

bool EllipseFitter::fit(const std::vector<Point2D>& points, Ellipse2D& ellipse)
{
    if (points.size() < MinPoints) {
        return false;
    }
    const PointNormalizer normalizer(points);
    if (!normalizer.isValid()) {
        return false;
    }
    Conic conic;
    if (!fitConic(normalizer.normalized(points), conic)) {
        return false;
    }
    Ellipse2D fitted;
    if (!conicToEllipse(conic, fitted)) {
        return false;
    }
    fitted.center = normalizer.denormalize(fitted.center);
    fitted.semiMajor = normalizer.denormalizeLength(fitted.semiMajor);
    fitted.semiMinor = normalizer.denormalizeLength(fitted.semiMinor);
    ellipse = fitted;
    return true;
}
