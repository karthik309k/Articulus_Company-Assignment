#include "PointGrid.h"

PointGrid::PointGrid(int gridSize)
: _size(gridSize > 0 ? gridSize : 1)
, _marks(static_cast<std::size_t>(_size) * _size, 0)
{
}

int PointGrid::size() const
{
    return _size;
}

bool PointGrid::contains(const GridIndex& index) const
{
    return index.col >= 0 && index.col < _size && index.row >= 0 && index.row < _size;
}

int PointGrid::offsetOf(const GridIndex& index) const
{
    return index.row * _size + index.col;
}

bool PointGrid::isMarked(const GridIndex& index) const
{
    return contains(index) && _marks[offsetOf(index)] != 0;
}

void PointGrid::setMarked(const GridIndex& index, bool marked)
{
    if (contains(index)) {
        _marks[offsetOf(index)] = marked ? 1 : 0;
    }
}

void PointGrid::toggle(const GridIndex& index)
{
    setMarked(index, !isMarked(index));
}

void PointGrid::clear()
{
    _marks.assign(_marks.size(), 0);
}

std::vector<Point2D> PointGrid::markedPoints() const
{
    std::vector<Point2D> points;
    for (int row = 0; row < _size; ++row) {
        for (int col = 0; col < _size; ++col) {
            if (isMarked(GridIndex(col, row))) {
                points.push_back(Point2D(col, row));
            }
        }
    }
    return points;
}
