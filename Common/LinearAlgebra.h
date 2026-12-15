#ifndef LinearAlgebra_h
#define LinearAlgebra_h

//! \file LinearAlgebra.h
//! The tiny amount of dense linear algebra the fitters need (3x3 only), written from scratch
//! because third-party libraries are not allowed.

//! A vector of three doubles.
struct Vec3
{
    Vec3() { v[0] = v[1] = v[2] = 0.0; }
    Vec3(double a, double b, double c) { v[0] = a; v[1] = b; v[2] = c; }
    double& operator[](int i) { return v[i]; }
    double operator[](int i) const { return v[i]; }
    double v[3];
};

//! Euclidean length of a vector.
double length(const Vec3& a);
//! Cross product a x b.
Vec3 cross(const Vec3& a, const Vec3& b);

//! A 3x3 matrix of doubles, zero initialised.
class Mat3
{
public:
    Mat3();
    //! Element access (row, column), both in 0..2.
    double& at(int row, int col) { return _m[row][col]; }
    double at(int row, int col) const { return _m[row][col]; }
    Mat3 operator*(const Mat3& other) const;
    Mat3 operator+(const Mat3& other) const;
    Mat3 operator*(double scalar) const;
    Vec3 operator*(const Vec3& vector) const;
    Mat3 transposed() const;
    double trace() const;
    double determinant() const;
    //! Frobenius norm: square root of the sum of squared elements.
    double norm() const;
    //! Compute the inverse via cofactors.
    //! \return false if the matrix is singular to working precision (inverse left untouched).
    bool inverse(Mat3& inverse) const;
private:
    double _m[3][3];
};

//! Solve A x = b. \return false if A is singular to working precision.
bool solve(const Mat3& a, const Vec3& b, Vec3& x);

//! Real eigenvalues of a 3x3 matrix, found as the roots of its characteristic cubic (closed form
//! trigonometric/Cardano solution, then polished with Newton steps).
//! \param values   Receives up to three eigenvalues.
//! \return the number of real eigenvalues written (1 or 3). Roots that are numerically a double
//!         or triple root are returned with multiplicity.
int realEigenvalues(const Mat3& m, double values[3]);

//! Unit eigenvector of m for a known eigenvalue: the null space of (m - lambda*I), taken as the
//! cross product of its two most independent rows.
//! \return false if (m - lambda*I) is the zero matrix (no direction can be chosen).
bool eigenvector(const Mat3& m, double eigenvalue, Vec3& vector);

#endif // LinearAlgebra_h
