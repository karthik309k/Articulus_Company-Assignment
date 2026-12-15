// Self-contained unit tests for the platform independent core (no GLUT, no test framework).
// Build and run with `make test` (see Makefile) or compile the files listed there by hand.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <utility>
#include <vector>

#include "CircleFitter.h"
#include "CircleRasterizer.h"
#include "EllipseFitter.h"
#include "Geometry.h"
#include "GridMapper.h"
#include "LinearAlgebra.h"
#include "PointGrid.h"

namespace
{
    int g_checks = 0;
    int g_failures = 0;

    void check(bool condition, const char* what, int line)
    {
        ++g_checks;
        if (!condition) {
            ++g_failures;
            std::printf("  FAIL (line %d): %s\n", line, what);
        }
    }
#define CHECK(cond) check((cond), #cond, __LINE__)

    // Deterministic pseudo random numbers so failures are reproducible.
    class Random
    {
    public:
        explicit Random(unsigned seed) : _state(seed) {}
        double uniform(double low, double high)
        {
            _state = _state * 1664525u + 1013904223u;
            return low + (high - low) * ((_state >> 8) / 16777216.0);
        }
    private:
        unsigned _state;
    };

    // ---- Independent oracle for the rasterizer ------------------------------------------------
    // A grid point qualifies iff the circle meets its unit cell, i.e. the distance from the circle
    // centre to the nearest point of the cell is <= r <= distance to the farthest point (corner).
    bool cellMeetsCircle(int col, int row, const Circle2D& c)
    {
        const double dx = std::fabs(col - c.center.x);
        const double dy = std::fabs(row - c.center.y);
        const double nearX = (std::max)(dx - 0.5, 0.0);
        const double nearY = (std::max)(dy - 0.5, 0.0);
        const double nearest = std::sqrt(nearX * nearX + nearY * nearY);
        const double farthest = std::sqrt((dx + 0.5) * (dx + 0.5) + (dy + 0.5) * (dy + 0.5));
        return nearest <= c.radius && c.radius <= farthest;
    }

    std::set<std::pair<int, int> > bruteForce(const Circle2D& c, int n)
    {
        std::set<std::pair<int, int> > s;
        for (int row = 0; row < n; ++row)
            for (int col = 0; col < n; ++col)
                if (cellMeetsCircle(col, row, c)) s.insert(std::make_pair(col, row));
        return s;
    }

    // Second oracle: sample the circle densely and take the nearest grid point of each sample.
    std::set<std::pair<int, int> > bySampling(const Circle2D& c, int n)
    {
        std::set<std::pair<int, int> > s;
        const int samples = 200000;
        for (int i = 0; i < samples; ++i) {
            const double a = 2.0 * Pi * i / samples;
            const double x = c.center.x + c.radius * std::cos(a);
            const double y = c.center.y + c.radius * std::sin(a);
            const int col = static_cast<int>(std::floor(x + 0.5));
            const int row = static_cast<int>(std::floor(y + 0.5));
            if (col >= 0 && col < n && row >= 0 && row < n) s.insert(std::make_pair(col, row));
        }
        return s;
    }

    std::set<std::pair<int, int> > asSet(const RasterizedCircle& r)
    {
        std::set<std::pair<int, int> > s;
        for (std::size_t i = 0; i < r.points.size(); ++i) s.insert(std::make_pair(r.points[i].col, r.points[i].row));
        return s;
    }

    // ---- Helpers for the fitters --------------------------------------------------------------
    std::vector<Point2D> sampleEllipse(const Ellipse2D& e, int count, double from, double to)
    {
        std::vector<Point2D> pts;
        for (int i = 0; i < count; ++i) {
            const double t = from + (to - from) * i / (std::max)(count - 1, 1);
            const double u = e.semiMajor * std::cos(t);
            const double v = e.semiMinor * std::sin(t);
            pts.push_back(Point2D(e.center.x + u * std::cos(e.rotation) - v * std::sin(e.rotation),
                                  e.center.y + u * std::sin(e.rotation) + v * std::cos(e.rotation)));
        }
        return pts;
    }

    // Implicit value of the ellipse at p: 0 on the ellipse, <1 inside.
    double ellipseLevel(const Ellipse2D& e, const Point2D& p)
    {
        const double dx = p.x - e.center.x;
        const double dy = p.y - e.center.y;
        const double u = dx * std::cos(e.rotation) + dy * std::sin(e.rotation);
        const double v = -dx * std::sin(e.rotation) + dy * std::cos(e.rotation);
        return (u * u) / (e.semiMajor * e.semiMajor) + (v * v) / (e.semiMinor * e.semiMinor);
    }

