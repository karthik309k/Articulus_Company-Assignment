#ifndef PointGrid_h
#define PointGrid_h

#include <vector>
#include "Geometry.h"

//! Integer address of a grid point: column (X) and row (Y). Row 0 is the top row.
struct GridIndex
{
    GridIndex() : col(0), row(0) {}
    GridIndex(int c, int r) : col(c), row(r) {}
    int col;
    int row;
};

//! A square grid of points, each of which is either "marked" (drawn blue) or unmarked (drawn gray).
//! The grid lives in its own logical space: grid point (col,row) is located at the coordinates
//! (col,row) with a spacing of exactly 1. It knows nothing about pixels (see GridMapper).
class PointGrid
{
public:
    //! Create a gridSize x gridSize grid with every point unmarked.
    explicit PointGrid(int gridSize);
    //! Number of points along one side of the grid.
    int size() const;
    //! True if (col,row) addresses a point of the grid.
    bool contains(const GridIndex& index) const;
    //! True if the point is marked. Points outside the grid are never marked.
    bool isMarked(const GridIndex& index) const;
    //! Mark or unmark a point. Indices outside the grid are ignored.
    void setMarked(const GridIndex& index, bool marked);
    //! Flip the mark of a point. Indices outside the grid are ignored.
    void toggle(const GridIndex& index);
    //! Return every point to the unmarked state.
    void clear();
    //! Logical coordinates of every marked point, in row-major order.
    std::vector<Point2D> markedPoints() const;
private:
    int offsetOf(const GridIndex& index) const;
    int _size;
    std::vector<char> _marks;   // not vector<bool>: plain, addressable bytes
};

#endif // PointGrid_h
