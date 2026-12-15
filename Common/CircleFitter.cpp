#include "CircleFitter.h"
#include <algorithm>
#include <cmath>
#include "LinearAlgebra.h"
#include "PointNormalizer.h"

namespace
{
    const std::size_t MinPoints = 3;
    // Points whose covariance has a smaller/larger eigenvalue ratio than this lie on a line.
    const double CollinearRatio = 1e-10;
    // Levenberg-Marquardt controls (all in normalised units, where the point cloud has RMS radius 1).
    const int MaxIterations = 100;
    const double InitialDamping = 1e-3;
    const double DampingDecrease = 0.1;
    const double DampingIncrease = 10.0;
    const double MinDamping = 1e-12;
    const double MaxDamping = 1e12;
    const double StepTolerance = 1e-14;
    // A point closer than this to the trial centre has no defined direction; it is skipped.
    const double MinDistance = 1e-300;

    //! True if the (centred) points all lie, to working precision, on one line.
    bool isNearlyCollinear(const std::vector<Point2D>& centred)
    {
        double sxx = 0.0, sxy = 0.0, syy = 0.0;
        for (std::size_t i = 0; i < centred.size(); ++i) {
            sxx += centred[i].x * centred[i].x;
            sxy += centred[i].x * centred[i].y;
            syy += centred[i].y * centred[i].y;
        }
        // Eigenvalues of the 2x2 covariance matrix: the spread along and across the best line.
        const double mean = 0.5 * (sxx + syy);
        const double deviation = std::sqrt(0.25 * (sxx - syy) * (sxx - syy) + sxy * sxy);
        return mean - deviation <= CollinearRatio * (mean + deviation);
    }

    //! Kasa fit: minimise sum (x^2 + y^2 + a x + b y + c)^2, which is linear in (a, b, c).
    //! Setting the gradient to zero gives a 3x3 linear system (the normal equations).
    bool fitAlgebraic(const std::vector<Point2D>& pts, Circle2D& circle)
    {
        double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0, syy = 0.0, sz = 0.0, szx = 0.0, szy = 0.0;
        for (std::size_t i = 0; i < pts.size(); ++i) {
            const double x = pts[i].x;
            const double y = pts[i].y;
            const double z = x * x + y * y;
            sx += x; sy += y; sxx += x * x; sxy += x * y; syy += y * y;
            sz += z; szx += z * x; szy += z * y;
        }
        Mat3 normal;
        normal.at(0, 0) = sxx; normal.at(0, 1) = sxy; normal.at(0, 2) = sx;
        normal.at(1, 0) = sxy; normal.at(1, 1) = syy; normal.at(1, 2) = sy;
        normal.at(2, 0) = sx;  normal.at(2, 1) = sy;  normal.at(2, 2) = static_cast<double>(pts.size());
        Vec3 coefficients;
        if (!solve(normal, Vec3(-szx, -szy, -sz), coefficients)) {
            return false;
        }
        // x^2 + y^2 + a x + b y + c = 0  <=>  (x + a/2)^2 + (y + b/2)^2 = a^2/4 + b^2/4 - c
        const double cx = -0.5 * coefficients[0];
        const double cy = -0.5 * coefficients[1];
        const double radiusSquared = cx * cx + cy * cy - coefficients[2];
        if (!(radiusSquared > 0.0)) {
            return false;
        }
        circle = Circle2D(Point2D(cx, cy), std::sqrt(radiusSquared));
        return true;
    }

    //! Cost of a trial centre. For a fixed centre the best radius is the mean distance, so the
    //! radius is eliminated and the problem has only the two unknowns (cx, cy).
    struct Evaluation
    {
        double meanDistance;    // the optimal radius for this centre
        double cost;            // sum of squared orthogonal distances to that circle
    };

    Evaluation evaluate(const std::vector<Point2D>& pts, const Point2D& centre)
    {
        double sum = 0.0;
        for (std::size_t i = 0; i < pts.size(); ++i) {
            sum += distanceBetween(pts[i], centre);
        }
        Evaluation e;
        e.meanDistance = sum / pts.size();
        e.cost = 0.0;
        for (std::size_t i = 0; i < pts.size(); ++i) {
            const double residual = distanceBetween(pts[i], centre) - e.meanDistance;
            e.cost += residual * residual;
        }
        return e;
    }