    double angleDifferenceModPi(double a, double b)
    {
        double d = std::fmod(std::fabs(a - b), Pi);
        return (std::min)(d, Pi - d);
    }

    // ---- Tests --------------------------------------------------------------------------------
    void testLinearAlgebra()
    {
        std::printf("linear algebra\n");
        Mat3 a;
        a.at(0, 0) = 4; a.at(0, 1) = 1; a.at(0, 2) = 2;
        a.at(1, 0) = 1; a.at(1, 1) = 5; a.at(1, 2) = 3;
        a.at(2, 0) = 2; a.at(2, 1) = 3; a.at(2, 2) = 6;
        Mat3 inv;
        CHECK(a.inverse(inv));
        const Mat3 id = a * inv;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                CHECK(std::fabs(id.at(r, c) - (r == c ? 1.0 : 0.0)) < 1e-12);

        Mat3 singular;
        singular.at(0, 0) = 1; singular.at(0, 1) = 2; singular.at(0, 2) = 3;
        singular.at(1, 0) = 2; singular.at(1, 1) = 4; singular.at(1, 2) = 6;
        singular.at(2, 0) = 0; singular.at(2, 1) = 1; singular.at(2, 2) = 1;
        CHECK(!singular.inverse(inv));

        // Eigen decomposition of a non-symmetric matrix with known spectrum {1, 2, 5}.
        Mat3 m;
        m.at(0, 0) = 2; m.at(0, 1) = 1; m.at(0, 2) = 0;
        m.at(1, 0) = 0; m.at(1, 1) = 1; m.at(1, 2) = 3;
        m.at(2, 0) = 0; m.at(2, 1) = 0; m.at(2, 2) = 5;
        double ev[3];
        CHECK(realEigenvalues(m, ev) == 3);
        std::sort(ev, ev + 3);
        CHECK(std::fabs(ev[0] - 1) < 1e-10 && std::fabs(ev[1] - 2) < 1e-10 && std::fabs(ev[2] - 5) < 1e-10);
        for (int i = 0; i < 3; ++i) {
            Vec3 v;
            CHECK(eigenvector(m, ev[i], v));
            const Vec3 mv = m * v;
            CHECK(std::fabs(mv[0] - ev[i] * v[0]) < 1e-9 && std::fabs(mv[1] - ev[i] * v[1]) < 1e-9 && std::fabs(mv[2] - ev[i] * v[2]) < 1e-9);
        }
        // Repeated eigenvalue.
        Mat3 d;
        d.at(0, 0) = 3; d.at(1, 1) = 3; d.at(2, 2) = 7;
        CHECK(realEigenvalues(d, ev) == 3);
        std::sort(ev, ev + 3);
        CHECK(std::fabs(ev[0] - 3) < 1e-6 && std::fabs(ev[1] - 3) < 1e-6 && std::fabs(ev[2] - 7) < 1e-9);
    }

    void testMapper()
    {
        std::printf("grid mapper\n");
        const GridMapper wide(20, 400, 300);   // limited by height: 15 px per cell, centred horizontally
        CHECK(std::fabs(wide.spacing() - 15.0) < 1e-12);
        const Point2D corner = wide.gridToCanvas(Point2D(0, 0));
        CHECK(std::fabs(corner.x - (50 + 7.5)) < 1e-9 && std::fabs(corner.y - 7.5) < 1e-9);
        Random rng(1);
        for (int i = 0; i < 100; ++i) {
            const Point2D g(rng.uniform(-3, 23), rng.uniform(-3, 23));
            const Point2D back = wide.canvasToGrid(wide.gridToCanvas(g));
            CHECK(std::fabs(back.x - g.x) < 1e-9 && std::fabs(back.y - g.y) < 1e-9);
        }
        GridIndex index;
        CHECK(wide.findGridIndex(wide.gridToCanvas(Point2D(3, 7)), index) && index.col == 3 && index.row == 7);
        CHECK(wide.findGridIndex(wide.gridToCanvas(Point2D(3.4, 7.4)), index) && index.col == 3 && index.row == 7);
        CHECK(wide.findGridIndex(wide.gridToCanvas(Point2D(3.6, 6.6)), index) && index.col == 4 && index.row == 7);
        CHECK(!wide.findGridIndex(Point2D(10, 150), index));      // left margin
        CHECK(!wide.findGridIndex(Point2D(200, 305), index));     // below the grid
        const GridMapper minimised(20, 0, 0);                     // must not divide by zero
        CHECK(minimised.spacing() > 0.0);
    }

