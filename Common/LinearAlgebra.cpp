#include "LinearAlgebra.h"
#include <algorithm>
#include <cmath>

namespace
{
    // |det| below this fraction of norm^3 means "singular to working precision".
    const double SingularTolerance = 1e-12;
    // A cubic whose discriminant is below this fraction of its natural scale is treated as having
    // only real roots (the callers know their matrices have real spectra; this absorbs round-off).
    const double ComplexRootTolerance = 1e-8;
    // Number of Newton polishing steps applied to each eigenvalue.
    const int PolishSteps = 3;
    // Smallest cross product length accepted as a direction.
    const double MinDirectionLength = 1e-300;
    const double TwoPi = 6.28318530717958647692;
}

double length(const Vec3& a)
{
    return std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
}

Vec3 cross(const Vec3& a, const Vec3& b)
{
    return Vec3(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
}

Mat3::Mat3()
{
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            _m[r][c] = 0.0;
        }
    }
}

Mat3 Mat3::operator*(const Mat3& o) const
{
    Mat3 result;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            for (int k = 0; k < 3; ++k) {
                result._m[r][c] += _m[r][k] * o._m[k][c];
            }
        }
    }
    return result;
}

Mat3 Mat3::operator+(const Mat3& o) const
{
    Mat3 result;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            result._m[r][c] = _m[r][c] + o._m[r][c];
        }
    }
    return result;
}

Mat3 Mat3::operator*(double s) const
{
    Mat3 result;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            result._m[r][c] = _m[r][c] * s;
        }
    }
    return result;
}

Vec3 Mat3::operator*(const Vec3& v) const
{
    Vec3 result;
    for (int r = 0; r < 3; ++r) {
        result[r] = _m[r][0] * v[0] + _m[r][1] * v[1] + _m[r][2] * v[2];
    }
    return result;
}

Mat3 Mat3::transposed() const
{
    Mat3 result;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            result._m[c][r] = _m[r][c];
        }
    }
    return result;
}

double Mat3::trace() const
{
    return _m[0][0] + _m[1][1] + _m[2][2];
}

double Mat3::determinant() const
{
    return _m[0][0] * (_m[1][1] * _m[2][2] - _m[1][2] * _m[2][1])
         - _m[0][1] * (_m[1][0] * _m[2][2] - _m[1][2] * _m[2][0])
         + _m[0][2] * (_m[1][0] * _m[2][1] - _m[1][1] * _m[2][0]);
}

double Mat3::norm() const
{
    double sum = 0.0;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            sum += _m[r][c] * _m[r][c];
        }
    }
    return std::sqrt(sum);
}

bool Mat3::inverse(Mat3& out) const
{
    const double det = determinant();
    const double n = norm();
    if (!(std::fabs(det) > SingularTolerance * n * n * n)) {
        return false;   // also catches NaN
    }
    // inverse = adjugate / det, where adjugate is the transpose of the cofactor matrix.
    Mat3 result;
    result._m[0][0] = (_m[1][1] * _m[2][2] - _m[1][2] * _m[2][1]) / det;
    result._m[1][0] = -(_m[1][0] * _m[2][2] - _m[1][2] * _m[2][0]) / det;
    result._m[2][0] = (_m[1][0] * _m[2][1] - _m[1][1] * _m[2][0]) / det;
    result._m[0][1] = -(_m[0][1] * _m[2][2] - _m[0][2] * _m[2][1]) / det;
    result._m[1][1] = (_m[0][0] * _m[2][2] - _m[0][2] * _m[2][0]) / det;
    result._m[2][1] = -(_m[0][0] * _m[2][1] - _m[0][1] * _m[2][0]) / det;
    result._m[0][2] = (_m[0][1] * _m[1][2] - _m[0][2] * _m[1][1]) / det;
    result._m[1][2] = -(_m[0][0] * _m[1][2] - _m[0][2] * _m[1][0]) / det;
    result._m[2][2] = (_m[0][0] * _m[1][1] - _m[0][1] * _m[1][0]) / det;
    out = result;
    return true;
}

bool solve(const Mat3& a, const Vec3& b, Vec3& x)
{
    Mat3 inv;
    if (!a.inverse(inv)) {
        return false;
    }
    x = inv * b;
    return true;
}