    //! J^T J and J^T f of the residuals f_i = d_i - mean(d), with d_i = |p_i - c|.
    //! d d_i / dc is the unit vector u_i from p_i towards c, so row i of J is u_i - mean(u).
    struct NormalEquations
    {
        double a00, a01, a11;   // J^T J
        double g0, g1;          // J^T f
    };

    NormalEquations buildNormalEquations(const std::vector<Point2D>& pts, const Point2D& centre)
    {
        const std::size_t n = pts.size();
        std::vector<double> distances(n);
        std::vector<Point2D> units(n);
        double meanDistance = 0.0;
        Point2D meanUnit;
        for (std::size_t i = 0; i < n; ++i) {
            distances[i] = distanceBetween(pts[i], centre);
            if (distances[i] > MinDistance) {
                units[i] = Point2D((centre.x - pts[i].x) / distances[i], (centre.y - pts[i].y) / distances[i]);
            }
            meanDistance += distances[i] / n;
            meanUnit.x += units[i].x / n;
            meanUnit.y += units[i].y / n;
        }
        NormalEquations ne = { 0.0, 0.0, 0.0, 0.0, 0.0 };
        for (std::size_t i = 0; i < n; ++i) {
            const double jx = units[i].x - meanUnit.x;
            const double jy = units[i].y - meanUnit.y;
            const double f = distances[i] - meanDistance;
            ne.a00 += jx * jx; ne.a01 += jx * jy; ne.a11 += jy * jy;
            ne.g0 += jx * f;   ne.g1 += jy * f;
        }
        return ne;
    }

    //! Levenberg-Marquardt: repeatedly solve (J^T J + damping I) step = -J^T f. A step that lowers
    //! the cost is accepted and the damping relaxed (towards Gauss-Newton); a step that does not is
    //! rejected and the damping raised (towards a short gradient descent step).
    void refineCentre(const std::vector<Point2D>& pts, Point2D& centre)
    {
        double damping = InitialDamping;
        Evaluation current = evaluate(pts, centre);
        for (int iteration = 0; iteration < MaxIterations; ++iteration) {
            const NormalEquations ne = buildNormalEquations(pts, centre);
            bool improved = false;
            double stepLength = 0.0;
            while (damping <= MaxDamping) {
                const double m00 = ne.a00 + damping;
                const double m11 = ne.a11 + damping;
                const double det = m00 * m11 - ne.a01 * ne.a01;
                const double dx = (-ne.g0 * m11 + ne.g1 * ne.a01) / det;
                const double dy = (-ne.g1 * m00 + ne.g0 * ne.a01) / det;
                const Point2D trial(centre.x + dx, centre.y + dy);
                const Evaluation e = evaluate(pts, trial);
                if (e.cost < current.cost) {
                    centre = trial;
                    current = e;
                    damping = (std::max)(damping * DampingDecrease, MinDamping);
                    stepLength = std::sqrt(dx * dx + dy * dy);
                    improved = true;
                    break;
                }
                damping *= DampingIncrease;
            }
            if (!improved || stepLength < StepTolerance) {
                break;
            }
        }
    }
}

bool CircleFitter::fit(const std::vector<Point2D>& points, Circle2D& circle)
{
    if (points.size() < MinPoints) {
        return false;
    }
    const PointNormalizer normalizer(points);
    if (!normalizer.isValid()) {
        return false;
    }
    const std::vector<Point2D> pts = normalizer.normalized(points);
    if (isNearlyCollinear(pts)) {
        return false;
    }
    Circle2D fitted;
    if (!fitAlgebraic(pts, fitted)) {
        return false;
    }
    refineCentre(pts, fitted.center);
    fitted.radius = evaluate(pts, fitted.center).meanDistance;
    circle = Circle2D(normalizer.denormalize(fitted.center), normalizer.denormalizeLength(fitted.radius));
    return true;
}

double CircleFitter::rmsError(const std::vector<Point2D>& points, const Circle2D& circle)
{
    if (points.empty()) {
        return 0.0;
    }
    double sum = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const double residual = distanceBetween(points[i], circle.center) - circle.radius;
        sum += residual * residual;
    }
    return std::sqrt(sum / points.size());
}