    void testPointGrid()
    {
        std::printf("point grid\n");
        PointGrid grid(20);
        CHECK(grid.markedPoints().empty());
        grid.toggle(GridIndex(2, 3));
        grid.toggle(GridIndex(19, 19));
        grid.toggle(GridIndex(20, 0));      // outside: ignored
        grid.toggle(GridIndex(-1, 5));      // outside: ignored
        CHECK(grid.isMarked(GridIndex(2, 3)) && grid.markedPoints().size() == 2);
        grid.toggle(GridIndex(2, 3));
        CHECK(!grid.isMarked(GridIndex(2, 3)) && grid.markedPoints().size() == 1);
        grid.clear();
        CHECK(grid.markedPoints().empty());
    }

    void testRasterizerAgainstBruteForce()
    {
        std::printf("rasterizer vs brute force (random circles)\n");
        Random rng(42);
        int mismatches = 0;
        for (int trial = 0; trial < 20000; ++trial) {
            const Circle2D c(Point2D(rng.uniform(-8, 28), rng.uniform(-8, 28)), rng.uniform(0.01, 30));
            const RasterizedCircle r = CircleRasterizer::rasterize(c, 20);
            const std::set<std::pair<int, int> > expected = bruteForce(c, 20);
            if (asSet(r) != expected) ++mismatches;
            CHECK(r.points.size() == asSet(r).size());     // no duplicates emitted
            if (!r.empty()) {
                CHECK(r.innerRadius <= r.outerRadius);
                CHECK(r.outerRadius - r.innerRadius <= std::sqrt(2.0) + 1e-9);
            }
        }
        CHECK(mismatches == 0);
        std::printf("  mismatches: %d\n", mismatches);
    }

    void testRasterizerAgainstSampling()
    {
        std::printf("rasterizer vs dense sampling of the circle (definition check)\n");
        Random rng(7);
        for (int trial = 0; trial < 60; ++trial) {
            const Circle2D c(Point2D(rng.uniform(2, 17), rng.uniform(2, 17)), rng.uniform(0.2, 9));
            const std::set<std::pair<int, int> > sampled = bySampling(c, 20);
            const std::set<std::pair<int, int> > got = asSet(CircleRasterizer::rasterize(c, 20));
            // Sampling can only miss a cell clipped by a vanishingly short arc, never invent one.
            CHECK(std::includes(got.begin(), got.end(), sampled.begin(), sampled.end()));
            CHECK(got.size() <= sampled.size() + 2);
        }
    }

    void testRasterizerSpecialCases()
    {
        std::printf("rasterizer special cases\n");
        // Circle entirely outside the grid.
        CHECK(CircleRasterizer::rasterize(Circle2D(Point2D(100, 100), 3), 20).empty());
        // Circle enclosing the whole grid without touching it.
        CHECK(CircleRasterizer::rasterize(Circle2D(Point2D(9.5, 9.5), 100), 20).empty());
        // Tiny circle in the middle of a cell: exactly that grid point.
        const RasterizedCircle tiny = CircleRasterizer::rasterize(Circle2D(Point2D(5.1, 6.9), 0.05), 20);
        CHECK(tiny.points.size() == 1 && tiny.points[0].col == 5 && tiny.points[0].row == 7);
        // Circle of radius 5 centred on a grid point: the 4 axis points are included.
        const std::set<std::pair<int, int> > s = asSet(CircleRasterizer::rasterize(Circle2D(Point2D(10, 10), 5), 20));
        CHECK(s.count(std::make_pair(15, 10)) && s.count(std::make_pair(5, 10)) && s.count(std::make_pair(10, 15)) && s.count(std::make_pair(10, 5)));
        CHECK(!s.count(std::make_pair(10, 10)));
        // 8-fold symmetry of the result for a centred circle.
        for (std::set<std::pair<int, int> >::const_iterator it = s.begin(); it != s.end(); ++it) {
            CHECK(s.count(std::make_pair(20 - it->first, it->second)));
            CHECK(s.count(std::make_pair(it->second, it->first)));
        }
        // Degenerate input.
        CHECK(CircleRasterizer::rasterize(Circle2D(Point2D(5, 5), -1), 20).empty());
        CHECK(CircleRasterizer::rasterize(Circle2D(Point2D(5, 5), 2), 0).empty());
    }