int realEigenvalues(const Mat3& m, double values[3])
{
    // Characteristic polynomial: l^3 - trace*l^2 + minors*l - det = 0.
    const double trace = m.trace();
    const double det = m.determinant();
    const double minors = (m.at(0, 0) * m.at(1, 1) - m.at(0, 1) * m.at(1,0))
                        + (m.at(0, 0) * m.at(2, 2) - m.at(0, 2) * m.at(2, 0))
                        + (m.at(1, 1) * m.at(2, 2) - m.at(1, 2) * m.at(2, 1));

    // Remove the quadratic term with l = t + trace/3, leaving the depressed cubic t^3 + p t + q = 0.
    const double shift = trace / 3.0;
    const double p = minors - trace * trace / 3.0;
    const double q = -2.0 * trace * trace * trace / 27.0 + trace * minors / 3.0 - det;
    const double discriminant = q * q / 4.0 + p * p * p / 27.0;
    const double scale = q * q / 4.0 + std::fabs(p * p * p) / 27.0;

    int count = 3;
    if (scale == 0.0) {
        values[0] = values[1] = values[2] = shift;                      // triple root
    } else if (discriminant > ComplexRootTolerance * scale) {
        // One real root and a complex pair (Cardano).
        const double s = std::sqrt(discriminant);
        values[0] = shift + std::cbrt(-q / 2.0 + s) + std::cbrt(-q / 2.0 - s);
        count = 1;
    } else if (p >= 0.0) {
        values[0] = values[1] = values[2] = shift + std::cbrt(-q);      // numerically a triple root
    } else {
        // Three real roots (trigonometric method).
        const double radius = std::sqrt(-p / 3.0);
        double cosine = (-q / 2.0) / (radius * radius * radius);
        cosine = (std::max)(-1.0, (std::min)(1.0, cosine));             // absorb round-off
        const double angle = std::acos(cosine);
        for (int k = 0; k < 3; ++k) {
            values[k] = shift + 2.0 * radius * std::cos((angle - TwoPi * k) / 3.0);
        }
    }

    // Newton polishing on the original cubic recovers the digits lost to the closed form.
    for (int i = 0; i < count; ++i) {
        for (int step = 0; step < PolishSteps; ++step) {
            const double l = values[i];
            const double f = ((l - trace) * l + minors) * l - det;
            const double slope = (3.0 * l - 2.0 * trace) * l + minors;
            if (slope == 0.0) {
                break;
            }
            const double next = l - f / slope;
            const double nextF = ((next - trace) * next + minors) * next - det;
            if (!(std::fabs(nextF) < std::fabs(f))) {
                break;
            }
            values[i] = next;
        }
    }
    return count;
}

bool eigenvector(const Mat3& m, double eigenvalue, Vec3& vector)
{
    Vec3 rows[3];
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            rows[r][c] = m.at(r, c) - (r == c ? eigenvalue : 0.0);
        }
    }
    // (m - lambda I) is singular, so its rows are dependent and every vector orthogonal to two
    // independent rows is an eigenvector. Take the best conditioned of the three possible pairs.
    Vec3 best;
    double bestLength = 0.0;
    for (int pair = 0; pair < 3; ++pair) {
        const Vec3 candidate = cross(rows[pair], rows[(pair + 1) % 3]);
        const double len = length(candidate);
        if (len > bestLength) {
            bestLength = len;
            best = candidate;
        }
    }
    if (bestLength > MinDirectionLength) {
        vector = Vec3(best[0] / bestLength, best[1] / bestLength, best[2] / bestLength);
        return true;
    }
    // Rank one: all rows are parallel, so any vector orthogonal to the largest row works.
    int strongest = 0;
    for (int r = 1; r < 3; ++r) {
        if (length(rows[r]) > length(rows[strongest])) {
            strongest = r;
        }
    }
    const Vec3& row = rows[strongest];
    if (length(row) <= MinDirectionLength) {
        return false;
    }
    int weakestAxis = 0;
    for (int i = 1; i < 3; ++i) {
        if (std::fabs(row[i]) < std::fabs(row[weakestAxis])) {
            weakestAxis = i;
        }
    }
    Vec3 axis;
    axis[weakestAxis] = 1.0;
    const Vec3 ortho = cross(row, axis);
    const double len = length(ortho);
    vector = Vec3(ortho[0] / len, ortho[1] / len, ortho[2] / len);
    return true;
}