    void testCircleFitter()
    {
        std::printf("circle fitter\n");
        Random rng(3);
        // Exact data: recovered to near machine precision, from 3 points up.
        for (int trial = 0; trial < 500; ++trial) {
            const Circle2D truth(Point2D(rng.uniform(0, 19), rng.uniform(0, 19)), rng.uniform(0.5, 12));
            const int n = 3 + trial % 12;
            std::vector<Point2D> pts;
            const double start = rng.uniform(0, 6);
            for (int i = 0; i < n; ++i) {
                const double a = start + 2.0 * Pi * i / n * 0.9 + rng.uniform(0, 0.05);
                pts.push_back(Point2D(truth.center.x + truth.radius * std::cos(a), truth.center.y + truth.radius * std::sin(a)));
            }
            Circle2D fit;
            if (!CircleFitter::fit(pts, fit)) { CHECK(false); continue; }
            CHECK(std::fabs(fit.center.x - truth.center.x) < 1e-6 * (1 + truth.radius));
            CHECK(std::fabs(fit.center.y - truth.center.y) < 1e-6 * (1 + truth.radius));
            CHECK(std::fabs(fit.radius - truth.radius) < 1e-6 * (1 + truth.radius));
        }
        // Noisy data on a short arc: the geometric refinement must be a local minimum of the true
        // cost, and no worse than the plain algebraic estimate would be.
        for (int trial = 0; trial < 200; ++trial) {
            const Circle2D truth(Point2D(10, 10), 6);
            std::vector<Point2D> pts;
            for (int i = 0; i < 8; ++i) {
                const double a = 0.3 + 1.2 * i / 7.0;
                const double r = truth.radius + rng.uniform(-0.15, 0.15);
                pts.push_back(Point2D(10 + r * std::cos(a), 10 + r * std::sin(a)));
            }
            Circle2D fit;
            CHECK(CircleFitter::fit(pts, fit));
            const double best = CircleFitter::rmsError(pts, fit);
            const double nudges[8][2] = { {1e-3, 0}, {-1e-3, 0}, {0, 1e-3}, {0, -1e-3}, {1e-3, 1e-3}, {-1e-3, -1e-3}, {1e-3, -1e-3}, {-1e-3, 1e-3} };
            for (int k = 0; k < 8; ++k) {
                // Any nearby circle (centre moved, radius re-optimised) must fit no better.
                Circle2D other(Point2D(fit.center.x + nudges[k][0], fit.center.y + nudges[k][1]), 0.0);
                double mean = 0;
                for (std::size_t i = 0; i < pts.size(); ++i) mean += distanceBetween(pts[i], other.center) / pts.size();
                other.radius = mean;
                CHECK(CircleFitter::rmsError(pts, other) >= best - 1e-12);
            }
        }
        // Lattice points as the UI will produce them.
        std::vector<Point2D> lattice;
        lattice.push_back(Point2D(5, 10)); lattice.push_back(Point2D(15, 10));
        lattice.push_back(Point2D(10, 5)); lattice.push_back(Point2D(10, 15));
        Circle2D fit;
        CHECK(CircleFitter::fit(lattice, fit));
        CHECK(std::fabs(fit.center.x - 10) < 1e-9 && std::fabs(fit.center.y - 10) < 1e-9 && std::fabs(fit.radius - 5) < 1e-9);
        // Degenerate inputs.
        std::vector<Point2D> few(lattice.begin(), lattice.begin() + 2);
        CHECK(!CircleFitter::fit(few, fit));
        std::vector<Point2D> line;
        for (int i = 0; i < 6; ++i) line.push_back(Point2D(i, 2 * i + 1));
        CHECK(!CircleFitter::fit(line, fit));
        std::vector<Point2D> horizontal;
        for (int i = 0; i < 20; ++i) horizontal.push_back(Point2D(i, 7));
        CHECK(!CircleFitter::fit(horizontal, fit));
        CHECK(!CircleFitter::fit(std::vector<Point2D>(), fit));
        // Nearly collinear lattice points are still fitted (large but finite radius).
        std::vector<Point2D> nearLine;
        nearLine.push_back(Point2D(0, 0)); nearLine.push_back(Point2D(19, 0)); nearLine.push_back(Point2D(10, 1));
        CHECK(CircleFitter::fit(nearLine, fit) && fit.radius > 40 && fit.radius < 60);
    }

    void testEllipseFitter()
    {
        std::printf("ellipse fitter\n");
        Random rng(11);
        for (int trial = 0; trial < 2000; ++trial) {
            Ellipse2D truth;
            truth.center = Point2D(rng.uniform(3, 16), rng.uniform(3, 16));
            truth.semiMajor = rng.uniform(2, 9);
            truth.semiMinor = truth.semiMajor * rng.uniform(0.25, 1.0);
            truth.rotation = rng.uniform(-Pi / 2, Pi / 2);
            const int n = 5 + trial % 40;
            const bool fullEllipse = (trial % 2 == 0);
            const std::vector<Point2D> pts = sampleEllipse(truth, n, 0.4, fullEllipse ? 0.4 + 2 * Pi * (n - 1.0) / n : 0.4 + 2.5);
            Ellipse2D fit;
            if (!EllipseFitter::fit(pts, fit)) { CHECK(false); continue; }
            // Every data point must lie on the fitted ellipse (exact data -> exact fit).
            double worst = 0;
            for (std::size_t i = 0; i < pts.size(); ++i) worst = (std::max)(worst, std::fabs(ellipseLevel(fit, pts[i]) - 1.0));
            CHECK(worst < 1e-6);
            CHECK(fit.semiMajor >= fit.semiMinor);
            CHECK(fit.rotation > -Pi / 2 - 1e-12 && fit.rotation <= Pi / 2 + 1e-12);
            if (fullEllipse && n >= 8 && truth.semiMinor < 0.97 * truth.semiMajor) {
                CHECK(std::fabs(fit.center.x - truth.center.x) < 1e-5 && std::fabs(fit.center.y - truth.center.y) < 1e-5);
                CHECK(std::fabs(fit.semiMajor - truth.semiMajor) < 1e-5 && std::fabs(fit.semiMinor - truth.semiMinor) < 1e-5);
                CHECK(angleDifferenceModPi(fit.rotation, truth.rotation) < 1e-5);
            }
        }
        // A circle is an ellipse with equal axes.
        std::vector<Point2D> ring;
        for (int i = 0; i < 12; ++i) ring.push_back(Point2D(8 + 3 * std::cos(i * 0.5), 9 + 3 * std::sin(i * 0.5)));
        Ellipse2D fit;
        CHECK(EllipseFitter::fit(ring, fit));
        CHECK(std::fabs(fit.semiMajor - 3) < 1e-6 && std::fabs(fit.semiMinor - 3) < 1e-6);
        // Noisy data stays a sane ellipse near the truth.
        Ellipse2D truth;
        truth.center = Point2D(10, 10); truth.semiMajor = 7; truth.semiMinor = 3; truth.rotation = 0.6;
        for (int trial = 0; trial < 200; ++trial) {
            std::vector<Point2D> pts = sampleEllipse(truth, 24, 0, 2 * Pi * 23.0 / 24);
            for (std::size_t i = 0; i < pts.size(); ++i) { pts[i].x += rng.uniform(-0.1, 0.1); pts[i].y += rng.uniform(-0.1, 0.1); }
            CHECK(EllipseFitter::fit(pts, fit));
            CHECK(std::fabs(fit.center.x - 10) < 0.2 && std::fabs(fit.center.y - 10) < 0.2);
            CHECK(std::fabs(fit.semiMajor - 7) < 0.3 && std::fabs(fit.semiMinor - 3) < 0.3);
            CHECK(angleDifferenceModPi(fit.rotation, 0.6) < 0.05);
        }
        // Degenerate inputs.
        std::vector<Point2D> four(ring.begin(), ring.begin() + 4);
        CHECK(!EllipseFitter::fit(four, fit));
        std::vector<Point2D> line;
        for (int i = 0; i < 9; ++i) line.push_back(Point2D(i, 3 * i - 2));
        CHECK(!EllipseFitter::fit(line, fit));
    }
}

int main()
{
    testLinearAlgebra();
    testMapper();
    testPointGrid();
    testRasterizerAgainstBruteForce();
    testRasterizerAgainstSampling();
    testRasterizerSpecialCases();
    testCircleFitter();
    testEllipseFitter();
    std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
